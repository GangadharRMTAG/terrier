#pragma once
#include <QObject>
#include <QVariantMap>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QProcess>

#include "bluetoothagent.h"

// 1. Declare explicit type mappings matching the nested a{sa{sv}} BlueZ structures
typedef QMap<QString, QVariantMap> BluezInterfaceMap;
typedef QMap<QDBusObjectPath, BluezInterfaceMap> BluezManagedObjectMap;

struct BluetoothDevice {
    QString path;
    QString address;
    QString name;
    bool paired = false;
    bool trusted = false;
    bool connected = false;
    bool pairingInProgress = false; // Tracks active pairing operations
    bool unpairingInProgress = false;
    QString allocatedNode; // e.g., "rfcomm0", "rfcomm1", or empty if unbound
    int rssi = 0;
    QString deviceCategory = "Unknown";
};

class BluetoothManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool adapterPresent READ adapterPresent NOTIFY adapterPresentChanged)
    Q_PROPERTY(bool adapterPowered READ adapterPowered WRITE setAdapterPowered NOTIFY adapterPoweredChanged)
    Q_PROPERTY(bool isScanning READ isScanning NOTIFY isScanningChanged)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)

public:
    explicit BluetoothManager(QObject *parent = nullptr);
    ~BluetoothManager();

    bool adapterPresent() const { return m_adapterPresent; }
    bool adapterPowered() const { return m_adapterPowered; }
    bool isScanning() const { return m_isScanning; }
    QVariantList devices() const;

    Q_INVOKABLE void setAdapterPowered(bool power);
    Q_INVOKABLE void startScan();
    Q_INVOKABLE void stopScan();
    Q_INVOKABLE void pairDevice(const QString &path);
    Q_INVOKABLE void unpairDevice(const QString &path);
    Q_INVOKABLE void trustDevice(const QString &path, bool trust);
    Q_INVOKABLE void connectSPP(const QString &path, const QString &address);
    Q_INVOKABLE void disconnectSPP(const QString &address);

    Q_INVOKABLE void submitConfirmation(bool accepted);
    Q_INVOKABLE void submitPinInput(const QString &pin, bool accepted);
    Q_INVOKABLE void submitPasskeyInput(const uint passkey, bool accepted);

signals:
    void adapterPresentChanged();
    void adapterPoweredChanged();
    void isScanningChanged();
    void devicesChanged();
    void showPinPrompt(const QString &devicePath, const QString &pinCode);

private slots:
    // Update the slot signature to use our cleanly marshaled BluezInterfaceMap type
    void handleInterfacesAdded(const QDBusObjectPath &object_path, const BluezInterfaceMap &interfaces_and_properties);
    void handleInterfacesRemoved(const QDBusObjectPath &object_path, const QStringList &interfaces);
    void handlePropertiesChanged(const QString &interface, const QVariantMap &changed_properties, const QStringList &invalidated_properties);
    void handleDevicePropertiesChanged(const QString &interface, const QVariantMap &changed_properties, const QStringList &invalidated_properties, const QDBusMessage &msg);
    void handlePairingFinished(QDBusPendingCallWatcher *watcher);
    void handleUnpairingFinished(QDBusPendingCallWatcher *watcher);

private:
    void discoverAdapter();
    void setupAdapterPropertiesWatcher();
    void synchronizeRfcommNodes();
    void resetAllDeviceRssi();
    QString parseDeviceClass(uint32_t cod);

    bool m_adapterPresent = false;
    bool m_adapterPowered = false;
    bool m_isScanning = false;
    QString m_adapterPath;
    QList<BluetoothDevice> m_discoveredDevices;
    BluetoothAgent *m_agent = nullptr;
};

// 2. Register the structures with the Meta Object Compiler system
Q_DECLARE_METATYPE(BluezInterfaceMap)
Q_DECLARE_METATYPE(BluezManagedObjectMap)
