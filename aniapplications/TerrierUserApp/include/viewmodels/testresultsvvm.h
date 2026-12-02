/**
 * @file      include/viewmodels/testresultsvvm.h
 * @brief     View-model for test result list navigation and pagination.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef TESTRESULTSVM_H
#define TESTRESULTSVM_H

#include <QObject>

class RemoteAnalysisManager;

/**
 * @class TestResultsVm
 * @brief View-model that pages results in and out as the user swipes through them.
 * @note Not currently built into the application target.
 */
class TestResultsVm : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int triggerThreshold READ triggerThreshold NOTIFY triggerThresholdChanged)

public:
    /**
     * @brief Creates the view-model on top of the analysis manager.
     * @param analysis Analysis manager providing the results (not owned).
     * @param parent Optional QObject parent.
     */
    explicit TestResultsVm(RemoteAnalysisManager *analysis, QObject *parent = nullptr);

    /**
     * @brief Returns the number of remaining rows that triggers loading more results.
     * @return Trigger threshold.
     */
    int triggerThreshold() const;

    /**
     * @brief Loads older or newer results when the visible index nears either end.
     * @param currentIndex Index of the result now shown.
     * @param previousIndex Index of the result shown before.
     * @param itemCount Number of results currently loaded.
     */
    Q_INVOKABLE void onCurrentIndexChanged(int currentIndex, int previousIndex,
                                           int itemCount);
    /**
     * @brief Reloads the first page of results from the middleware.
     */
    Q_INVOKABLE void reloadData();

signals:
    /**
     * @brief Emitted when the trigger threshold changes.
     */
    void triggerThresholdChanged();

private:
    RemoteAnalysisManager *m_analysis = nullptr;  ///< Analysis manager (not owned).
};

#endif // TESTRESULTSVM_H
