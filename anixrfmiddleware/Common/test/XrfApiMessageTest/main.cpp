#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include "../../xrfapimessage.h"

class XrfApiMessageTest : public QObject
{
    Q_OBJECT

private slots:
    void setCommandStoresString();
    void setCommandTypeStoresEnumName();
    void propertiesCanBeSetAndRead();
    void jsonRoundTripPreservesProperties();
};

void XrfApiMessageTest::setCommandStoresString()
{
    XrfApiMessage message;
    message.setCommand(QStringLiteral("CustomCommand"));

    QCOMPARE(message.command(), QStringLiteral("CustomCommand"));
}

void XrfApiMessageTest::setCommandTypeStoresEnumName()
{
    XrfApiMessage message;
    message.setCommandType(XrfApiMessage::Login);

    QCOMPARE(message.command(), QStringLiteral("Login"));
    QCOMPARE(message.commandType(), XrfApiMessage::Login);
}

void XrfApiMessageTest::propertiesCanBeSetAndRead()
{
    XrfApiMessage message;
    const XrfOffsetDateTime timestamp = XrfOffsetDateTime::fromString(QStringLiteral("2024-06-06T12:00:00.000Z"));
    const QJsonObject params{{QStringLiteral("enable"), true}};

    message.setCommand(QStringLiteral("SetCollimatorEnable"));
    message.setId(456);
    message.setTimestamp(timestamp);
    message.setParams(params);

    QCOMPARE(message.command(), QStringLiteral("SetCollimatorEnable"));
    QCOMPARE(message.id(), 456);
    QCOMPARE(message.timestamp(), timestamp);
    QCOMPARE(message.params(), params);
}

void XrfApiMessageTest::jsonRoundTripPreservesProperties()
{
    XrfApiMessage original;
    const XrfOffsetDateTime timestamp = XrfOffsetDateTime::fromString(QStringLiteral("2024-06-06T12:00:00.000Z"));
    const QJsonObject params{{QStringLiteral("enable"), true}};

    original.setCommandType(XrfApiMessage::Login);
    original.setId(456);
    original.setTimestamp(timestamp);
    original.setParams(params);

    const QJsonDocument document = QJsonDocument::fromJson(original.toJson().toUtf8());
    QVERIFY(document.isObject());
    const QJsonObject jsonObject = document.object();
    QCOMPARE(jsonObject.value(QStringLiteral("command")).toString(), QStringLiteral("Login"));
    QCOMPARE(jsonObject.value(QStringLiteral("id")).toInt(), 456);
    QCOMPARE(jsonObject.value(QStringLiteral("timestamp")).toString(),
             timestamp.toString(Qt::ISODateWithMs));
    QCOMPARE(jsonObject.value(QStringLiteral("params")).toObject(), params);

    XrfApiMessage restored;
    QVERIFY(restored.fromJson(original.toJson()));
    QCOMPARE(restored.command(), QStringLiteral("Login"));
    QCOMPARE(restored.commandType(), XrfApiMessage::Login);
    QCOMPARE(restored.id(), 456);
    QCOMPARE(restored.timestamp(), timestamp);
    QCOMPARE(restored.params(), params);
}

QTEST_GUILESS_MAIN(XrfApiMessageTest)

#include "main.moc"
