#pragma once
#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QDBusMessage>

class BluetoothAgent : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")

public:
    explicit BluetoothAgent(QObject *parent = nullptr);
    void registerAgent();
    void unregisterAgent();
    void handleUserConfirmation(bool accepted);
    void handleUserPinInput(const QString &pin, bool accepted);
    void handleUserPasskeyInput(uint passkey, bool accepted);

public slots:
    void Release();
    // Pass QDBusMessage by reference to enable delayed execution tracking
    void RequestPinCode(const QDBusObjectPath &device, const QDBusMessage &message);
    void DisplayPinCode(const QDBusObjectPath &device, const QString &pincode);
    void DisplayPasskey(const QDBusObjectPath &device, uint passkey, uint entered);
    void RequestPasskey(const QDBusObjectPath &device, const QDBusMessage &message);
    void RequestConfirmation(const QDBusObjectPath &device, uint passkey, const QDBusMessage &message);
    void RequestAuthorization(const QDBusObjectPath &device, const QDBusMessage &message);
    void Cancel();

signals:
    void pinRequested(const QString &devicePath, const QString &pinCode);

private:
    QString m_agentPath;
    QDBusMessage m_pendingMessage;
};
