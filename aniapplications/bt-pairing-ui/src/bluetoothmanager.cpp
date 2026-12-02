#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <QFile>

#include "bluetoothmanager.h"

namespace {
    constexpr auto BLUEZ_SERVICE = "org.bluez";
    constexpr auto BLUEZ_MANAGER_PATH = "/";
    constexpr auto DBUS_OBJECT_MANAGER_INTERFACE = "org.freedesktop.DBus.ObjectManager";
    constexpr auto DBUS_PROPERTIES_INTERFACE = "org.freedesktop.DBus.Properties";
}

BluetoothManager::BluetoothManager(QObject *parent)
    : QObject(parent)
{
    // REGISTER CUSTOM MARSHALING SCHEMES BEFORE MAKING THE FIRST D-BUS CALL
    qDBusRegisterMetaType<BluezInterfaceMap>();
    qDBusRegisterMetaType<BluezManagedObjectMap>();

    // Connect to the System Bus where BlueZ daemon resides
    QDBusConnection systemBus = QDBusConnection::systemBus();
    if (!systemBus.isConnected()) {
        qCritical() << "Failed to connect to the D-Bus System Bus!";
        return;
    }

    // Initialize our Custom Authentication Agent
    m_agent = new BluetoothAgent(this);
    connect(m_agent, &BluetoothAgent::pinRequested, this, &BluetoothManager::showPinPrompt);

    // Watch for new objects (interfaces) appearing or disappearing on BlueZ using our newly registered type signatures
    systemBus.connect(BLUEZ_SERVICE, BLUEZ_MANAGER_PATH, DBUS_OBJECT_MANAGER_INTERFACE,
                      "InterfacesAdded", this, SLOT(handleInterfacesAdded(QDBusObjectPath,BluezInterfaceMap))); // QDBusConnection requires the SLOT() macro
    systemBus.connect(BLUEZ_SERVICE, BLUEZ_MANAGER_PATH, DBUS_OBJECT_MANAGER_INTERFACE,
                      "InterfacesRemoved", this, SLOT(handleInterfacesRemoved(QDBusObjectPath,QStringList))); // QDBusConnection requires the SLOT() macro

    // This catches property modifications (like Paired, Connected, Trusted) on ALL device paths dynamically
    systemBus.connect(BLUEZ_SERVICE, "", DBUS_PROPERTIES_INTERFACE, "PropertiesChanged",
                      this, SLOT(handleDevicePropertiesChanged(QString,QVariantMap,QStringList,QDBusMessage))); // QDBusConnection requires the SLOT() macro

    discoverAdapter();
    m_agent->registerAgent();
}

BluetoothManager::~BluetoothManager()
{
    if (m_agent) {
        m_agent->unregisterAgent();
    }
}

void BluetoothManager::discoverAdapter()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(BLUEZ_SERVICE, BLUEZ_MANAGER_PATH,
                                                      DBUS_OBJECT_MANAGER_INTERFACE, "GetManagedObjects");

    // Leverage our explicitly marshaled alias map structure
    QDBusReply<BluezManagedObjectMap> reply = QDBusConnection::systemBus().call(msg);

    if (!reply.isValid()) {
        qWarning() << "Failed to query BlueZ Managed Objects:" << reply.error().message();
        return;
    }

    auto objects = reply.value();
    for (auto it = objects.begin(); it != objects.end(); ++it) {
        const QString path = it.key().path();
        const auto interfaces = it.value();

        // 1. Identify Adapter Node
        if (interfaces.contains("org.bluez.Adapter1") && m_adapterPath.isEmpty()) {
            m_adapterPath = path;
            m_adapterPresent = true;

            QVariantMap adapterProps = interfaces["org.bluez.Adapter1"];
            m_adapterPowered = adapterProps.value("Powered").toBool();
            m_isScanning = adapterProps.value("Discovering").toBool();

            setupAdapterPropertiesWatcher();
            emit adapterPresentChanged();
            emit adapterPoweredChanged();
            emit isScanningChanged();
        }

        // 2. Identify existing cached devices
        if (interfaces.contains("org.bluez.Device1")) {
            QVariantMap props = interfaces["org.bluez.Device1"];

            // Check for duplicates before appending to prevent growth on re-discovery
            bool exists = false;
            for (const auto &existingDev : m_discoveredDevices) {
                if (existingDev.path == path) {
                    exists = true;
                    break;
                }
            }

            if (!exists) {
                BluetoothDevice dev;
                dev.path = path;
                dev.address = props.value("Address").toString();
                dev.name = props.value("Name").toString();
                dev.paired = props.value("Paired").toBool();
                dev.trusted = props.value("Trusted").toBool();
                dev.connected = props.value("Connected").toBool();
                dev.allocatedNode = ""; // Initialize explicitly as empty
                dev.rssi = props.value("RSSI").toInt();

                if (props.contains("Class")) {
                    uint32_t codValue = props.value("Class").toUInt();
                    //qInfo() << dev.name << "has class" << "0x" + QString::number(codValue, 16);
                    dev.deviceCategory = parseDeviceClass(codValue);
                } else {
                    dev.deviceCategory = "Unknown";
                }

                m_discoveredDevices.append(dev);
            }
        }
    }

    // CRITICAL: Push initial discovered devices to QML right away.
    // If rfcomm fails, hangs, or doesn't return, your UI will still display the devices!
    emit devicesChanged();

    // --- 3. RE-SYNCHRONIZE DYNAMIC RFCOMM ALLOCATIONS AT SYSTEM STARTUP (Asynchronous) ---
    synchronizeRfcommNodes();
}

void BluetoothManager::setupAdapterPropertiesWatcher()
{
    QDBusConnection::systemBus().connect(BLUEZ_SERVICE, m_adapterPath, DBUS_PROPERTIES_INTERFACE,
                      "PropertiesChanged", this, SLOT(handlePropertiesChanged(QString,QVariantMap,QStringList))); // QDBusConnection requires the SLOT() macro
}

QVariantList BluetoothManager::devices() const
{
    QVariantList list;
    for (const auto &dev : m_discoveredDevices) {
        QVariantMap map;
        map["path"] = dev.path;
        map["address"] = dev.address;
        map["name"] = dev.name.isEmpty() ? dev.address : dev.name;
        map["paired"] = dev.paired;
        map["trusted"] = dev.trusted;
        map["connected"] = dev.connected;
        map["pairingInProgress"] = dev.pairingInProgress;
        map["unpairingInProgress"] = dev.unpairingInProgress;
        map["allocatedNode"] = dev.allocatedNode;
        map["isBound"] = !dev.allocatedNode.isEmpty(); // <-- Helper state for QML
        map["rssi"] = dev.rssi;
        map["deviceCategory"] = dev.deviceCategory;
        list.append(map);
    }
    return list;
}

void BluetoothManager::setAdapterPowered(bool power)
{
    if (m_adapterPath.isEmpty()) return;

    QDBusInterface propInterface(BLUEZ_SERVICE, m_adapterPath, DBUS_PROPERTIES_INTERFACE, QDBusConnection::systemBus());
    QDBusReply<void> reply = propInterface.call("Set", "org.bluez.Adapter1", "Powered", QVariant::fromValue(QDBusVariant(power)));
    if (!reply.isValid()) {
        qWarning() << "Failed to toggle Bluetooth power:" << reply.error().message();
    }
}

void BluetoothManager::startScan()
{
    if (m_adapterPath.isEmpty()) return;

    // Apply explicit Discovery Filter to isolate Bluetooth Classic (BR/EDR)
    QDBusInterface adapter(BLUEZ_SERVICE, m_adapterPath, "org.bluez.Adapter1", QDBusConnection::systemBus());
    
    QVariantMap filter;
    filter.insert("Transport", QString("bredr")); // This systematically ignores BLE Advertisements
    
    QDBusReply<void> filterReply = adapter.call("SetDiscoveryFilter", filter);
    if (!filterReply.isValid()) {
        qWarning() << "Failed to apply BR/EDR discovery filter:" << filterReply.error().message();
    }

    QDBusReply<void> reply = adapter.call("StartDiscovery");
    if (!reply.isValid()) {
        qWarning() << "Failed to start discovery loop:" << reply.error().message();
    }
}

void BluetoothManager::stopScan()
{
    if (m_adapterPath.isEmpty()) return;

    QDBusInterface adapter(BLUEZ_SERVICE, m_adapterPath, "org.bluez.Adapter1", QDBusConnection::systemBus());
    QDBusReply<void> reply = adapter.call("StopDiscovery");
    if (!reply.isValid()) {
        qWarning() << "Failed to stop discovery loop:" << reply.error().message();
    }

    resetAllDeviceRssi();
}

void BluetoothManager::pairDevice(const QString &path)
{
    // 1. Mark the target device as actively pairing in our cache
    for (int i = 0; i < m_discoveredDevices.size(); ++i) {
        if (m_discoveredDevices[i].path == path) {
            m_discoveredDevices[i].pairingInProgress = true;
            emit devicesChanged(); // Notify QML to gray out the button instantly
            break;
        }
    }

    QDBusInterface device(BLUEZ_SERVICE, path, "org.bluez.Device1", QDBusConnection::systemBus());

    // 2. Capture the pending call token asynchronously
    QDBusPendingCall pendingCall = device.asyncCall("Pair");

    // 3. Attach a watcher loop to monitor transaction finalization
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(pendingCall, this);

    // Stash the device path inside the watcher's object name so we can retrieve it in the slot
    watcher->setObjectName(path);

    // 4. Connect the signal to the explicit private slot
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &BluetoothManager::handlePairingFinished);
}

void BluetoothManager::handlePairingFinished(QDBusPendingCallWatcher *watcher)
{
    // Reconstruct the reply mapping from the base watcher pointer
    QDBusPendingReply<void> reply = *watcher;

    // Retrieve the target device path we stashed earlier
    QString path = watcher->objectName();

    // Prevent memory leaks by scheduling destruction
    watcher->deleteLater();

    if (reply.isError()) {
        qWarning() << "Pairing transaction failed or was canceled:" << reply.error().message();

        // Reset the flag on failure so the button enables itself again
        for (int i = 0; i < m_discoveredDevices.size(); ++i) {
            if (m_discoveredDevices[i].path == path) {
                m_discoveredDevices[i].pairingInProgress = false;
                break;
            }
        }
        emit devicesChanged(); // Alert QML to redraw the button back to "Pair"
    } else {
        qInfo() << "Pairing sequence completed successfully for:" << path;
    }
}

void BluetoothManager::unpairDevice(const QString &path)
{
    // 1. Mark the target device as actively unpairing in our cache
    for (int i = 0; i < m_discoveredDevices.size(); ++i) {
        if (m_discoveredDevices[i].path == path) {
            m_discoveredDevices[i].unpairingInProgress = true;
            emit devicesChanged(); // Notify QML to update button states instantly
            break;
        }
    }

    // 2. RemoveDevice lives on the ADAPTER interface, not the device interface
    if (m_adapterPath.isEmpty()) return;
    QDBusInterface adapter(BLUEZ_SERVICE, m_adapterPath, "org.bluez.Adapter1", QDBusConnection::systemBus());

    // 3. Capture the pending call token asynchronously (passing the object path as an argument)
    QDBusPendingCall pendingCall = adapter.asyncCall("RemoveDevice", QVariant::fromValue(QDBusObjectPath(path)));

    // 4. Attach a watcher loop to monitor transaction finalization
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(pendingCall, this);
    watcher->setObjectName(path);

    connect(watcher, &QDBusPendingCallWatcher::finished, this, &BluetoothManager::handleUnpairingFinished);
}

void BluetoothManager::handleUnpairingFinished(QDBusPendingCallWatcher *watcher)
{
    QDBusPendingReply<void> reply = *watcher;
    QString path = watcher->objectName();
    watcher->deleteLater(); // Prevent memory leaks

    // Note: If unpairing succeeds, BlueZ deletes the device object completely.
    // This triggers our global 'handleInterfacesRemoved' slot, which removes the device
    // from our array automatically.
    // Therefore, we ONLY need to manually clear the flag here if an ERROR occurs
    // (meaning the device was NOT removed and still exists in our list).
    if (reply.isError()) {
        qWarning() << "Unpairing transaction failed or was canceled:" << reply.error().message();

        for (int i = 0; i < m_discoveredDevices.size(); ++i) {
            if (m_discoveredDevices[i].path == path) {
                m_discoveredDevices[i].unpairingInProgress = false;
                break;
            }
        }
        emit devicesChanged(); // Alert QML to re-enable the button
    } else {
        qInfo() << "Unpairing sequence requested successfully for:" << path;
    }
}

void BluetoothManager::trustDevice(const QString &path, bool trust)
{
    QDBusInterface propInterface(BLUEZ_SERVICE, path, DBUS_PROPERTIES_INTERFACE, QDBusConnection::systemBus());
    QDBusReply<void> reply = propInterface.call("Set", "org.bluez.Device1", "Trusted", QVariant::fromValue(QDBusVariant(trust)));
    if (!reply.isValid()) {
        qWarning() << "Failed to set trust property:" << reply.error().message();
    }
}

void BluetoothManager::connectSPP(const QString &path, const QString &address)
{
    // 1. Loop through indices 0 to 99 to find the first unused system file node descriptor
    int freeIndex = -1;
    for (int i = 0; i < 100; ++i) {
        QString checkPath = QString("/dev/rfcomm%1").arg(i);

        // If the device node file does not exist, it is free to use
        if (!QFile::exists(checkPath)) {

            // Double-check our internal data model cache to make sure another row isn't targeting it
            bool internalMatch = false;
            for (const auto& dev : m_discoveredDevices) {
                if (dev.allocatedNode == QString("rfcomm%1").arg(i)) {
                    internalMatch = true;
                    break;
                }
            }

            if (!internalMatch) {
                freeIndex = i;
                break;
            }
        }
    }

    if (freeIndex == -1) {
        qWarning() << "All system RFCOMM descriptor tracks (0-99) are currently occupied!";
        return;
    }

    QString assignedNode = QString("rfcomm%1").arg(freeIndex);
    qInfo() << "Determined clean, unallocated system path slot:" << assignedNode << "targeting address:" << address;

    // 2. Launch the standard process targeting the exact node path we just reserved
    QProcess *rfcommProcess = new QProcess(this);
    QStringList args;
    args << "bind" << assignedNode << address << "1";

    connect(rfcommProcess, &QProcess::finished, [this, path, address, assignedNode, rfcommProcess](int exitCode) {
        if (exitCode == 0) {
            // Find the device and directly store the exact assigned node name
            for (int i = 0; i < m_discoveredDevices.size(); ++i) {
                if (m_discoveredDevices[i].path == path) {
                    m_discoveredDevices[i].allocatedNode = assignedNode;
                    qInfo() << "Successfully attached device" << address << "to:" << "/dev/" + assignedNode;
                    break;
                }
            }
            emit devicesChanged(); // Instantly updates QML state maps and labels
        } else {
            qWarning() << "System failed to execute bind for node:" << assignedNode << "Exit code:" << exitCode;
        }
        rfcommProcess->deleteLater();
    });

    rfcommProcess->start("rfcomm", args);
}

void BluetoothManager::disconnectSPP(const QString &address)
{
    QString targetNode = "";
    int deviceIndex = -1;

    for (int i = 0; i < m_discoveredDevices.size(); ++i) {
        if (m_discoveredDevices[i].address == address) {
            targetNode = m_discoveredDevices[i].allocatedNode;
            deviceIndex = i;
            break;
        }
    }

    if (targetNode.isEmpty()) return;

    qInfo() << "Releasing dynamic node allocation handle context:" << targetNode;

    // Heap allocate the process and bind to the finished signal to prevent GUI freezing
    QProcess *releaseProc = new QProcess(this);
    connect(releaseProc, &QProcess::finished, this, [this, deviceIndex, targetNode, releaseProc](int exitCode) {
        if (exitCode == 0 && deviceIndex != -1) {
            m_discoveredDevices[deviceIndex].allocatedNode = "";
            emit devicesChanged();
            qInfo() << "Successfully destroyed port mapping layer container context: /dev/" + targetNode;
        }
        releaseProc->deleteLater(); // Avoid memory leaks
    });

    releaseProc->start("rfcomm", QStringList() << "release" << targetNode);
}

void BluetoothManager::synchronizeRfcommNodes()
{
    auto *rfcommQuery = new QProcess(this);

    connect(rfcommQuery, &QProcess::finished, this, [this, rfcommQuery](int exitCode) {
        if (exitCode == 0) {
            QString output = QString::fromUtf8(rfcommQuery->readAllStandardOutput());
            QStringList lines = output.split('\n');
            bool modified = false;

            for (const QString &line : lines) {
                for (int i = 0; i < m_discoveredDevices.size(); ++i) {
                    if (!m_discoveredDevices[i].address.isEmpty() &&
                        line.contains(m_discoveredDevices[i].address, Qt::CaseInsensitive)) {

                        QString foundNode = line.split(':').first().trimmed();
                        if (m_discoveredDevices[i].allocatedNode != foundNode) {
                            m_discoveredDevices[i].allocatedNode = foundNode;
                            modified = true;
                            qInfo() << "Synchronized active runtime link binding state:"
                                    << m_discoveredDevices[i].address << "-> /dev/" + foundNode;
                        }
                    }
                }
            }

            if (modified) {
                emit devicesChanged();
            }
        }
        rfcommQuery->deleteLater();
    });

    connect(rfcommQuery, &QProcess::errorOccurred, this, [rfcommQuery](QProcess::ProcessError error) {
        qWarning() << "Failed to execute rfcomm background sync check:" << error;
        rfcommQuery->deleteLater();
    });

    rfcommQuery->start("rfcomm", QStringList() << "-a");
}

void BluetoothManager::resetAllDeviceRssi()
{
    if (m_discoveredDevices.isEmpty()) return;

    bool changed = false;
    for (int i = 0; i < m_discoveredDevices.size(); ++i) {
        // Only trigger an update if the device has a non-zero RSSI reading
        if (m_discoveredDevices[i].rssi != 0) {
            m_discoveredDevices[i].rssi = 0; // Reset to 0 (treated as N/A in QML)
            changed = true;
        }
    }

    if (changed) {
        emit devicesChanged(); // Push clean state changes directly to the QML views
    }
}

// https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Assigned_Numbers/out/en/index-en.html
QString BluetoothManager::parseDeviceClass(uint32_t cod) {
    if (cod == 0) return "Unknown";

    // --- 1. THE REVISED BLUETOOTH SIG SPECIFICATION 24-BIT BITMASKS ---
    // Major Service Flags (Bits 13-23)
    constexpr uint32_t SVC_POSITIONING       = 0x010000; // Bit 16 High (Location tracking)
    constexpr uint32_t SVC_RENDERING         = 0x040000; // Bit 18 High (Printing / Output)
    constexpr uint32_t SVC_AUDIO             = 0x200000; // Bit 21 High (Audio Engine)

    // Major Device Classes (Bits 8-12)
    constexpr uint32_t MAJOR_MASK            = 0x001F00;
    constexpr uint32_t MAJOR_AUDIO_VIDEO     = 0x000400; // 0x04
    constexpr uint32_t MAJOR_PERIPHERAL      = 0x000500; // 0x05
    constexpr uint32_t MAJOR_IMAGING         = 0x000600; // 0x06
    constexpr uint32_t MAJOR_UNCATEGORIZED   = 0x001F00; // 0x1F (Decimal 31)

    // Minor Device Class Flags (Bits 2-7)
    constexpr uint32_t MINOR_MASK            = 0x0000FC;
    constexpr uint32_t MINOR_IMAGING_PRINTER = 0x000080; // Printer bit mask inside Imaging
    constexpr uint32_t MINOR_PERIPH_KEYBOARD = 0x000040; // Keyboard bit mask inside Peripherals
    constexpr uint32_t MINOR_AV_HEADPHONES   = 0x000018; // Headphones bit mask inside A/V

    // --- 2. EVALUATION HIERARCHY USING DIRECT ANCHOR MASKS ---

    // A. EXPLICIT HARDWARE BYPASS FOR GARMIN GLO 2 (0x240418)
    // Intercepts the atypical firmware signature (Audio/Video Headphones profile masquerade)
    constexpr uint32_t GARMIN_GLO2_MASK = MAJOR_MASK | MINOR_MASK | SVC_RENDERING | SVC_AUDIO;
    constexpr uint32_t GARMIN_GLO2_VAL  = MAJOR_AUDIO_VIDEO | MINOR_AV_HEADPHONES | SVC_RENDERING | SVC_AUDIO;
    if ((cod & GARMIN_GLO2_MASK) == GARMIN_GLO2_VAL) {
        // NOTE: If your system hooks the device name string, an additional verification step like:
        // if (deviceName.contains("Garmin", Qt::CaseInsensitive)) return "GPS Receiver";
        // is recommended here to protect standard A/V Headphones from falling into this catch block.
        return "GPS Receiver";
    }

    // B. STANDARD GPS RECEIVER VIA SERVICE LEVEL MATCH
    if (cod & SVC_POSITIONING) {
        return "GPS Receiver";
    }

    // C. PRINTER VERIFICATION (Matches Imaging major class AND Printer minor bit mask)
    // Perfectly captures Zebra QL320/ZQ620 (0x040680 / 0x060680)
    if ((cod & MAJOR_MASK) == MAJOR_IMAGING && (cod & MINOR_MASK) == MINOR_IMAGING_PRINTER) {
        return "Printer";
    }

    // D. BARCODE SCANNERS / KEYPADS (Peripheral major class + Keyboard input bit mask)
    if ((cod & MAJOR_MASK) == MAJOR_PERIPHERAL && (cod & MINOR_MASK) == MINOR_PERIPH_KEYBOARD) {
        return "Barcode Scanner";
    }

    // E. UNCATEGORIZED INDUSTRIAL SERIAL NODES (Captures BLM-80 mobile terminal at 0x001F00)
    if ((cod & MAJOR_MASK) == MAJOR_UNCATEGORIZED) {
        return "Serial/Custom Periph.";
    }

    // --- 3. STANDARD FALLBACK EVALUATOR ENGINE ---
    switch (cod & MAJOR_MASK) {
    case 0x000000:          return "Miscellaneous";
    case 0x000100:          return "Computer";
    case 0x000200:          return "Phone";
    case 0x000300:          return "Network Access Point";
    case MAJOR_AUDIO_VIDEO: return "Audio/Video Device";
    case MAJOR_PERIPHERAL:  return "Peripheral Interface";
    case MAJOR_IMAGING:     return "Imaging Periph.";
    case 0x000700:          return "Wearable";
    default:                return "Other Device";
    }
}

// Ensure the function signature matches the new dynamic slot mapping setup
void BluetoothManager::handleInterfacesAdded(const QDBusObjectPath &object_path, const BluezInterfaceMap &interfaces_and_properties)
{
    QString path = object_path.path();

    if (interfaces_and_properties.contains("org.bluez.Device1")) {
        // Direct extraction works cleanly now because BluezInterfaceMap treats values as plain QVariantMaps
        QVariantMap props = interfaces_and_properties["org.bluez.Device1"];

        // Ensure duplication parsing protection
        for(const auto& dev : m_discoveredDevices) {
            if(dev.path == path) return;
        }

        BluetoothDevice dev;
        dev.path = path;
        dev.address = props.value("Address").toString();
        dev.name = props.value("Name").toString();
        dev.paired = props.value("Paired").toBool();
        dev.trusted = props.value("Trusted").toBool();
        dev.connected = props.value("Connected").toBool();
        dev.rssi = props.value("RSSI").toInt();

        if (props.contains("Class")) {
            uint32_t codValue = props.value("Class").toUInt();
            //qInfo() << dev.name << "has class" << "0x" + QString::number(codValue, 16);
            dev.deviceCategory = parseDeviceClass(codValue);
        } else {
            dev.deviceCategory = "Unknown";
        }

        m_discoveredDevices.append(dev);
        emit devicesChanged();

        // Re-verify system RFCOMM allocations for this newly arriving device
        synchronizeRfcommNodes();
    }
}

void BluetoothManager::handleInterfacesRemoved(const QDBusObjectPath &object_path, const QStringList &interfaces)
{
    QString path = object_path.path();
    if (interfaces.contains("org.bluez.Device1")) {
        for (int i = 0; i < m_discoveredDevices.size(); ++i) {
            if (m_discoveredDevices[i].path == path) {
                m_discoveredDevices.removeAt(i);
                emit devicesChanged();
                break;
            }
        }
    }
}

void BluetoothManager::handlePropertiesChanged(const QString &interface, const QVariantMap &changed_properties, const QStringList &invalidated_properties)
{
    Q_UNUSED(invalidated_properties);
    if (interface == "org.bluez.Adapter1") {
        if (changed_properties.contains("Powered")) {
            m_adapterPowered = changed_properties["Powered"].toBool();
            emit adapterPoweredChanged();

            if (!m_adapterPowered) {
                resetAllDeviceRssi();
            }
        }
        if (changed_properties.contains("Discovering")) {
            m_isScanning = changed_properties["Discovering"].toBool();
            emit isScanningChanged();

            if (!m_isScanning) {
                resetAllDeviceRssi();
            }
        }
    }
}

void BluetoothManager::handleDevicePropertiesChanged(const QString &interface, const QVariantMap &changed_properties, const QStringList &invalidated_properties, const QDBusMessage &msg)
{
    Q_UNUSED(invalidated_properties);

    if (interface != "org.bluez.Device1") return;

    // USE THE PASSING msg CLASS INSTANCE NOW TO FETCH THE DEVICE OBJECT PATH
    QString devicePath = msg.path();
    bool updated = false;
    bool connectionStateChanged = false;

    for (int i = 0; i < m_discoveredDevices.size(); ++i) {
        if (m_discoveredDevices[i].path == devicePath) {

            if (changed_properties.contains("Paired")) {
                m_discoveredDevices[i].paired = changed_properties["Paired"].toBool();
                // Clear the in-progress tracking flag when pairing succeeds
                if (m_discoveredDevices[i].paired) {
                    m_discoveredDevices[i].pairingInProgress = false;

#ifdef AUTO_TRUST_AFTER_PAIRING
                    // Automatically trust the device the exact moment pairing succeeds
                    if (!m_discoveredDevices[i].trusted) {
                        qInfo() << "Auto-trusting newly paired device node:" << devicePath;
                        trustDevice(devicePath, true);
                    }
#endif
                }
                updated = true;
            }
            if (changed_properties.contains("Trusted")) {
                m_discoveredDevices[i].trusted = changed_properties["Trusted"].toBool();
                updated = true;
            }
            if (changed_properties.contains("Connected")) {
                bool newConnectedState = changed_properties["Connected"].toBool();

                // Track if the device just transitioned to a "Connected" state
                if (newConnectedState && !m_discoveredDevices[i].connected) {
                    connectionStateChanged = true;
                }

                m_discoveredDevices[i].connected = newConnectedState;
                updated = true;
            }
            if (changed_properties.contains("Name")) {
                m_discoveredDevices[i].name = changed_properties["Name"].toString();
                updated = true;
            }
            if (changed_properties.contains("RSSI")) {
                m_discoveredDevices[i].rssi = changed_properties["RSSI"].toInt();
                updated = true;
            }

            break;
        }
    }

    if (updated) {
        emit devicesChanged();

        // If an existing cached device just powered on and established a connection,
        // immediately re-verify OS-level RFCOMM tracks to bind its TTY interface node.
        if (connectionStateChanged) {
            synchronizeRfcommNodes();
        }
    }
}

// Expose these as Q_INVOKABLE in bluetoothmanager.h first!
void BluetoothManager::submitConfirmation(bool accepted) {
    if (m_agent) m_agent->handleUserConfirmation(accepted);
}

void BluetoothManager::submitPinInput(const QString &pin, bool accepted) {
    if (m_agent) m_agent->handleUserPinInput(pin, accepted);
}

void BluetoothManager::submitPasskeyInput(const uint passkey, bool accepted)
{
    if (m_agent) m_agent->handleUserPasskeyInput(passkey, accepted);
}
