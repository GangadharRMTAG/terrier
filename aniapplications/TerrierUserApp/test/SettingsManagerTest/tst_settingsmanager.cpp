/**
 * @file      test/SettingsManagerTest/tst_settingsmanager.cpp
 * @brief     QTest suite for the SettingsManager class.
 * @details   Exercises every Q_PROPERTY of SettingsManager and checks that each
 *            setter emits its change signal only when the value actually changes.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QMetaProperty>
#include <QSignalSpy>
#include <QTest>

#include "include/viewmodels/settingsmanager.h"

/**
 * @class SettingsManagerTest
 * @brief Unit tests for SettingsManager.
 */
class SettingsManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultValues();
    void propertyRoundTrip_data();
    void propertyRoundTrip();
    void everyPropertyIsCovered();
    void notesTemplates();
    void emptyNotesTemplateListClearsTemplates();

private:
    static QStringList propertyNames();
};

/**
 * @brief Names of all properties SettingsManager declares itself.
 */
QStringList SettingsManagerTest::propertyNames()
{
    return { QStringLiteral("beamConfiguration"), QStringLiteral("elementOrder"),
             QStringLiteral("exportSettings"), QStringLiteral("notesSettings"),
             QStringLiteral("notesTemplateList"), QStringLiteral("exportTemplateList"),
             QStringLiteral("pdfTemplateList"), QStringLiteral("methodDisplay"),
             QStringLiteral("multipleTestSettings"), QStringLiteral("batchModeTemplateList"),
             QStringLiteral("userList"), QStringLiteral("userFactorTemplateList"),
             QStringLiteral("activeUserFactor"), QStringLiteral("sampleRegionTable"),
             QStringLiteral("regionsOfInterest"), QStringLiteral("gradeMatchSettings"),
             QStringLiteral("gradeListByBase"), QStringLiteral("gradeLibraries"),
             QStringLiteral("trampLibraries") };
}

void SettingsManagerTest::defaultValues()
{
    SettingsManager settings;
    for (const QString &name : propertyNames()) {
        const QVariant value = settings.property(name.toLatin1().constData());
        QVERIFY2(value.isValid(), qPrintable(name));
        if (value.metaType() == QMetaType::fromType<QVariantMap>())
            QVERIFY2(value.toMap().isEmpty(), qPrintable(name));
        else if (value.metaType() == QMetaType::fromType<QStringList>())
            QVERIFY2(value.toStringList().isEmpty(), qPrintable(name));
        else
            QVERIFY2(value.toString().isEmpty(), qPrintable(name));
    }
}

void SettingsManagerTest::propertyRoundTrip_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QVariant>("value");

    const QVariantMap map{ { QStringLiteral("enabled"), true },
                           { QStringLiteral("count"), 3 },
                           { QStringLiteral("name"), QStringLiteral("value") } };
    const QStringList list{ QStringLiteral("first"), QStringLiteral("second") };

    for (const QString &name : propertyNames()) {
        const QMetaProperty property = SettingsManager::staticMetaObject.property(
            SettingsManager::staticMetaObject.indexOfProperty(name.toLatin1().constData()));
        QVariant value;
        if (property.metaType() == QMetaType::fromType<QVariantMap>())
            value = map;
        else if (property.metaType() == QMetaType::fromType<QStringList>())
            value = list;
        else
            value = QStringLiteral("UF-Steel");
        QTest::newRow(name.toLatin1().constData()) << name << value;
    }
}

/**
 * @brief Each property: WRITE stores the value, READ returns it, NOTIFY fires once,
 * and writing the same value again does not fire NOTIFY.
 */
void SettingsManagerTest::propertyRoundTrip()
{
    QFETCH(QString, name);
    QFETCH(QVariant, value);

    SettingsManager settings;
    const QMetaObject *meta = settings.metaObject();
    const int index = meta->indexOfProperty(name.toLatin1().constData());
    QVERIFY2(index >= 0, qPrintable(QStringLiteral("missing property ") + name));
    const QMetaProperty property = meta->property(index);
    QVERIFY(property.isReadable());
    QVERIFY(property.isWritable());
    QVERIFY(property.hasNotifySignal());

    QSignalSpy spy(&settings, property.notifySignal());
    QVERIFY(spy.isValid());

    QVERIFY(property.write(&settings, value));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(property.read(&settings), value);

    QVERIFY(property.write(&settings, value));
    QCOMPARE(spy.count(), 1);
}

/**
 * @brief Fails if a property is added to SettingsManager without being added to this suite.
 */
void SettingsManagerTest::everyPropertyIsCovered()
{
    const QMetaObject *meta = &SettingsManager::staticMetaObject;
    QStringList declared;
    for (int i = meta->propertyOffset(); i < meta->propertyCount(); ++i)
        declared.append(QString::fromLatin1(meta->property(i).name()));

    QStringList expected = propertyNames();
    declared.sort();
    expected.sort();
    QCOMPARE(declared, expected);
}

void SettingsManagerTest::notesTemplates()
{
    SettingsManager settings;
    QSignalSpy spy(&settings, &SettingsManager::notesTemplateChanged);

    QVERIFY(!settings.activeNotesTemplate(QStringLiteral("Default")).isValid());

    const QVariantMap data{ { QStringLiteral("fields"), QStringList{ QStringLiteral("Lot") } } };
    settings.setNotesTemplate(QStringLiteral("Default"), data);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(settings.activeNotesTemplate(QStringLiteral("Default")), QVariant(data));

    settings.setNotesTemplate(QString(), data);
    QCOMPARE(spy.count(), 1);
}

void SettingsManagerTest::emptyNotesTemplateListClearsTemplates()
{
    SettingsManager settings;
    settings.setNotesTemplateList({ QStringLiteral("Default") });
    settings.setNotesTemplate(QStringLiteral("Default"), QStringLiteral("data"));
    QVERIFY(settings.activeNotesTemplate(QStringLiteral("Default")).isValid());

    QSignalSpy spy(&settings, &SettingsManager::notesTemplateListChanged);
    settings.setNotesTemplateList({});
    QCOMPARE(spy.count(), 1);
    QVERIFY(!settings.activeNotesTemplate(QStringLiteral("Default")).isValid());
}

QTEST_GUILESS_MAIN(SettingsManagerTest)
#include "tst_settingsmanager.moc"
