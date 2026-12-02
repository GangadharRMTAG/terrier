#include <QCoreApplication>

#include <QTest>
#include "../../xrfoffsetdatetime.h"

class XrfOffsetDateTimeTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    // Test cases
    void testDefaultConstructor_data();
    void testDefaultConstructor();
    void testExplicitPartsConstructor();
    void testFromStringParsing_data();
    void testFromStringParsing();
    void testSerializationRoundTrip();
    void testBoundaryMathMutations();
    void testComparisonOperators();
    void testZeroOffsetNormalization_data();
    void testZeroOffsetNormalization();
    void testGeneralParsing_data();
    void testGeneralParsing();
};

void XrfOffsetDateTimeTest::initTestCase() {
    // Ensure the runtime engine recognizes the class in the meta system
    qRegisterMetaType<XrfOffsetDateTime>("XrfOffsetDateTime");
}

void XrfOffsetDateTimeTest::testDefaultConstructor_data() {
    QTest::addColumn<bool>("expectedValid");
    QTest::newRow("Current time initialization") << true;
}

void XrfOffsetDateTimeTest::testDefaultConstructor() {
    XrfOffsetDateTime odt;
    QVERIFY(!odt.isValid());
    // CRITICAL: The default constructor must force local time to OffsetFromUTC spec!
    QCOMPARE(odt.timeSpec(), Qt::OffsetFromUTC);
}

void XrfOffsetDateTimeTest::testExplicitPartsConstructor() {
    QDate date(2024, 2, 29); // Leap day boundary check
    QTime time(23, 59, 59, 999);
    int targetOffset = 5.5 * 3600; // +05:30 offset (Indian Standard Time)

    XrfOffsetDateTime odt(date, time, targetOffset);

    QVERIFY(odt.isValid());
    QCOMPARE(odt.timeSpec(), Qt::OffsetFromUTC);
    QCOMPARE(odt.offsetFromUtc(), targetOffset);

    // Verify that extraction retains exact millisecond configurations
    QCOMPARE(odt.toQDateTime().time().msec(), 999);
}

void XrfOffsetDateTimeTest::testFromStringParsing_data() {
    QTest::addColumn<QString>("inputIsoString");
    QTest::addColumn<bool>("shouldBeValid");
    QTest::addColumn<int>("expectedOffsetSeconds");
    QTest::addColumn<QString>("expectedToStringPart");

    // ISO 8601 variations matching standard edge-cases
    QTest::newRow("Standard positive offset") << "2026-10-08T12:00:00.123+02:00" << true << 7200 << "+02:00";
    QTest::newRow("Negative offset with ms") << "2026-10-08T12:00:00.500-05:00" << true << -18000 << "-05:00";
    QTest::newRow("UTC text format Z conversion") << "2026-10-08T12:00:00.123Z" << true << 0 << "+00:00";
    QTest::newRow("+00:00 offset with ms") << "2026-10-08T12:00:00.123+00:00" << true << 0 << "+00:00";
    QTest::newRow("-00:00 offset with ms") << "2026-10-08T12:00:00.123-00:00" << true << 0 << "+00:00";
    QTest::newRow("Truncated zeros variant (.000ms drop)") << "2026-10-08T12:00:00Z" << true << 0 << "+00:00";
    QTest::newRow("Malformed parsing failure protection") << "This-Is-Not-A-Date" << false << 0 << "";
}

void XrfOffsetDateTimeTest::testFromStringParsing() {
    QFETCH(QString, inputIsoString);
    QFETCH(bool, shouldBeValid);
    QFETCH(int, expectedOffsetSeconds);
    QFETCH(QString, expectedToStringPart);

    XrfOffsetDateTime odt = XrfOffsetDateTime::fromString(inputIsoString);

    QCOMPARE(odt.isValid(), shouldBeValid);
    if (shouldBeValid) {
        // Core Guarantee: Even when parsing a "Z" UTC string, it normalizes into an explicit numeric OffsetFromUTC spec context
        QCOMPARE(odt.timeSpec(), Qt::OffsetFromUTC);
        QCOMPARE(odt.offsetFromUtc(), expectedOffsetSeconds);
        QVERIFY(odt.toString().contains(expectedToStringPart));
    }
}

void XrfOffsetDateTimeTest::testSerializationRoundTrip() {
    XrfOffsetDateTime original(QDate(2026, 12, 25), QTime(0, 0, 0, 0), -28800); // PST (-8 hours)

    // 1. JSON Roundtrip Validation
    QJsonValue json = original.toJson();
    XrfOffsetDateTime fromJson = XrfOffsetDateTime::fromJson(json);

    QVERIFY(fromJson.isValid());
    QCOMPARE(fromJson.timeSpec(), Qt::OffsetFromUTC);
    QCOMPARE(fromJson.offsetFromUtc(), -28800);
    QCOMPARE(fromJson, original);

    // 2. DataStream Binary Roundtrip Validation (Used by multi-threaded Signals/Slots)
    QByteArray buffer;
    {
        QDataStream out(&buffer, QIODevice::WriteOnly);
        out << original;
    }

    XrfOffsetDateTime fromStream;
    {
        QDataStream in(&buffer, QIODevice::ReadOnly);
        in >> fromStream;
    }

    QVERIFY(fromStream.isValid());
    QCOMPARE(fromStream.timeSpec(), Qt::OffsetFromUTC);
    QCOMPARE(fromStream.offsetFromUtc(), -28800);
    QCOMPARE(fromStream, original);
}

void XrfOffsetDateTimeTest::testBoundaryMathMutations() {
    // Testing calendar date rolling boundaries (Leap Year transition)
    XrfOffsetDateTime base(QDate(2024, 2, 28), QTime(12, 0, 0, 0), 3600); // 2024 is a leap year

    XrfOffsetDateTime addedDay = base.addDays(1);
    QCOMPARE(addedDay.toQDateTime().date(), QDate(2024, 2, 29));
    QCOMPARE(addedDay.timeSpec(), Qt::OffsetFromUTC); // Slicing preservation check

    XrfOffsetDateTime addedMs = base.addMSecs(1000);
    QCOMPARE(addedMs.toQDateTime().time(), QTime(12, 0, 1, 0));
    QCOMPARE(addedMs.timeSpec(), Qt::OffsetFromUTC); // Slicing preservation check
}

void XrfOffsetDateTimeTest::testComparisonOperators() {
    // Enforcing absolute point-in-time timeline validation across different offset zones
    XrfOffsetDateTime timeInBerlin = XrfOffsetDateTime::fromString("2026-10-08T14:00:00.000+02:00"); // 12:00 UTC
    XrfOffsetDateTime timeInLondon = XrfOffsetDateTime::fromString("2026-10-08T13:00:00.000+01:00"); // 12:00 UTC
    XrfOffsetDateTime timeInNewYork = XrfOffsetDateTime::fromString("2026-10-08T08:00:00.000-04:00"); // 12:00 UTC

    // Operators should look past nominal clock face values and verify universal point-in-time equality
    QVERIFY(timeInBerlin == timeInLondon);
    QVERIFY(timeInLondon == timeInNewYork);

    XrfOffsetDateTime slightlyLater = timeInBerlin.addMSecs(1);
    QVERIFY(slightlyLater > timeInBerlin);
    QVERIFY(timeInBerlin < slightlyLater);
}


void XrfOffsetDateTimeTest::testZeroOffsetNormalization_data() {
    QTest::addColumn<QString>("inputIsoString");
    QTest::addColumn<QString>("expectedOutputString");

    // Explicitly targeting the UTC/Z boundary scenarios
    QTest::newRow("UTC text format Z conversion")
        << "2026-10-08T12:00:00.123Z" << "2026-10-08T12:00:00.123+00:00";

    QTest::newRow("UTC text format with dropped ms zeros")
        << "2026-10-08T12:00:00Z" << "2026-10-08T12:00:00.000+00:00";

    QTest::newRow("Literal zero offset input string")
        << "2026-10-08T12:00:00.123+00:00" << "2026-10-08T12:00:00.123+00:00";
}

void XrfOffsetDateTimeTest::testZeroOffsetNormalization() {
    QFETCH(QString, inputIsoString);
    QFETCH(QString, expectedOutputString);

    // 1. Parse the ISO string
    XrfOffsetDateTime odt = XrfOffsetDateTime::fromString(inputIsoString);

    // 2. Structural & Behavior Verifications
    QVERIFY(odt.isValid());

    // CRITICAL: Ensure Qt's optimization engine didn't degrade the spec back to Qt::UTC
    QCOMPARE(odt.timeSpec(), Qt::OffsetFromUTC);
    QCOMPARE(odt.offsetFromUtc(), 0);

    // 3. String Verification
    QCOMPARE(odt.toString(), expectedOutputString);
}

void XrfOffsetDateTimeTest::testGeneralParsing_data() {
    QTest::addColumn<QString>("inputIsoString");
    QTest::addColumn<bool>("shouldBeValid");
    QTest::addColumn<int>("expectedOffsetSeconds");
    QTest::addColumn<QString>("expectedSuffix");

    QTest::newRow("Standard positive offset") << "2026-10-08T12:00:00.123+02:00" << true << 7200 << "+02:00";
    QTest::newRow("Negative offset with ms")  << "2026-10-08T12:00:00.500-05:00" << true << -18000 << "-05:00";
    QTest::newRow("Malformed parsing check")   << "Not-A-Valid-Timestamp"         << false << 0 << "";
}

void XrfOffsetDateTimeTest::testGeneralParsing() {
    QFETCH(QString, inputIsoString);
    QFETCH(bool, shouldBeValid);
    QFETCH(int, expectedOffsetSeconds);
    QFETCH(QString, expectedSuffix);

    XrfOffsetDateTime odt = XrfOffsetDateTime::fromString(inputIsoString);

    QCOMPARE(odt.isValid(), shouldBeValid);
    if (shouldBeValid) {
        QCOMPARE(odt.timeSpec(), Qt::OffsetFromUTC);
        QCOMPARE(odt.offsetFromUtc(), expectedOffsetSeconds);
        QVERIFY(odt.toString().endsWith(expectedSuffix));
    }
}


QTEST_MAIN(XrfOffsetDateTimeTest)
#include "main.moc"
