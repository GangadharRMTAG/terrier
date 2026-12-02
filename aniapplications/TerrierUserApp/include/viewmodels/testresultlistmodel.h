/**
 * @file      include/viewmodels/testresultlistmodel.h
 * @brief     QAbstractListModel adapter exposing analysis results to QML.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef TESTRESULTLISTMODEL_H
#define TESTRESULTLISTMODEL_H

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>
class RemoteAnalysisManager;

/**
 * @class TestResultListModel
 * @brief List model exposing the analysis results (Model objects) to QML.
 * @details Mirrors the result list held by RemoteAnalysisManager, forwarding its
 * reset/insert/remove notifications. Exposed as @c AppInterface.resultsModel.
 */
class TestResultListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by AppInterface.resultsModel")

public:
    /**
     * @brief Data roles available to QML delegates.
     */
    enum ContactRoles {
        HeaderRole = Qt::UserRole + 1,  ///< Main header text ("header").
        SubHeaderRole,  ///< Sub-header text ("subHeader").
        DateSubHeaderRole,  ///< Date/time text ("dateSubHeader").
        TableRole,  ///< Chemistry table rows ("table").
        ChartData,  ///< Spectrum channel counts ("chartData").
        TestInfoRole,  ///< Test notes ("testInfo").
        GradeMatchRole,  ///< Grade match candidates ("gradeMatch").
        TestErrorInfoRole,  ///< Test error text ("testErrorInfo").
        UserFactorNameRole,  ///< Applied user factor name ("userFactorName").
        GradeMatchMessageRole  ///< Grade match status message ("gradeMatchMessage").

    };

    /**
     * @brief Creates the model and connects it to the manager's change notifications.
     * @param manager Analysis manager owning the results (not owned).
     * @param parent Optional QObject parent.
     */
    explicit TestResultListModel(RemoteAnalysisManager *manager, QObject *parent = nullptr);

    /**
     * @brief Returns the number of loaded results.
     * @param parent Unused (flat list).
     * @return Number of rows.
     */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /**
     * @brief Returns the data of one result for the given role.
     * @param index Row of the result.
     * @param role One of ContactRoles.
     * @return Role value, or an invalid QVariant for an invalid index or role.
     */
    QVariant data(const QModelIndex &index, int role) const override;
    /**
     * @brief Returns the QML role names of ContactRoles.
     * @return Mapping of role ids to role names.
     */
    QHash<int, QByteArray> roleNames() const override;

private:
    RemoteAnalysisManager *m_manager = nullptr;  ///< Analysis manager providing the results (not owned).
};

#endif // TESTRESULTLISTMODEL_H
