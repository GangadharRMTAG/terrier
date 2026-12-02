/**
 * @file      src/model.cpp
 * @brief     Implementation of the Model class.
 * @details   Implements the Model getters, setters, property change notifications
 *            and JSON (de)serialization.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "../include/model.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>

namespace {

/**
 * @brief Returns true if @p value is absent (undefined or null).
 */
bool isAbsent(const QJsonValue &value)
{
    return value.isUndefined() || value.isNull();
}

/**
 * @brief Returns true if @p value is absent or a string.
 */
bool isOptionalString(const QJsonValue &value)
{
    return isAbsent(value) || value.isString();
}

/**
 * @brief Returns true if @p value is absent or an array whose elements are all objects.
 */
bool isOptionalObjectArray(const QJsonValue &value)
{
    if (isAbsent(value))
        return true;
    if (!value.isArray())
        return false;
    for (const QJsonValue &element : value.toArray()) {
        if (!element.isObject())
            return false;
    }
    return true;
}

/**
 * @brief Returns true if @p value is absent or an array of non-negative numbers.
 */
bool isOptionalCountArray(const QJsonValue &value)
{
    if (isAbsent(value))
        return true;
    if (!value.isArray())
        return false;
    for (const QJsonValue &element : value.toArray()) {
        if (!element.isDouble() || element.toDouble() < 0)
            return false;
    }
    return true;
}

/**
 * @brief Returns true if @p value is absent or an array.
 */
bool isOptionalArray(const QJsonValue &value)
{
    return isAbsent(value) || value.isArray();
}

} // namespace

/**
 * @brief Creates an empty result entry.
 */
Model::Model(QObject *parent)
    : QObject{parent}
{}

/**
 * @brief Returns the middleware identifier of the test.
 */
int Model::testId() const
{
    return m_testId;
}

/**
 * @brief Sets the middleware identifier of the test.
 */
void Model::setTestId(int testId)
{
    if (m_testId == testId)
        return;
    m_testId = testId;
    emit testIdChanged();
}

/**
 * @brief Returns the main header text of the result card.
 */
QString Model::header() const
{
    return m_header;
}

/**
 * @brief Sets the main header text of the result card.
 */
void Model::setHeader(const QString &newHeader)
{
    if (m_header == newHeader)
        return;
    m_header = newHeader;
    emit headerChanged();
}

/**
 * @brief Returns the sub-header text (e.g. method or grade).
 */
QString Model::subHeader() const
{
    return m_subHeader;
}

/**
 * @brief Sets the sub-header text.
 */
void Model::setSubHeader(const QString &newSubHeader)
{
    if (m_subHeader == newSubHeader)
        return;
    m_subHeader = newSubHeader;
    emit subHeaderChanged();
}

/**
 * @brief Returns the chemistry table rows (one map per element).
 */
QList<QVariantMap> Model::table() const
{
    return m_table;
}

/**
 * @brief Sets the chemistry table rows.
 */
void Model::setTable(const QList<QVariantMap> &newTable)
{
    if (m_table == newTable)
        return;
    m_table = newTable;
    emit tableChanged();
}

/**
 * @brief Returns the date/time text of the test.
 */
QString Model::dateSubHeader() const
{
    return m_dateSubHeader;
}

/**
 * @brief Sets the date/time text of the test.
 */
void Model::setDateSubHeader(const QString &newDateSubHeader)
{
    if (m_dateSubHeader == newDateSubHeader)
        return;
    m_dateSubHeader = newDateSubHeader;
    emit dateSubHeaderChanged();
}

/**
 * @brief Returns the spectrum sample counts used by the spectrum chart.
 */
QList<quint32> Model::chartData() const
{
    return m_chartData;
}

/**
 * @brief Sets the spectrum sample counts.
 */
void Model::setChartData(const QList<quint32> &newChartData)
{
    if (m_chartData == newChartData)
        return;
    m_chartData = newChartData;
    emit chartDataChanged();
}

/**
 * @brief Returns the test notes / metadata entries.
 */
QVariantList Model::testInfo() const
{
    return m_testInfo;
}

/**
 * @brief Sets the test notes / metadata entries.
 */
void Model::setTestInfo(const QVariantList &newTestInfo)
{
    if (m_testInfo == newTestInfo)
        return;
    m_testInfo = newTestInfo;
    emit testInfoChanged();
}

/**
 * @brief Returns the grade match candidates for this test.
 */
QVariantList Model::gradeMatch() const
{
    return m_gradeMatch;
}

/**
 * @brief Sets the grade match candidates.
 */
void Model::setGradeMatch(const QVariantList &newGradeMatch)
{
    if (m_gradeMatch == newGradeMatch)
        return;

    m_gradeMatch = newGradeMatch;
    emit gradeMatchChanged();
}

/**
 * @brief Returns the error reported for this test, if any.
 */
QString Model::testErrorInfo() const
{
    return m_testErrorInfo;
}

/**
 * @brief Sets the error reported for this test.
 */
void Model::setTestErrorInfo(const QString &newTestErrorInfo)
{
    if (m_testErrorInfo == newTestErrorInfo)
        return;
    m_testErrorInfo = newTestErrorInfo;
    emit testErrorInfoChanged();
}

/**
 * @brief Returns the name of the user factor applied to this test.
 */
QString Model::userFactorName() const
{
    return m_userFactorName;
}

/**
 * @brief Sets the name of the user factor applied to this test.
 */
void Model::setUserFactorName(const QString &newUserFactorName)
{
    if (m_userFactorName == newUserFactorName)
        return;
    m_userFactorName = newUserFactorName;
    emit userFactorNameChanged();
}

/**
 * @brief Returns the grade match status message.
 */
QString Model::gradeMatchMessage() const
{
    return m_gradeMatchMessage;
}

/**
 * @brief Sets the grade match status message.
 */
void Model::setGradeMatchMessage(const QString &newGradeMatchMessage)
{
    if (m_gradeMatchMessage == newGradeMatchMessage)
        return;
    m_gradeMatchMessage = newGradeMatchMessage;
    emit gradeMatchMessageChanged();
}

/**
 * @brief Fills every property from a JSON object (missing keys reset to defaults).
 */
bool Model::fromJsonObject(const QJsonObject &jsonObject)
{
    const QJsonValue testIdValue = jsonObject.value(QStringLiteral("testId"));
    const QJsonValue headerValue = jsonObject.value(QStringLiteral("header"));
    const QJsonValue subHeaderValue = jsonObject.value(QStringLiteral("subHeader"));
    const QJsonValue dateSubHeaderValue = jsonObject.value(QStringLiteral("dateSubHeader"));
    const QJsonValue tableValue = jsonObject.value(QStringLiteral("table"));
    const QJsonValue chartDataValue = jsonObject.value(QStringLiteral("chartData"));
    const QJsonValue testInfoValue = jsonObject.value(QStringLiteral("testInfo"));
    const QJsonValue gradeMatchValue = jsonObject.value(QStringLiteral("gradeMatch"));
    const QJsonValue testErrorInfoValue = jsonObject.value(QStringLiteral("testErrorInfo"));
    const QJsonValue userFactorNameValue = jsonObject.value(QStringLiteral("userFactorName"));
    const QJsonValue gradeMatchMessageValue = jsonObject.value(QStringLiteral("gradeMatchMessage"));

    // Validate everything first so a bad document leaves the object untouched.
    if (!(isAbsent(testIdValue) || testIdValue.isDouble())
        || !isOptionalString(headerValue)
        || !isOptionalString(subHeaderValue)
        || !isOptionalString(dateSubHeaderValue)
        || !isOptionalObjectArray(tableValue)
        || !isOptionalCountArray(chartDataValue)
        || !isOptionalArray(testInfoValue)
        || !isOptionalArray(gradeMatchValue)
        || !isOptionalString(testErrorInfoValue)
        || !isOptionalString(userFactorNameValue)
        || !isOptionalString(gradeMatchMessageValue)) {
        return false;
    }

    QList<QVariantMap> table;
    for (const QJsonValue &row : tableValue.toArray())
        table.append(row.toObject().toVariantMap());

    QList<quint32> chartData;
    for (const QJsonValue &sample : chartDataValue.toArray())
        chartData.append(static_cast<quint32>(sample.toInteger()));

    setTestId(testIdValue.toInt(-1));
    setHeader(headerValue.toString());
    setSubHeader(subHeaderValue.toString());
    setDateSubHeader(dateSubHeaderValue.toString());
    setTable(table);
    setChartData(chartData);
    setTestInfo(testInfoValue.toArray().toVariantList());
    setGradeMatch(gradeMatchValue.toArray().toVariantList());
    setTestErrorInfo(testErrorInfoValue.toString());
    setUserFactorName(userFactorNameValue.toString());
    setGradeMatchMessage(gradeMatchMessageValue.toString());
    return true;
}

/**
 * @brief Parses a JSON string and fills every property from it.
 */
bool Model::fromJson(const QString &json)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return false;

    return fromJsonObject(document.object());
}

/**
 * @brief Serializes every property into a JSON object keyed by property name.
 */
QJsonObject Model::toJsonObject() const
{
    QJsonArray table;
    for (const QVariantMap &row : m_table)
        table.append(QJsonObject::fromVariantMap(row));

    QJsonArray chartData;
    for (quint32 sample : m_chartData)
        chartData.append(static_cast<qint64>(sample));

    QJsonObject object;
    object.insert(QStringLiteral("testId"), m_testId);
    object.insert(QStringLiteral("header"), m_header);
    object.insert(QStringLiteral("subHeader"), m_subHeader);
    object.insert(QStringLiteral("dateSubHeader"), m_dateSubHeader);
    object.insert(QStringLiteral("table"), table);
    object.insert(QStringLiteral("chartData"), chartData);
    object.insert(QStringLiteral("testInfo"), QJsonArray::fromVariantList(m_testInfo));
    object.insert(QStringLiteral("gradeMatch"), QJsonArray::fromVariantList(m_gradeMatch));
    object.insert(QStringLiteral("testErrorInfo"), m_testErrorInfo);
    object.insert(QStringLiteral("userFactorName"), m_userFactorName);
    object.insert(QStringLiteral("gradeMatchMessage"), m_gradeMatchMessage);
    return object;
}

/**
 * @brief Serializes every property into compact JSON text.
 */
QString Model::toJson() const
{
    return QString::fromUtf8(QJsonDocument(toJsonObject()).toJson(QJsonDocument::Compact));
}
