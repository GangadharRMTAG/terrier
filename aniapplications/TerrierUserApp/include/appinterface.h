/**
 * @file      include/appinterface.h
 * @brief     Facade bridging the MVVM backend and the QML UI layer (AppInterface QML singleton).
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef APPINTERFACE_H
#define APPINTERFACE_H

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include "managers/remoteanalysismanager.h"
#include "include/transport/middlewareclient.h"
#include "viewmodels/testresultlistmodel.h"
#include "viewmodels/chemistrytablevm.h"
#include "include/viewmodels/methodlistvm.h"
#include "include/viewmodels/settingsmanager.h"

/**
 * @class AppInterface
 * @brief Composition root that owns the backend objects and exposes them to QML.
 * @details Registered as the @c AppInterface QML singleton of the @c Terrier module.
 * The QML engine creates the single instance on first use. AppInterface creates
 * the WebSocket transport, the RemoteAnalysisManager and all view-models, forwards
 * middleware settings into SettingsManager and re-emits selected manager signals
 * for QML.
 */
class AppInterface : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isIMXBuild READ isIMXBuild CONSTANT)
    Q_PROPERTY(TestResultListModel *resultsModel READ resultsModel CONSTANT)
    Q_PROPERTY(RemoteAnalysisManager *analysis READ analysis CONSTANT)
    Q_PROPERTY(ChemistryTableVm *chemistryTable READ chemistryTable CONSTANT)
    Q_PROPERTY(MethodListVm *methodListVm READ methodListVm CONSTANT)
    Q_PROPERTY(SettingsManager *settings READ settings CONSTANT)

    Q_PROPERTY(int triggerThreshold READ triggerThreshold NOTIFY triggerThresholdChanged)
    Q_PROPERTY(int lastSortedColumn READ lastSortedColumn NOTIFY sortChanged)
    Q_PROPERTY(int currentOrder READ currentOrder NOTIFY sortChanged)

public:
    /**
     * @brief Creates the transport, analysis manager and view-models and wires their signals.
     * @param parent Optional QObject parent (normally none; the QML engine owns the singleton).
     */
    explicit AppInterface(QObject *parent = nullptr);

    /**
     * @brief Disconnects from the middleware and releases all owned backend objects.
     */
    ~AppInterface();

    /**
     * @brief Reports whether the application was built for the i.MX6 embedded target.
     * @return @c true when compiled with @c PLAT_LINUX_IMX6, otherwise @c false.
     */
    static constexpr bool isIMXBuild()
    {
#ifdef PLAT_LINUX_IMX6
        return true;
#else
        return false;
#endif
    }
    /**
     * @brief Returns the list model of analysis results shown on the Results page.
     * @return Non-owning pointer to the results model.
     */
    TestResultListModel *resultsModel() const { return m_resultsModel; }
    /**
     * @brief Returns the middleware-backed analysis manager.
     * @return Non-owning pointer to the analysis manager.
     */
    RemoteAnalysisManager *analysis() const { return m_analysis; }
    /**
     * @brief Returns the view-model that drives chemistry table sorting.
     * @return Non-owning pointer to the chemistry table view-model.
     */
    ChemistryTableVm *chemistryTable() const { return m_chemistryTable; }
    /**
     * @brief Returns the view-model listing the available analysis methods.
     * @return Non-owning pointer to the method list view-model.
     */
    MethodListVm *methodListVm() const { return m_methodListVm; }
    /**
     * @brief Returns the settings manager holding all middleware-provided settings.
     * @return Non-owning pointer to the settings manager.
     */
    SettingsManager *settings() const { return m_settings; }

    /**
     * @brief Returns the number of remaining rows that triggers loading more results.
     * @return Trigger threshold reported by the analysis manager.
     */
    int triggerThreshold() const;
    /**
     * @brief Returns the chemistry table column (role) used for the last sort.
     * @return Role identifier of the last sorted column.
     */
    int lastSortedColumn() const;
    /**
     * @brief Returns the current chemistry table sort order.
     * @return Sort order value reported by the analysis manager.
     */
    int currentOrder() const;

    /**
     * @brief Sorts the chemistry table of the loaded results by the given column.
     * @param role Column role to sort by (see RemoteAnalysisManager::TableSortRole).
     */
    Q_INVOKABLE void sortTable(int role);
    /**
     * @brief Requests the next page of older results from the middleware.
     */
    Q_INVOKABLE void addRecordto();
    /**
     * @brief Requests the next page of newer results from the middleware.
     */
    Q_INVOKABLE void removeRecord();
    /**
     * @brief Restores the default chemistry table ordering.
     */
    Q_INVOKABLE void resetSorting();
    /**
     * @brief Connects (or reconnects) the WebSocket transport to the middleware.
     * @details Accepts a bare IP address, @c host:port or a full @c ws:// or @c wss:// URL;
     * a missing scheme (ws) and the default port are added automatically. Plain @c ws:// to a
     * remote host logs a warning, or is refused when built with TERRIER_REQUIRE_TLS_FOR_REMOTE.
     * Emits connectionErrorOccurred() if @p serverUrl is empty or invalid.
     * @param serverUrl Device IP address, host:port or WebSocket URL.
     */
    Q_INVOKABLE void connectToMiddleware(const QString &serverUrl);
    /**
     * @brief Replaces all points of a chart series with a spectrum in a single update.
     * @details Much faster than calling LineSeries.append() once per channel from QML,
     * which redraws for every point. Point @c i is <tt>(i, counts[i])</tt>.
     * @param series Target series, e.g. a QML LineSeries; anything that is not an XY series is ignored.
     * @param counts Channel counts (a list of numbers); empty clears the series.
     * @return The largest count, or 0 if there are no points.
     */
    Q_INVOKABLE double setSpectrumPoints(QObject *series, const QVariant &counts) const;

signals:
    /**
     * @brief Emitted when the trigger threshold changes after a new snapshot.
     */
    void triggerThresholdChanged();
    /**
     * @brief Emitted when the chemistry table sort column or order changes.
     */
    void sortChanged();
    /**
     * @brief Emitted when the first page of results has been loaded.
     * @param count Number of results available.
     */
    void initialDataReady(int count);

    /**
     * @brief Emitted when the WebSocket handshake with the middleware has completed.
     */
    void middlewareConnected();
    /**
     * @brief Emitted when connecting to the middleware fails.
     * @param error Human-readable error description.
     */
    void connectionErrorOccurred(const QString &error);

private:
    /**
     * @brief Connects analysis manager signals to AppInterface signals and SettingsManager setters.
     */
    void wireLegacySignals();

    MiddlewareClient *m_webSocketClient = nullptr;  ///< WebSocket transport to the middleware (owned).
    RemoteAnalysisManager *m_analysis = nullptr;  ///< Middleware-backed analysis state (owned).
    TestResultListModel *m_resultsModel = nullptr;  ///< Results list model exposed to QML (owned).
    ChemistryTableVm *m_chemistryTable = nullptr;  ///< Chemistry table sorting view-model (owned).
    MethodListVm *m_methodListVm = nullptr;  ///< Method list view-model (owned).
    SettingsManager *m_settings = nullptr;  ///< Settings received from the middleware (owned).
};

#endif // APPINTERFACE_H
