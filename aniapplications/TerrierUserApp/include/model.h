/**
 * @file      include/model.h
 * @brief     Declares the Model class representing a single analysis result entry.
 * @details   Represents a single analysis result entry with header, sub-header,
 *            date information, and table data.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef MODEL_H
#define MODEL_H

#include <QObject>
#include <QJsonObject>
#include <QList>
#include <QVariant>
#include <QVariantMap>

/**
 * @class Model
 * @brief A single analysis result entry (one test) shown on the Results page.
 * @details Holds the header texts, chemistry table, spectrum samples, test notes,
 * grade match information and error/user-factor details of one test, as received
 * from the middleware.
 */
class Model : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int testId READ testId WRITE setTestId NOTIFY testIdChanged)
    Q_PROPERTY(QString header READ header WRITE setHeader NOTIFY headerChanged)              ///< Property for the main header (method name)
    Q_PROPERTY(QString subHeader READ subHeader WRITE setSubHeader NOTIFY subHeaderChanged)  ///< Property for the subheader (grade name)
    Q_PROPERTY(QString dateSubHeader READ dateSubHeader WRITE setDateSubHeader NOTIFY dateSubHeaderChanged FINAL)  ///< Property for date and TID name
    Q_PROPERTY(QList<QVariantMap> table READ table WRITE setTable NOTIFY tableChanged)       ///< Property for the table data (element results)
    Q_PROPERTY(QList<quint32> chartData READ chartData WRITE setChartData NOTIFY chartDataChanged)
    Q_PROPERTY(QVariantList testInfo READ testInfo WRITE setTestInfo NOTIFY testInfoChanged)
    Q_PROPERTY(QVariantList gradeMatch READ gradeMatch WRITE setGradeMatch NOTIFY gradeMatchChanged)
    Q_PROPERTY(QString testErrorInfo READ testErrorInfo WRITE setTestErrorInfo NOTIFY testErrorInfoChanged)
    Q_PROPERTY(QString userFactorName READ userFactorName WRITE setUserFactorName NOTIFY userFactorNameChanged)
    Q_PROPERTY(QString gradeMatchMessage READ gradeMatchMessage WRITE setGradeMatchMessage NOTIFY gradeMatchMessageChanged)



public:
    /**
     * @brief Creates an empty result entry.
     * @param parent Optional QObject parent.
     */
    explicit Model(QObject *parent = nullptr);

    /**
     * @brief Returns the middleware identifier of the test.
     * @return Test id, or -1 if not set.
     */
    int testId() const;
    /**
     * @brief Sets the middleware identifier of the test.
     * @param testId New test id.
     */
    void setTestId(int testId);

    /**
     * @brief Returns the main header text of the result card.
     * @return Header text.
     */
    QString header() const;

    /**
     * @brief Sets the main header text of the result card.
     * @param newHeader New header text.
     */
    void setHeader(const QString &newHeader);

    /**
     * @brief Returns the sub-header text (e.g. method or grade).
     * @return Sub-header text.
     */
    QString subHeader() const;

    /**
     * @brief Sets the sub-header text.
     * @param newSubHeader New sub-header text.
     */
    void setSubHeader(const QString &newSubHeader);

    /**
     * @brief Returns the chemistry table rows (one map per element).
     * @return List of row maps.
     */
    QList<QVariantMap> table() const;

    /**
     * @brief Sets the chemistry table rows.
     * @param newTable New list of row maps.
     */
    void setTable(const QList<QVariantMap> &newTable);

    /**
     * @brief Returns the date/time text of the test.
     * @return Formatted date text.
     */
    QString dateSubHeader() const;

    /**
     * @brief Sets the date/time text of the test.
     * @param newDateSubHeader New date text.
     */
    void setDateSubHeader(const QString &newDateSubHeader);

    /**
     * @brief Returns the spectrum sample counts used by the spectrum chart.
     * @return Spectrum channel counts.
     */
    QList<quint32> chartData() const;
    /**
     * @brief Sets the spectrum sample counts.
     * @param newChartData New spectrum channel counts.
     */
    void setChartData(const QList<quint32> &newChartData);

    /**
     * @brief Returns the test notes / metadata entries.
     * @return List of note entries.
     */
    QVariantList testInfo() const;
    /**
     * @brief Sets the test notes / metadata entries.
     * @param newTestInfo New list of note entries.
     */
    void setTestInfo(const QVariantList &newTestInfo);

    /**
     * @brief Returns the grade match candidates for this test.
     * @return List of grade match entries (grade name and match number).
     */
    QVariantList gradeMatch() const;
    /**
     * @brief Sets the grade match candidates.
     * @param newGradeMatch New list of grade match entries.
     */
    void setGradeMatch(const QVariantList &newGradeMatch);

    /**
     * @brief Returns the error reported for this test, if any.
     * @return Error text, or an empty / "No Error" string.
     */
    QString testErrorInfo() const;
    /**
     * @brief Sets the error reported for this test.
     * @param newTestErrorInfo New error text.
     */
    void setTestErrorInfo(const QString &newTestErrorInfo);

    /**
     * @brief Returns the name of the user factor applied to this test.
     * @return User factor name, or empty if none.
     */
    QString userFactorName() const;
    /**
     * @brief Sets the name of the user factor applied to this test.
     * @param newUserFactorName New user factor name.
     */
    void setUserFactorName(const QString &newUserFactorName);

    /**
     * @brief Returns the grade match status message.
     * @return Grade match message.
     */
    QString gradeMatchMessage() const;
    /**
     * @brief Sets the grade match status message.
     * @param newGradeMatchMessage New grade match message.
     */
    void setGradeMatchMessage(const QString &newGradeMatchMessage);

    /**
     * @brief Fills every property from a JSON object.
     * @details Each property is read from the key of the same name. A missing key
     * resets the property to its default (-1 for testId, empty otherwise). If any
     * present key has the wrong JSON type, nothing is changed and @c false is returned.
     * @param jsonObject Object whose keys match the property names.
     * @return @c true if all present keys had the expected type.
     */
    bool fromJsonObject(const QJsonObject &jsonObject);
    /**
     * @brief Parses a JSON string and fills every property from it.
     * @param json JSON text containing one object (see fromJsonObject()).
     * @return @c true if the text is a valid JSON object and fromJsonObject() succeeded.
     */
    bool fromJson(const QString &json);
    /**
     * @brief Serializes every property into a JSON object keyed by property name.
     * @return JSON object representing this result.
     */
    QJsonObject toJsonObject() const;
    /**
     * @brief Serializes every property into compact JSON text.
     * @return JSON text representing this result.
     */
    QString toJson() const;

signals:
    /**
     * @brief Emitted when testId changes.
     */
    void testIdChanged();
    /**
     * @brief Emitted when header changes.
     */
    void headerChanged();

    /**
     * @brief Emitted when subHeader changes.
     */
    void subHeaderChanged();

    /**
     * @brief Emitted when the chemistry table changes.
     */
    void tableChanged();

    /**
     * @brief Emitted when dateSubHeader changes.
     */
    void dateSubHeaderChanged();

    /**
     * @brief Emitted when the spectrum data changes.
     */
    void chartDataChanged();

    /**
     * @brief Emitted when the test notes change.
     */
    void testInfoChanged();

    /**
     * @brief Emitted when the grade match candidates change.
     */
    void gradeMatchChanged();

    /**
     * @brief Emitted when the test error text changes.
     */
    void testErrorInfoChanged();

    /**
     * @brief Emitted when the user factor name changes.
     */
    void userFactorNameChanged();

    /**
     * @brief Emitted when the grade match message changes.
     */
    void gradeMatchMessageChanged();

private:
    int m_testId = -1;  ///< Middleware test id (-1 = unset).
    QString m_header;  ///< Main header text.
    QString m_subHeader;  ///< Sub-header text.
    QList<QVariantMap> m_table;  ///< Chemistry table rows.

    QString m_dateSubHeader;  ///< Date/time text.
    QList<quint32> m_chartData;  ///< Spectrum channel counts.
    QVariantList m_testInfo;  ///< Test notes / metadata.
    QVariantList m_gradeMatch;  ///< Grade match candidates.

    QString m_testErrorInfo;  ///< Test error text.
    QString m_userFactorName;  ///< Applied user factor name.
    QString m_gradeMatchMessage;  ///< Grade match status message.
};

#endif // MODEL_H
