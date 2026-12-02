/**
 * @file      src/viewmodels/chemistrytablevm.cpp
 * @brief     Implementation of ChemistryTableVm.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/chemistrytablevm.h"
#include "include/managers/remoteanalysismanager.h"

/**
 * @brief Creates the view-model and forwards the manager's sortChanged() signal.
 */
ChemistryTableVm::ChemistryTableVm(RemoteAnalysisManager *analysis, QObject *parent)
    : QObject(parent)
    , m_analysis(analysis)
{
    connect(m_analysis, &RemoteAnalysisManager::sortChanged,
            this, &ChemistryTableVm::sortChanged);
}

/**
 * @brief Disconnects from the analysis manager.
 */
ChemistryTableVm::~ChemistryTableVm()
{
    disconnect(m_analysis, &RemoteAnalysisManager::sortChanged,
               this, &ChemistryTableVm::sortChanged);

}
/**
 * @brief Returns the column (role) used for the last sort.
 */
int ChemistryTableVm::lastSortedColumn() const
{
    return m_analysis->lastSortedColumn();
}

/**
 * @brief Returns the current sort order.
 */
int ChemistryTableVm::currentOrder() const
{
    return m_analysis->currentOrder();
}

/**
 * @brief Sorts the chemistry tables by the given column.
 */
void ChemistryTableVm::sortTable(int role)
{
    m_analysis->sortTable(role);
}

/**
 * @brief Restores the default chemistry table ordering.
 */
void ChemistryTableVm::resetSorting()
{
    m_analysis->resetSorting();
}
