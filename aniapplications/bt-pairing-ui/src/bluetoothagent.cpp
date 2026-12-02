#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusContext>
#include <QDebug>

#include "bluetoothagent.h"

namespace {
    constexpr auto AGENT_PATH = "/com/embedded/blueprint/agent";
}

BluetoothAgent::BluetoothAgent(QObject *parent) : QDBusAbstractAdaptor(parent)
    , m_agentPath(AGENT_PATH)
{
    // Export this class instance as an Adaptive interface node tracking standard BlueZ architecture hooks
    QDBusConnection::systemBus().registerObject(m_agentPath, parent);
}

void BluetoothAgent::registerAgent()
{
    QDBusInterface manager("org.bluez", "/org/bluez", "org.bluez.AgentManager1", QDBusConnection::systemBus());

    // Change capability parameter to KeyboardDisplay
    QDBusReply<void> reply = manager.call("RegisterAgent",
                                          QVariant::fromValue(QDBusObjectPath(m_agentPath)),
                                          QString("KeyboardDisplay"));

    if (!reply.isValid()) {
        qWarning() << "Failed to register custom agent pairing handler:" << reply.error().message();
        return;
    }

    manager.call("RequestDefaultAgent", QVariant::fromValue(QDBusObjectPath(m_agentPath)));
    qInfo() << "Custom BlueZ KeyboardDisplay Agent instantiated.";
}

void BluetoothAgent::unregisterAgent()
{
    QDBusInterface manager("org.bluez", "/org/bluez", "org.bluez.AgentManager1", QDBusConnection::systemBus());
    QDBusReply<void> reply = manager.call("UnregisterAgent", QVariant::fromValue(QDBusObjectPath(m_agentPath)));
    if (!reply.isValid()) {
        qWarning() << "Failed to unregister custom agent pairing handler:" << reply.error().message();
        return;
    }
}

void BluetoothAgent::Release()
{
    qInfo() << "Agent transaction unlinked by system D-Bus orchestrator.";
}

// 1. Triggered when a legacy PIN is required
void BluetoothAgent::RequestPinCode(const QDBusObjectPath &device, const QDBusMessage &message)
{
    qInfo() << "Pausing D-Bus reply. Waiting for user text input...";

    message.setDelayedReply(true); // Tells Qt NOT to reply when this function exits
    m_pendingMessage = message;    // Saves the message token to answer later

    emit pinRequested(device.path(), QString("")); // Tells QML to show text input fields
}

void BluetoothAgent::DisplayPinCode(const QDBusObjectPath &device, const QString &pincode)
{
    qInfo() << "Display authentication numerical pairing block targeting link:" << device.path() << "PIN:" << pincode;
    emit pinRequested(device.path(), pincode);
}

void BluetoothAgent::DisplayPasskey(const QDBusObjectPath &device, uint passkey, uint entered)
{
    Q_UNUSED(entered);
    qInfo() << "Displaying secure passkey validation sequence targeting:" << device.path();

    // Force zero-padding to 6 digits so it matches your new confirmation block logic!
    QString paddedPasskey = QString("%1").arg(passkey, 6, 10, QChar('0'));
    emit pinRequested(device.path(), paddedPasskey);
}

void BluetoothAgent::RequestPasskey(const QDBusObjectPath &device, const QDBusMessage &message)
{
    qInfo() << "Asynchronously capturing numeric passkey entry for device:" << device.path();

    // 1. Tell Qt NOT to automatically send a reply when this slot finishes executing
    message.setDelayedReply(true);

    // 2. Save the message framework context so we can reply to it later
    m_pendingMessage = message;

    // 3. Emit your signal to tell your UI layer to pop up a numeric keypad
    // We send an explicit flag token so the UI knows it needs a number entry field, not a string PIN
    emit pinRequested(device.path(), QString("REQUIRES_NUMERIC_PASSKEY_INPUT"));
}

// 2. Triggered when a 6-digit SSP passkey needs confirmation
void BluetoothAgent::RequestConfirmation(const QDBusObjectPath &device, uint passkey, const QDBusMessage &message)
{
    qInfo() << "Pausing D-Bus reply. Waiting for user button click...";

    message.setDelayedReply(true); // Tells Qt NOT to reply when this function exits
    m_pendingMessage = message;    // Saves the message token to answer later

    // Force zero-padding to exactly 6 digits ('0' fill character, 6 wide, base 10)
    QString paddedPasskey = QString("%1").arg(passkey, 6, 10, QChar('0'));
    emit pinRequested(device.path(), paddedPasskey); // Tells QML to show Yes/No buttons
}

// Inside bluetoothagent.cpp
void BluetoothAgent::RequestAuthorization(const QDBusObjectPath &device, const QDBusMessage &message)
{
    qInfo() << "Authorization check validation targeted verification step requested for:" << device.path();

    // We validate the passed-in message payload directly
    if (message.type() != QDBusMessage::InvalidMessage) {
        // Instantly transmit a successful blank return reply to BlueZ
        QDBusConnection::systemBus().send(message.createReply());
        qInfo() << "Successfully authorized incoming profile connection framework for:" << device.path();
    }
}

void BluetoothAgent::Cancel()
{
    qWarning() << "Active transactional authentication verification loop broken or aborted by device.";
}

// Called when the user clicks OK or Cancel on a Numeric Confirmation Dialog
void BluetoothAgent::handleUserConfirmation(bool accepted)
{
    // If there is no active pairing session waiting, do nothing
    if (m_pendingMessage.type() == QDBusMessage::InvalidMessage) return;

    if (accepted) {
        // Send a blank success message to BlueZ to confirm pairing
        QDBusConnection::systemBus().send(m_pendingMessage.createReply());
        qInfo() << "User accepted the passkey. Sent pairing confirmation to BlueZ.";
    } else {
        // Send an explicit rejected error code if the user canceled
        QDBusConnection::systemBus().send(m_pendingMessage.createErrorReply(
            "org.bluez.Error.Rejected", "User canceled pairing interaction"));
        qInfo() << "User rejected the passkey. Sent rejection to BlueZ.";
    }

    m_pendingMessage = QDBusMessage(); // Clear the variable so it is ready for the next session
}

// Called when the user enters text into a PIN Code entry prompt and clicks Submit
void BluetoothAgent::handleUserPinInput(const QString &pin, bool accepted)
{
    if (m_pendingMessage.type() == QDBusMessage::InvalidMessage) return;

    if (accepted && !pin.isEmpty()) {
        // Reply to BlueZ by packaging the text string payload inside the return block
        QDBusConnection::systemBus().send(m_pendingMessage.createReply(pin));
        qInfo() << "Sent entered PIN Code back to BlueZ.";
    } else {
        QDBusConnection::systemBus().send(m_pendingMessage.createErrorReply(
            "org.bluez.Error.Canceled", "User aborted PIN configuration entry"));
        qInfo() << "User canceled PIN entry.";
    }

    m_pendingMessage = QDBusMessage(); // Clear the variable so it is ready for the next session
}

// Called when the user types the number into your UI and clicks Submit/OK
void BluetoothAgent::handleUserPasskeyInput(uint passkey, bool accepted)
{
    // Safety check: ensure there is an active authentication request waiting
    if (m_pendingMessage.type() == QDBusMessage::InvalidMessage) return;

    if (accepted) {
        // Create a reply and pass the unsigned integer directly as the argument.
        // Qt automatically converts ('marshals') the uint into the D-Bus "u" type BlueZ expects.
        QDBusMessage reply = m_pendingMessage.createReply(passkey);
        QDBusConnection::systemBus().send(reply);
        qInfo() << "Successfully sent typed numeric passkey back to BlueZ:" << passkey;
    } else {
        // Send a standard D-Bus error to cleanly cancel the pairing handshake
        QDBusMessage errorReply = m_pendingMessage.createErrorReply(
            "org.bluez.Error.Canceled", "User aborted numeric passkey entry");
        QDBusConnection::systemBus().send(errorReply);
        qInfo() << "User canceled passkey input prompt. Sent rejection to BlueZ.";
    }

    // Reset our pending context tracker so we are ready for the next request
    m_pendingMessage = QDBusMessage();
}
