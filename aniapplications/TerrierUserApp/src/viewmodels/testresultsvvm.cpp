/**
 * @file      src/viewmodels/testresultsvvm.cpp
 * @brief     Implementation of TestResultsVm.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/testresultsvvm.h"
#include "include/managers/remoteanalysismanager.h"

/**
 * @brief Creates the view-model on top of the analysis manager.
 */
TestResultsVm::TestResultsVm(RemoteAnalysisManager *analysis, QObject *parent)
    : QObject(parent)
    , m_analysis(analysis)
{
    connect(m_analysis, &RemoteAnalysisManager::snapshotChanged,
            this, &TestResultsVm::triggerThresholdChanged);
}

/**
 * @brief Returns the number of remaining rows that triggers loading more results.
 */
int TestResultsVm::triggerThreshold() const
{
    return m_analysis->triggerThreshold();
}

/**
 * @brief Loads older or newer results when the visible index nears either end.
 */
void TestResultsVm::onCurrentIndexChanged(int currentIndex, int previousIndex,
                                          int itemCount)
{
    m_analysis->resetSorting();

    qDebug()<<"claedddddddddddddddddddddddddddddddddd";
    if (currentIndex == 0)
        return;

    const int trigger = m_analysis->triggerThreshold();
    qDebug()<<"triggertriggertriggertriggertriggertriggertriggertriggertriggertriggertriggertriggertriggertrigger"<<trigger;

    if (currentIndex > previousIndex) {
        if (itemCount - currentIndex == trigger)
            m_analysis->addOlderRecords();
    } else if (currentIndex < previousIndex) {
        if (itemCount - currentIndex == (itemCount - trigger))
            m_analysis->addNewerRecords();
    }
}

/**
 * @brief Reloads the first page of results from the middleware.
 */
void TestResultsVm::reloadData()
{
    m_analysis->loadInitialData();
}
