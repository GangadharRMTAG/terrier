/**
 * @file      include/viewmodels/chemistrytablevm.h
 * @brief     View-model for chemistry table sorting commands.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef CHEMISTRYTABLEVM_H
#define CHEMISTRYTABLEVM_H

#include <QObject>
#include <QtQml/qqmlregistration.h>

class RemoteAnalysisManager;

/**
 * @class ChemistryTableVm
 * @brief View-model forwarding chemistry table sort requests to the analysis manager.
 * @details Exposed to QML as @c AppInterface.chemistryTable.
 */
class ChemistryTableVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by AppInterface.chemistryTable")

    Q_PROPERTY(int lastSortedColumn READ lastSortedColumn NOTIFY sortChanged)
    Q_PROPERTY(int currentOrder READ currentOrder NOTIFY sortChanged)

public:
    /**
     * @brief Creates the view-model and forwards the manager's sortChanged() signal.
     * @param analysis Analysis manager that performs the sorting (not owned).
     * @param parent Optional QObject parent.
     */
    explicit ChemistryTableVm(RemoteAnalysisManager *analysis, QObject *parent = nullptr);
    /**
     * @brief Disconnects from the analysis manager.
     */
    ~ChemistryTableVm();
    /**
     * @brief Returns the column (role) used for the last sort.
     * @return Role identifier of the last sorted column.
     */
    int lastSortedColumn() const;
    /**
     * @brief Returns the current sort order.
     * @return Sort order value.
     */
    int currentOrder() const;

    /**
     * @brief Sorts the chemistry tables by the given column.
     * @param role Column role to sort by (see RemoteAnalysisManager::TableSortRole).
     */
    Q_INVOKABLE void sortTable(int role);
    /**
     * @brief Restores the default chemistry table ordering.
     */
    Q_INVOKABLE void resetSorting();

signals:
    /**
     * @brief Emitted when the sort column or order changes.
     */
    void sortChanged();
private:
    RemoteAnalysisManager *m_analysis = nullptr;  ///< Analysis manager (not owned).
};

#endif // CHEMISTRYTABLEVM_H
