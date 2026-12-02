/**
 * @file      src/viewmodels/testresultlistmodel.cpp
 * @brief     Implementation of TestResultListModel.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/testresultlistmodel.h"
#include "include/managers/remoteanalysismanager.h"

/**
 * @brief Creates the model and connects it to the manager's change notifications.
 */
TestResultListModel::TestResultListModel(RemoteAnalysisManager *manager, QObject *parent)
    : QAbstractListModel(parent)
    , m_manager(manager)
{
    connect(m_manager, &RemoteAnalysisManager::dataAboutToReset, this, [this]() {
        beginResetModel();
    });
    connect(m_manager, &RemoteAnalysisManager::dataReset, this, [this]() {
        endResetModel();
    });

    connect(m_manager, &RemoteAnalysisManager::rowsAboutToBeInserted,
            this, [this](int first, int last) {
        beginInsertRows(QModelIndex(), first, last);
    });
    connect(m_manager, &RemoteAnalysisManager::rowsInserted,
            this, [this](int, int) {
        endInsertRows();
    });

    connect(m_manager, &RemoteAnalysisManager::rowsAboutToBeRemoved,
            this, [this](int first, int last) {
        beginRemoveRows(QModelIndex(), first, last);
    });
    connect(m_manager, &RemoteAnalysisManager::rowsRemoved,
            this, [this](int, int) {
        endRemoveRows();
    });
}

/**
 * @brief Returns the number of loaded results.
 */
int TestResultListModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_manager->results().size();
}

/**
 * @brief Returns the data of one result for the given role.
 */
QVariant TestResultListModel::data(const QModelIndex &index, int role) const
{
    const auto &results = m_manager->results();
    if (!index.isValid() || index.row() >= results.size())
        return QVariant();

    Model *model = results.at(index.row());

    switch (role) {
    case HeaderRole: return model->header();
    case SubHeaderRole: return model->subHeader();
    case DateSubHeaderRole: return model->dateSubHeader();
    /**
     * @brief Handles from value.
     */
    case TableRole: return QVariant::fromValue(model->table());
    /**
     * @brief Handles from value.
     */
    case ChartData: return QVariant::fromValue(model->chartData());
    case TestInfoRole: return model->testInfo();
    case GradeMatchRole:return model->gradeMatch();
    case TestErrorInfoRole:return model->testErrorInfo();
    case UserFactorNameRole:return model->userFactorName();
    case GradeMatchMessageRole:return model->gradeMatchMessage();
    default: return QVariant();
    }
}

/**
 * @brief Returns the QML role names of ContactRoles.
 */
QHash<int, QByteArray> TestResultListModel::roleNames() const
{
    return {
        {HeaderRole, "header"},
        {SubHeaderRole, "subHeader"},
        {DateSubHeaderRole, "dateSubHeader"},
        {TableRole, "table"},
        {ChartData, "chartData"},
        {TestInfoRole, "testInfo"},
        {GradeMatchRole, "gradeMatch"},
        {TestErrorInfoRole, "testErrorInfo"},
        {UserFactorNameRole, "userFactorName"},
        {GradeMatchMessageRole, "gradeMatchMessage"}
    };
}
