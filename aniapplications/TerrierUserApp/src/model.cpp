/**
 * @file      src/model.cpp
 * @brief     Implementation of the Model class.
 * @details   Implements the Model getters, setters, and property change notifications.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "../include/model.h"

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
