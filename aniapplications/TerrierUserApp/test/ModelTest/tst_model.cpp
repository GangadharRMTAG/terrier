/**
 * @file      test/ModelTest/tst_model.cpp
 * @brief     QTest suite for the Model class.
 * @details   Exercises every Q_PROPERTY of Model (getter, setter, change signal)
 *            and verifies fromJson()/toJson() using the fixtures in json/.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaProperty>
#include <QSignalSpy>
#include <QTest>

#include "include/model.h"

/**
 * @class ModelTest
 * @brief Unit tests for Model.
 */
class ModelTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultValues();

    void propertyRoundTrip_data();
    void propertyRoundTrip();
    void everyPropertyIsCovered();

    void typedAccessors();

    void fromJsonFullObject();
    void fromJsonMissingKeysResetDefaults();
    void fromJsonInvalidText();
    void fromJsonNonObject();
    void fromJsonWrongType_data();
    void fromJsonWrongType();
    void fromJsonEmitsOnlyChangedSignals();

    void toJsonContainsAllKeys();
    void toJsonMatchesFixture();
    void toJsonFromJsonRoundTrip();

private:
    static QByteArray readFixture(const QString &name);
    static QStringList propertyNames();
};

/**
 * @brief Reads a JSON fixture from the test resources.
 */
QByteArray ModelTest::readFixture(const QString &name)
{
    QFile file(QStringLiteral(":/json/") + name);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return file.readAll();
}

/**
 * @brief Names of all properties Model declares itself (objectName excluded).
 */
QStringList ModelTest::propertyNames()
{
    return { QStringLiteral("testId"), QStringLiteral("header"), QStringLiteral("subHeader"),
             QStringLiteral("dateSubHeader"), QStringLiteral("table"), QStringLiteral("chartData"),
             QStringLiteral("testInfo"), QStringLiteral("gradeMatch"), QStringLiteral("testErrorInfo"),
             QStringLiteral("userFactorName"), QStringLiteral("gradeMatchMessage") };
}

void ModelTest::defaultValues()
{
    Model model;
    QCOMPARE(model.testId(), -1);
    QVERIFY(model.header().isEmpty());
    QVERIFY(model.subHeader().isEmpty());
    QVERIFY(model.dateSubHeader().isEmpty());
    QVERIFY(model.table().isEmpty());
    QVERIFY(model.chartData().isEmpty());
    QVERIFY(model.testInfo().isEmpty());
    QVERIFY(model.gradeMatch().isEmpty());
    QVERIFY(model.testErrorInfo().isEmpty());
    QVERIFY(model.userFactorName().isEmpty());
    QVERIFY(model.gradeMatchMessage().isEmpty());
}

void ModelTest::propertyRoundTrip_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QVariant>("value");

    QVariantMap row;
    row.insert(QStringLiteral("element"), QStringLiteral("Fe"));
    row.insert(QStringLiteral("concentration"), 68.25);
    QVariantMap note;
    note.insert(QStringLiteral("label"), QStringLiteral("Operator"));
    note.insert(QStringLiteral("info"), QStringLiteral("admin"));
    QVariantMap grade;
    grade.insert(QStringLiteral("gradeName"), QStringLiteral("316"));
    grade.insert(QStringLiteral("matchNumber"), 0.4);

    QTest::newRow("testId") << "testId" << QVariant(7);
    QTest::newRow("header") << "header" << QVariant(QStringLiteral("Alloy Plus"));
    QTest::newRow("subHeader") << "subHeader" << QVariant(QStringLiteral("SS 316"));
    QTest::newRow("dateSubHeader") << "dateSubHeader" << QVariant(QStringLiteral("2026-12-02"));
    QTest::newRow("table") << "table" << QVariant::fromValue(QList<QVariantMap>{ row });
    QTest::newRow("chartData") << "chartData" << QVariant::fromValue(QList<quint32>{ 1, 2, 3 });
    QTest::newRow("testInfo") << "testInfo" << QVariant(QVariantList{ note });
    QTest::newRow("gradeMatch") << "gradeMatch" << QVariant(QVariantList{ grade });
    QTest::newRow("testErrorInfo") << "testErrorInfo" << QVariant(QStringLiteral("Detector error"));
    QTest::newRow("userFactorName") << "userFactorName" << QVariant(QStringLiteral("UF-Steel"));
    QTest::newRow("gradeMatchMessage") << "gradeMatchMessage" << QVariant(QStringLiteral("Good match"));
}

/**
 * @brief Each property: WRITE stores the value, READ returns it, NOTIFY fires once,
 * and writing the same value again does not fire NOTIFY.
 */
void ModelTest::propertyRoundTrip()
{
    QFETCH(QString, name);
    QFETCH(QVariant, value);

    Model model;
    const QMetaObject *meta = model.metaObject();
    const int index = meta->indexOfProperty(name.toLatin1().constData());
    QVERIFY2(index >= 0, qPrintable(QStringLiteral("missing property ") + name));
    const QMetaProperty property = meta->property(index);
    QVERIFY(property.isReadable());
    QVERIFY(property.isWritable());
    QVERIFY(property.hasNotifySignal());

    QSignalSpy spy(&model, property.notifySignal());
    QVERIFY(spy.isValid());

    QVERIFY(property.write(&model, value));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(property.read(&model), value);

    QVERIFY(property.write(&model, value));
    QCOMPARE(spy.count(), 1);
}

/**
 * @brief Fails if a property is added to Model without being added to this suite.
 */
void ModelTest::everyPropertyIsCovered()
{
    const QMetaObject *meta = &Model::staticMetaObject;
    QStringList declared;
    for (int i = meta->propertyOffset(); i < meta->propertyCount(); ++i)
        declared.append(QString::fromLatin1(meta->property(i).name()));

    QStringList expected = propertyNames();
    declared.sort();
    expected.sort();
    QCOMPARE(declared, expected);
}

/**
 * @brief The typed C++ getters and setters agree with each other.
 */
void ModelTest::typedAccessors()
{
    Model model;
    model.setTestId(5);
    model.setHeader(QStringLiteral("h"));
    model.setSubHeader(QStringLiteral("s"));
    model.setDateSubHeader(QStringLiteral("d"));
    model.setTable({ QVariantMap{ { QStringLiteral("element"), QStringLiteral("Cu") } } });
    model.setChartData({ 9, 8 });
    model.setTestInfo({ QStringLiteral("note") });
    model.setGradeMatch({ QStringLiteral("grade") });
    model.setTestErrorInfo(QStringLiteral("e"));
    model.setUserFactorName(QStringLiteral("u"));
    model.setGradeMatchMessage(QStringLiteral("m"));

    QCOMPARE(model.testId(), 5);
    QCOMPARE(model.header(), QStringLiteral("h"));
    QCOMPARE(model.subHeader(), QStringLiteral("s"));
    QCOMPARE(model.dateSubHeader(), QStringLiteral("d"));
    QCOMPARE(model.table().size(), 1);
    QCOMPARE(model.table().first().value(QStringLiteral("element")).toString(), QStringLiteral("Cu"));
    QCOMPARE(model.chartData(), (QList<quint32>{ 9, 8 }));
    QCOMPARE(model.testInfo(), QVariantList{ QStringLiteral("note") });
    QCOMPARE(model.gradeMatch(), QVariantList{ QStringLiteral("grade") });
    QCOMPARE(model.testErrorInfo(), QStringLiteral("e"));
    QCOMPARE(model.userFactorName(), QStringLiteral("u"));
    QCOMPARE(model.gradeMatchMessage(), QStringLiteral("m"));
}

void ModelTest::fromJsonFullObject()
{
    const QByteArray json = readFixture(QStringLiteral("FullResult.json"));
    QVERIFY(!json.isEmpty());

    Model model;
    QVERIFY(model.fromJson(QString::fromUtf8(json)));

    QCOMPARE(model.testId(), 42);
    QCOMPARE(model.header(), QStringLiteral("Alloy Plus"));
    QCOMPARE(model.subHeader(), QStringLiteral("SS 316"));
    QCOMPARE(model.dateSubHeader(), QStringLiteral("2026-12-02 10:15:30 TID 42"));

    QCOMPARE(model.table().size(), 3);
    QCOMPARE(model.table().at(0).value(QStringLiteral("element")).toString(), QStringLiteral("Fe"));
    QCOMPARE(model.table().at(0).value(QStringLiteral("concentration")).toDouble(), 68.25);
    QCOMPARE(model.table().at(2).value(QStringLiteral("element")).toString(), QStringLiteral("Ni"));

    QCOMPARE(model.chartData(), (QList<quint32>{ 0, 12, 345, 6789, 4294967295u }));

    QCOMPARE(model.testInfo().size(), 2);
    QCOMPARE(model.testInfo().at(1).toMap().value(QStringLiteral("info")).toString(), QStringLiteral("A-17"));

    QCOMPARE(model.gradeMatch().size(), 2);
    QCOMPARE(model.gradeMatch().at(1).toMap().value(QStringLiteral("gradeName")).toString(), QStringLiteral("316L"));

    QCOMPARE(model.testErrorInfo(), QStringLiteral("No Error"));
    QCOMPARE(model.userFactorName(), QStringLiteral("UF-Steel"));
    QCOMPARE(model.gradeMatchMessage(), QStringLiteral("Good match"));
}

/**
 * @brief Keys absent from the JSON reset the property to its default.
 */
void ModelTest::fromJsonMissingKeysResetDefaults()
{
    Model model;
    QVERIFY(model.fromJson(QString::fromUtf8(readFixture(QStringLiteral("FullResult.json")))));
    QVERIFY(model.fromJson(QString::fromUtf8(readFixture(QStringLiteral("PartialResult.json")))));

    QCOMPARE(model.header(), QStringLiteral("Mining Plus"));
    QCOMPARE(model.chartData(), (QList<quint32>{ 1, 2, 3 }));

    QCOMPARE(model.testId(), -1);
    QVERIFY(model.subHeader().isEmpty());
    QVERIFY(model.dateSubHeader().isEmpty());
    QVERIFY(model.table().isEmpty());
    QVERIFY(model.testInfo().isEmpty());
    QVERIFY(model.gradeMatch().isEmpty());
    QVERIFY(model.testErrorInfo().isEmpty());
    QVERIFY(model.userFactorName().isEmpty());
    QVERIFY(model.gradeMatchMessage().isEmpty());
}

void ModelTest::fromJsonInvalidText()
{
    Model model;
    model.setHeader(QStringLiteral("unchanged"));

    QVERIFY(!model.fromJson(QString::fromUtf8(readFixture(QStringLiteral("InvalidJson.json")))));
    QVERIFY(!model.fromJson(QString()));
    QVERIFY(!model.fromJson(QStringLiteral("not json")));
    QCOMPARE(model.header(), QStringLiteral("unchanged"));
}

void ModelTest::fromJsonNonObject()
{
    Model model;
    QVERIFY(!model.fromJson(QStringLiteral("[1, 2, 3]")));
    QVERIFY(!model.fromJson(QStringLiteral("\"text\"")));
}

void ModelTest::fromJsonWrongType_data()
{
    QTest::addColumn<QString>("json");

    QTest::newRow("testId string") << R"({"testId": "42"})";
    QTest::newRow("header number") << R"({"header": 1})";
    QTest::newRow("subHeader array") << R"({"subHeader": []})";
    QTest::newRow("dateSubHeader object") << R"({"dateSubHeader": {}})";
    QTest::newRow("table not array") << R"({"table": {}})";
    QTest::newRow("table row not object") << R"({"table": [1]})";
    QTest::newRow("chartData not array") << R"({"chartData": 5})";
    QTest::newRow("chartData string sample") << R"({"chartData": ["5"]})";
    QTest::newRow("chartData negative sample") << R"({"chartData": [-1]})";
    QTest::newRow("testInfo not array") << R"({"testInfo": "x"})";
    QTest::newRow("gradeMatch not array") << R"({"gradeMatch": {}})";
    QTest::newRow("testErrorInfo bool") << R"({"testErrorInfo": true})";
    QTest::newRow("userFactorName number") << R"({"userFactorName": 3})";
    QTest::newRow("gradeMatchMessage array") << R"({"gradeMatchMessage": []})";
}

/**
 * @brief A wrongly typed key fails the parse and leaves every property untouched.
 */
void ModelTest::fromJsonWrongType()
{
    QFETCH(QString, json);

    Model model;
    QVERIFY(model.fromJson(QString::fromUtf8(readFixture(QStringLiteral("FullResult.json")))));
    const QJsonObject before = model.toJsonObject();

    QVERIFY(!model.fromJson(json));
    QCOMPARE(model.toJsonObject(), before);
}

/**
 * @brief fromJson() goes through the setters, so only changed properties notify.
 */
void ModelTest::fromJsonEmitsOnlyChangedSignals()
{
    Model model;
    const QString json = QString::fromUtf8(readFixture(QStringLiteral("FullResult.json")));
    QVERIFY(model.fromJson(json));

    QSignalSpy headerSpy(&model, &Model::headerChanged);
    QSignalSpy tableSpy(&model, &Model::tableChanged);
    QVERIFY(model.fromJson(json));
    QCOMPARE(headerSpy.count(), 0);
    QCOMPARE(tableSpy.count(), 0);

    QJsonObject changed = QJsonDocument::fromJson(json.toUtf8()).object();
    changed.insert(QStringLiteral("header"), QStringLiteral("Other"));
    QVERIFY(model.fromJsonObject(changed));
    QCOMPARE(headerSpy.count(), 1);
    QCOMPARE(tableSpy.count(), 0);
}

void ModelTest::toJsonContainsAllKeys()
{
    Model model;
    const QJsonDocument document = QJsonDocument::fromJson(model.toJson().toUtf8());
    QVERIFY(document.isObject());

    QStringList keys = document.object().keys();
    QStringList expected = propertyNames();
    keys.sort();
    expected.sort();
    QCOMPARE(keys, expected);
    QCOMPARE(document.object().value(QStringLiteral("testId")).toInt(), -1);
}

/**
 * @brief Serializing a Model loaded from the fixture reproduces the fixture.
 */
void ModelTest::toJsonMatchesFixture()
{
    const QByteArray json = readFixture(QStringLiteral("FullResult.json"));
    Model model;
    QVERIFY(model.fromJson(QString::fromUtf8(json)));

    const QJsonObject expected = QJsonDocument::fromJson(json).object();
    const QJsonObject actual = QJsonDocument::fromJson(model.toJson().toUtf8()).object();
    QCOMPARE(actual, expected);
}

/**
 * @brief A Model built with the setters survives toJson() -> fromJson() unchanged.
 */
void ModelTest::toJsonFromJsonRoundTrip()
{
    Model source;
    source.setTestId(99);
    source.setHeader(QStringLiteral("Precious Metals"));
    source.setSubHeader(QStringLiteral("18K"));
    source.setDateSubHeader(QStringLiteral("2026-12-01"));
    source.setTable({ QVariantMap{ { QStringLiteral("element"), QStringLiteral("Au") },
                                   { QStringLiteral("concentration"), 75.0 } } });
    source.setChartData({ 10, 20, 30 });
    source.setTestInfo({ QVariantMap{ { QStringLiteral("label"), QStringLiteral("Lot") },
                                      { QStringLiteral("info"), QStringLiteral("B-2") } } });
    source.setGradeMatch({ QVariantMap{ { QStringLiteral("gradeName"), QStringLiteral("18K Yellow") } } });
    source.setTestErrorInfo(QStringLiteral("No Error"));
    source.setUserFactorName(QStringLiteral("UF-Gold"));
    source.setGradeMatchMessage(QStringLiteral("Match"));

    Model copy;
    QVERIFY(copy.fromJson(source.toJson()));

    QCOMPARE(copy.testId(), source.testId());
    QCOMPARE(copy.header(), source.header());
    QCOMPARE(copy.subHeader(), source.subHeader());
    QCOMPARE(copy.dateSubHeader(), source.dateSubHeader());
    QCOMPARE(copy.table().size(), 1);
    QCOMPARE(copy.table().first().value(QStringLiteral("element")).toString(), QStringLiteral("Au"));
    QCOMPARE(copy.table().first().value(QStringLiteral("concentration")).toDouble(), 75.0);
    QCOMPARE(copy.chartData(), source.chartData());
    QCOMPARE(copy.testInfo().first().toMap().value(QStringLiteral("info")).toString(), QStringLiteral("B-2"));
    QCOMPARE(copy.gradeMatch().first().toMap().value(QStringLiteral("gradeName")).toString(),
             QStringLiteral("18K Yellow"));
    QCOMPARE(copy.testErrorInfo(), source.testErrorInfo());
    QCOMPARE(copy.userFactorName(), source.userFactorName());
    QCOMPARE(copy.gradeMatchMessage(), source.gradeMatchMessage());
    QCOMPARE(copy.toJsonObject(), source.toJsonObject());
}

QTEST_GUILESS_MAIN(ModelTest)
#include "tst_model.moc"
