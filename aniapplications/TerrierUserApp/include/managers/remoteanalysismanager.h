/**
 * @file      include/managers/remoteanalysismanager.h
 * @brief     Declares client-side state derived from middleware analysis snapshots.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef REMOTEANALYSISMANAGER_H
#define REMOTEANALYSISMANAGER_H

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QHash>
#include <QList>
#include <QSet>
#include <QTimer>
#include <QStringList>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantMap>
#include "include/model.h"

class MiddlewareClient;


/**
 * @class RemoteAnalysisManager
 * @brief Display-side state manager fed by the middleware over WebSocket.
 * @details Converts middleware messages into Model objects and settings signals
 * and forwards UI requests to MiddlewareClient. It never opens a database.
 * Results are fetched one test at a time through a queue; older/newer pages are
 * appended or prepended and the opposite end is trimmed so that at most a page
 * plus the trigger threshold of results is kept. Exposed to QML as
 * @c AppInterface.analysis (type name @c AnalysisManager).
 */
class RemoteAnalysisManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AnalysisManager)
    QML_UNCREATABLE("Provided by AppInterface.analysis")

    Q_PROPERTY(int triggerThreshold READ triggerThreshold NOTIFY snapshotChanged)
    Q_PROPERTY(int lastSortedColumn READ lastSortedColumn NOTIFY sortChanged)
    Q_PROPERTY(int currentOrder READ currentOrder NOTIFY sortChanged)
    Q_PROPERTY(bool middlewareConnected READ middlewareConnected NOTIFY middlewareConnectedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(double batteryPercentage READ batteryPercentage NOTIFY batteryPercentageChanged)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY wifiEnabledChanged)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY bluetoothEnabledChanged)
    Q_PROPERTY(bool muteEnabled READ muteEnabled NOTIFY muteEnabledChanged)

    Q_PROPERTY(QString userType READ userType NOTIFY userTypeChanged)
    Q_PROPERTY(bool isLoggedIn READ isLoggedIn NOTIFY isLoggedInChanged)
    Q_PROPERTY(QVariantMap actionsData READ actionsData NOTIFY actionsDataChanged)

public:
    /**
     * @brief Chemistry table columns that can be sorted.
     */
    enum TableSortRole {
        ElementNameRole = 0,  ///< Sort by element name.
        ConcentrationRole,  ///< Sort by concentration.
        ErrorRole  ///< Sort by measurement error.
    };
    Q_ENUM(TableSortRole)

    /**
     * @brief Creates the manager and subscribes to the transport's messages, state and errors.
     * @details The first page of data is requested automatically after each handshake.
     * @param client WebSocket transport (not owned); may be null in tests.
     * @param parent Optional QObject parent.
     */
    explicit RemoteAnalysisManager(MiddlewareClient *client, QObject *parent = nullptr);

    /**
     * @brief Returns the loaded results, newest first.
     * @return Results owned by the manager.
     */
    const QList<Model *> &results() const { return m_results; }
    /**
     * @brief Returns how many results are fetched/trimmed per paging step.
     * @return Trigger threshold (default 5, may be overridden by the middleware).
     */
    int triggerThreshold() const { return m_triggerThreshold; }
    /**
     * @brief Returns the chemistry column used for the last sort.
     * @return A TableSortRole value, or -1 if unsorted.
     */
    int lastSortedColumn() const { return m_lastSortedColumn; }
    /**
     * @brief Returns the current chemistry sort order.
     * @return Qt::SortOrder value.
     */
    int currentOrder() const { return m_currentOrder; }
    /**
     * @brief Returns the last transport or protocol error.
     * @return Error text, or empty if none.
     */
    QString lastError() const { return m_lastError; }

    /**
     * @brief Resets the fetch state and starts loading data (user list first).
     */
    void loadInitialData();
    /**
     * @brief Queues the next triggerThreshold() older test ids for fetching.
     */
    void addOlderRecords();
    /**
     * @brief Queues up to triggerThreshold() newer test ids, if newer tests exist.
     */
    void addNewerRecords();
    /**
     * @brief Sorts all chemistry tables by @p role, toggling the order on repeated calls.
     * @param role A TableSortRole value.
     */
    void sortTable(int role);
    /**
     * @brief Clears the sort column and restores ascending order.
     */
    void resetSorting();

    /**
     * @brief Sorts the chemistry table of every loaded result.
     * @param role A TableSortRole value.
     * @param order Sort order.
     */
    void sort(int role, Qt::SortOrder order);
    /**
     * @brief Sets the displayed battery level.
     * @param percent Battery level; clamped to 0..100.
     */
    void setDisplayBattery(double percent);
    /**
     * @brief Returns the displayed battery level.
     * @return Battery level in percent.
     */
    double batteryPercentage() const;

    /**
     * @brief Returns whether Wi-Fi is shown as enabled.
     * @return Wi-Fi state.
     */
    bool wifiEnabled() const;
    /**
     * @brief Returns whether Bluetooth is shown as enabled.
     * @return Bluetooth state.
     */
    bool bluetoothEnabled() const;
    /**
     * @brief Returns whether sound is muted.
     * @return Mute state.
     */
    bool muteEnabled() const;

    /**
     * @brief Returns the type (role) of the logged-in user.
     * @return User type, or empty when logged out.
     */
    QString userType() const;
    /**
     * @brief Returns whether a user is logged in.
     * @return Login state.
     */
    bool isLoggedIn() const;
    /**
     * @brief Returns the action permissions of the logged-in user.
     * @return Map containing "mainTrayActions" groups.
     */
    QVariantMap actionsData() const;
    /**
     * @brief Checks whether the logged-in user may see an action.
     * @param actionID Action identifier, e.g. "BEAM".
     * @return @c true if permitted, or if no user/permission data is available.
     */
    Q_INVOKABLE bool hasActionPermission(const QString &actionID) const;
    /**
     * @brief Checks whether an action is listed but disabled for the logged-in user.
     * @param actionID Action identifier.
     * @return @c true if the action's status is false.
     */
    Q_INVOKABLE bool isActionDisabled(const QString &actionID) const;

    /**
     * @brief Sets the displayed Wi-Fi state.
     * @param wifi New Wi-Fi state.
     */
    void setWifiEnabled(bool wifi);
    /**
     * @brief Sets the displayed Bluetooth state.
     * @param bluetooth New Bluetooth state.
     */
    void setBluetoothEnabled(bool bluetooth);
    /**
     * @brief Sets the displayed mute state.
     * @param mute New mute state.
     */
    void setMuteEnabled(bool mute);
    /**
     * @brief Switches the analysis method.
     * @details Emits methodChanging() (method-specific settings are cleared),
     * currentMethodIdChanged() and sends the change to the middleware.
     * @param methodId Middleware method id.
     */
    void setCurrentMethod(const QString &methodId);

    /**
     * @brief Removes @p count results from the front (newest) once more than a page is loaded.
     * @param count Number of results to remove.
     */
    void trimFront(int count);
    /**
     * @brief Removes @p count results from the back (oldest) once more than a page is loaded.
     * @param count Number of results to remove.
     */
    void trimBack(int count);
    /**
     * @brief Ends a paging batch: trims the list back to one page and clears the paging flags.
     */
    void finishPagingBatch();

    /**
     * @brief Sends a beam configuration to the middleware (ignored if empty).
     * @param params Beam configuration object.
     */
    void setBeamConfiguration(const QJsonObject &params);
    /**
     * @brief Sends multiple test settings to the middleware (ignored if empty).
     * @param params Multiple test settings object.
     */
    void setMultipleTestSettings(const QJsonObject &params);
    /**
     * @brief Requests the beam configuration / test times.
     */
    Q_INVOKABLE void refreshBeamConfiguration();
    /**
     * @brief Requests the multiple test settings.
     */
    Q_INVOKABLE void refreshMultipleTestSettings();
    /**
     * @brief Requests the method display settings.
     */
    Q_INVOKABLE void refreshMethodDisplay();
    /**
     * @brief Sends a beam configuration from QML (ignored if empty).
     * @param params Beam configuration map.
     */
    Q_INVOKABLE void setBeamConfiguration(const QVariantMap &params);
    /**
     * @brief Requests the list of notes templates.
     */
    Q_INVOKABLE void refreshNotesList();
    /**
     * @brief Requests the notes field settings.
     */
    Q_INVOKABLE void refreshNotesSettings();
    /**
     * @brief Sends notes settings; a nested "testInfo" object is unwrapped first.
     * @param testInfoData Notes settings map.
     */
    Q_INVOKABLE void setNotesSettings(const QVariantMap &testInfoData);
    /**
     * @brief Saves a notes template and updates the local copy immediately.
     * @param templateData Map with "templateName" and "optionalTemplate".
     */
    Q_INVOKABLE void updateTestInfoTemplate(const QVariantMap &templateData);
    /**
     * @brief Sends method display settings (ignored if empty).
     * @param params Method display map.
     */
    Q_INVOKABLE void setMethodDisplay(const QVariantMap &params);

    /**
     * @brief Returns whether the middleware connection is up.
     * @return Connection state.
     */
    bool middlewareConnected() const;

    /**
     * @brief Sends multiple test settings from QML (ignored if empty).
     * @param params Multiple test settings map.
     */
    Q_INVOKABLE void setMultipleTestSettings(const QVariantMap &params);

    /**
     * @brief Sends the element display order.
     * @param params Element order map.
     */
    Q_INVOKABLE void setElementOrder(const QVariantMap &params);
    /**
     * @brief Requests the export settings.
     */
    Q_INVOKABLE void getExportSettings();
    /**
     * @brief Requests the list of PDF report templates.
     */
    Q_INVOKABLE void getPDFTemplateList();
    /**
     * @brief Requests the list of export templates.
     */
    Q_INVOKABLE void getExportTemplateList();
    /**
     * @brief Sends the export settings.
     * @param params Export settings map.
     */
    Q_INVOKABLE void setExportSettings(const QVariantMap &params);

    /**
     * @brief Requests the batch mode templates.
     */
    Q_INVOKABLE void getBatchModeTemplateList();

    /**
     * @brief Logs a user in; the result arrives as loginSuccessful() or invalidPassword().
     * @param userID User name.
     * @param password PIN / password.
     * @param withSound Currently ignored (the transport default is used).
     * @param fullLogin Currently ignored (the transport default is used).
     */
    Q_INVOKABLE void login(const QString &userID, const QString &password, bool withSound = true, bool fullLogin = true);

    /**
     * @brief Clears the session: results, paging state, sorting, user type and permissions.
     * @details Results that arrive afterwards are ignored until the next successful login.
     */
    Q_INVOKABLE void logout();

    /**
     * @brief Requests the list of user factor templates.
     */
    Q_INVOKABLE void refreshUserFactorsTemplateList();

    /**
     * @brief Requests the active user factor template.
     */
    Q_INVOKABLE void refreshActiveUserFactor();

    /**
     * @brief Requests one user factor template (answered with sampleRegionTableReceived()).
     * @param templateName Template name.
     */
    Q_INVOKABLE void getUserFactorTemplate(const QString &templateName);
    /**
     * @brief Saves the samples of a user factor template.
     * @param templateName Template name.
     * @param sampleArray Sample rows.
     */
    Q_INVOKABLE void updateUserFactorTemplate(const QString &templateName, const QVariantList &sampleArray);
    /**
     * @brief Activates a user factor template.
     * @param templateName Template name.
     */
    Q_INVOKABLE void setActiveUserFactor(const QString &templateName);

    /**
     * @brief Requests the grade match settings.
     */
    Q_INVOKABLE void refreshGradeMatchSettings();
    /**
     * @brief Sends the grade match settings.
     * @param params Grade match settings map.
     */
    Q_INVOKABLE void setGradeMatchSettings(const QVariantMap &params);
    /**
     * @brief Requests the grades grouped by base.
     */
    Q_INVOKABLE void getGradeListByBase();
    /**
     * @brief Requests the list of grade libraries.
     */
    Q_INVOKABLE void getGradeLibrariesList();
    /**
     * @brief Requests the list of tramp libraries.
     */
    Q_INVOKABLE void getTrampLibrariesList();

signals:
    /**
     * @brief Emitted before the whole result list changes (model reset begins).
     */
    void dataAboutToReset();
    /**
     * @brief Emitted after the whole result list changed (model reset ends).
     */
    void dataReset();
    /**
     * @brief Emitted before results are inserted.
     * @param first First new row.
     * @param last Last new row.
     */
    void rowsAboutToBeInserted(int first, int last);
    /**
     * @brief Emitted after results were inserted.
     * @param first First new row.
     * @param last Last new row.
     */
    void rowsInserted(int first, int last);
    /**
     * @brief Emitted before results are removed.
     * @param first First removed row.
     * @param last Last removed row.
     */
    void rowsAboutToBeRemoved(int first, int last);
    /**
     * @brief Emitted after results were removed.
     * @param first First removed row.
     * @param last Last removed row.
     */
    void rowsRemoved(int first, int last);
    /**
     * @brief Emitted when the sort column or order changes.
     */
    void sortChanged();
    /**
     * @brief Emitted when a result was added (also signals a triggerThreshold change).
     */
    void snapshotChanged();
    /**
     * @brief Emitted when the middleware connection state changes.
     */
    void middlewareConnectedChanged();
    /**
     * @brief Emitted when lastError changes.
     */
    void lastErrorChanged();
    /**
     * @brief Emitted once per load when the first result is available.
     * @param count Number of results loaded.
     */
    void initialDataReady(int count);

    /**
     * @brief Emitted when the battery level changes.
     */
    void batteryPercentageChanged();
    /**
     * @brief Emitted when the Wi-Fi state changes.
     */
    void wifiEnabledChanged();
    /**
     * @brief Emitted when the Bluetooth state changes.
     */
    void bluetoothEnabledChanged();
    /**
     * @brief Emitted when the mute state changes.
     */
    void muteEnabledChanged();

    /**
     * @brief Emitted when the method list arrives (command 701).
     * @param methods Array of {id, name} objects.
     */
    void methodListReceived(const QJsonArray &methods);
    /**
     * @brief Emitted when the beam configuration arrives (command 771).
     * @param configuration Beam configuration.
     */
    void beamConfigurationReceived(const QJsonObject &configuration);

    /**
     * @brief Emitted when the element order arrives.
     * @param params Element order.
     */
    void elementOrderReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the export settings arrive.
     * @param configuration Export settings.
     */
    void exportSettingsChanged(const QJsonObject &configuration);
    /**
     * @brief Emitted when the PDF template list changes.
     * @param templates Template names.
     */
    void pdfTemplateListChanged(const QStringList &templates);

    /**
     * @brief Emitted when the multiple test settings arrive (command 747).
     * @param configuration Multiple test settings.
     */
    void multipleTestSettingsReceived(const QJsonObject &configuration);
    /**
     * @brief Emitted when the method display settings arrive.
     * @param params Method display settings.
     */
    void methodDisplayReceived(const QJsonObject &params);
    /**
     * @brief Emitted just before the method changes; method-specific settings must be discarded.
     */
    void methodChanging();
    /**
     * @brief Emitted when the current method changes.
     * @param methodId New method id.
     */
    void currentMethodIdChanged(const QString &methodId);
    /**
     * @brief Emitted when the notes template list arrives.
     * @param list Template names.
     */
    void notesTemplateListReceived(const QStringList &list);
    /**
     * @brief Emitted when a notes template arrives or was saved locally.
     * @param templateName Template name.
     * @param templateData Template content.
     */
    void notesTemplateReceived(const QString &templateName, const QVariant &templateData);

    /**
     * @brief Emitted when the PDF template list arrives.
     * @param list Template names.
     */
    void pdfTemplateListReceived(const QStringList &list);
    /**
     * @brief Emitted when the export template list arrives.
     * @param list Template names.
     */
    void exportTemplateListReceived(const QStringList &list);
    /**
     * @brief Emitted when the notes settings arrive.
     * @param params Notes settings.
     */
    void notesSettingsReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the batch mode templates arrive.
     * @param configuration Object containing the "templates" list.
     */
    void batchModeTemplateListReceived(const QJsonObject &configuration);
    /**
     * @brief Emitted when the user list arrives.
     * @param list User names.
     */
    void userListReceived(const QStringList &list);
    /**
     * @brief Emitted when a login attempt is rejected.
     */
    void invalidPassword();
    /**
     * @brief Emitted when a login attempt succeeds.
     */
    void loginSuccessful();
    /**
     * @brief Emitted when userType changes.
     */
    void userTypeChanged();
    /**
     * @brief Emitted when isLoggedIn changes.
     */
    void isLoggedInChanged();
    /**
     * @brief Emitted when the user's action permissions change.
     */
    void actionsDataChanged();
    /**
     * @brief Emitted when the user factor template list arrives.
     * @param list Template names.
     */
    void userFactorTemplateListReceived(QStringList list);
    /**
     * @brief Emitted when the active user factor template arrives.
     * @param templateName Active template name.
     */
    void activeTemplateReceived(const QString &templateName);
    /**
     * @brief Emitted when a user factor template's sample region table arrives.
     * @param params Sample region table.
     */
    void sampleRegionTableReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the regions of interest arrive.
     * @param params Regions of interest.
     */
    void regionsOfInterestReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the grade match settings arrive.
     * @param params Grade match settings.
     */
    void gradeMatchSettingsReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the grades grouped by base arrive.
     * @param params Grades by base.
     */
    void gradeListByBaseReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the grade library list arrives.
     * @param params Grade libraries.
     */
    void gradeLibrariesReceived(const QJsonObject &params);
    /**
     * @brief Emitted when the tramp library list arrives.
     * @param params Tramp libraries.
     */
    void trampLibrariesReceived(const QJsonObject &params);

private:
    /**
     * @brief Replaces all results with those of a full snapshot.
     * @param snapshot Snapshot containing results and sort metadata.
     */
    void loadInitialSnapshot(const QJsonObject &snapshot);
    /**
     * @brief Appends older results from a delta snapshot and trims the newest end.
     * @param snapshot Delta snapshot.
     */
    void appendOlderSnapshot(const QJsonObject &snapshot);
    /**
     * @brief Prepends newer results from a delta snapshot and trims the oldest end.
     * @param snapshot Delta snapshot.
     */
    void prependNewerSnapshot(const QJsonObject &snapshot);
    /**
     * @brief Reads trigger threshold, sort column and sort order from a snapshot.
     * @param snapshot Snapshot object.
     */
    void applySortMetadata(const QJsonObject &snapshot);
    /**
     * @brief Sets lastError and emits lastErrorChanged() if it changed.
     * @param error Error text (empty clears it).
     */
    void setLastError(const QString &error);
    /**
     * @brief Dispatches one middleware message by command id / content.
     * @details Handles test results (101), test id lists (110), method list (701),
     * login (301) and all settings responses, emitting the matching signals and
     * driving the result fetch queue.
     * @param payload Message received from MiddlewareClient.
     */
    void applyMiddlewarePayload(const QJsonObject &payload);
    /**
     * @brief Handles a test result (command 101), requested or sent by the middleware itself.
     * @param params Message parameters holding "testResult".
     */
    void applyTestResult(const QJsonObject &params);
    /**
     * @brief Inserts a result in descending test-id order, or deletes it if already loaded.
     * @param model Result to take ownership of.
     */
    void keepResultInModel(Model *model);
    /**
     * @brief Checks whether a test is already loaded.
     * @param testId Test id.
     * @return @c true if loaded.
     */
    bool hasTestId(int testId) const;
    /**
     * @brief Adds a test id to the fetch queue unless invalid, loaded or already queued.
     * @param testId Test id as string.
     */
    void enqueueFetch(const QString &testId);
    /**
     * @brief Requests the next queued test if no request is in flight.
     * @details When nothing is queued or in flight, finishes the initial load
     * (see finishInitialLoadIfIdle()).
     */
    void pumpFetchQueue();
    /**
     * @brief Emits initialDataReady() once per load when there is nothing left to fetch.
     * @details Also covers a device without tests and requests that all failed, so the
     * UI never waits forever for a first result.
     */
    void finishInitialLoadIfIdle();
    /**
     * @brief Gives up on a test result request that got no answer and fetches the next one.
     */
    void onFetchTimeout();
    /**
     * @brief Extracts test ids from "tidInfo", "testIds" or "xrfString".
     * @param params Message parameters.
     * @return Positive test ids in message order.
     */
    static QList<int> extractTestIds(const QJsonObject &params);

    /**
     * @brief Creates a Model from a snapshot result object via Model::fromJsonObject().
     * @param source Result object.
     * @return New Model (caller takes ownership).
     */
    Model *createModelFromJson(const QJsonObject &source);
    /**
     * @brief Creates Models for every object in a snapshot results array.
     * @param array Results array.
     * @return New Models (caller takes ownership).
     */
    QList<Model *> createModelsFromJsonArray(const QJsonArray &array);
    /**
     * @brief Sorts one model's chemistry table using the active sort, if any.
     * @param model Result to sort in place.
     */
    void applyCurrentSort(Model *model) const;
    /**
     * @brief Sorts chemistry table rows by role/order.
     */
    static void sortChemistryTable(QList<QVariantMap> &table, int role, Qt::SortOrder order);

    /**
     * @brief Creates a Model from a command 101 test result.
     * @details Builds the header texts, chemistry rows (with grade specification),
     * spectrum data, notes in "notesOrder" order, grade matches and error/user factor info.
     * @param testResult The "testResult" object.
     * @return New Model (caller takes ownership).
     */
    Model *createModelFromTestResult(const QJsonObject &testResult);
    /**
     * @brief Computes the grade specification bar for one element.
     * @details Uses a 3-sigma error band around the min/max limits to place the
     * measured concentration on the bar.
     * @param concentration Measured concentration.
     * @param errorValue One-sigma measurement error.
     * @param minVal Lower grade limit.
     * @param maxVal Upper grade limit.
     * @return Comma-separated grade spec string, or empty if the limits are invalid.
     */
    static QString calculateGradeSpec(double concentration, double errorValue,
                                      double minVal, double maxVal);

    /**
     * @brief Rebuilds the permission lookup tables from m_actionsData.
     * @details Called whenever the permissions change, so hasActionPermission() and
     * isActionDisabled() are simple lookups instead of walking the nested data per call.
     */
    void rebuildActionIndex();

    /**
     * @brief Stores the logged-in user's "actionsData" permissions.
     * @details Called for 403 (CurrentSettingsDataChanged) messages; notifies QML via actionsDataChanged().
     * @param params Message parameters.
     * @param payload Full message (fallback location of "actionsData").
     */
    void handleActionsData(const QJsonObject &params, const QJsonObject &payload);

    MiddlewareClient *m_xrfclient = nullptr;  ///< Transport (not owned).
    QList<Model *> m_results;  ///< Loaded results, newest first (owned).
    int m_triggerThreshold = 5;  ///< Results fetched/trimmed per paging step.
    int m_lastSortedColumn = -1;  ///< Last sorted TableSortRole, -1 = unsorted.
    Qt::SortOrder m_currentOrder = Qt::AscendingOrder;  ///< Current sort order.
    QString m_lastError;  ///< Last error text.
    double m_batteryPercentage = 95;  ///< Displayed battery level.
    bool m_wifiEnabled = false;  ///< Displayed Wi-Fi state.
    bool m_bluetoothEnabled = false;  ///< Displayed Bluetooth state.
    bool m_muteEnabled = false;  ///< Displayed mute state.
    QSet<int> m_loadedTestIds;  ///< Ids of loaded results.
    QStringList m_fetchQueue;  ///< Test ids waiting to be fetched.
    bool m_fetchInFlight = false;  ///< A test result request is outstanding.
    QString m_fetchInFlightId;  ///< Test id of the outstanding request, for logging.
    QTimer m_fetchTimeoutTimer;  ///< Single-shot timer that abandons an unanswered result request.
    bool m_initialReadyEmitted = false;  ///< initialDataReady() already emitted for this load.
    int m_pageSize = 25;  ///< Results kept before trimming.
    bool m_loadingOlder = false;  ///< Current fetch batch pages older results.
    bool m_loadingNewer = false;  ///< Current fetch batch pages newer results.
    int m_newestTrimmedId = 0;  ///< Newest test id dropped while paging to older results.
    bool m_acceptResults = true;  ///< Cleared by logout() until the next successful login.
    int m_largestTestId = 0;  ///< Newest test id reported by the middleware.
    bool m_middlewareConnected = false;  ///< Middleware connection state.
    QString m_userType;  ///< Logged-in user type.
    bool m_isLoggedIn = false;  ///< Login state.
    QVariantMap m_actionsData;  ///< Logged-in user's action permissions.
    QSet<QString> m_permittedActions;  ///< Action ids (and legacy keys) listed in m_actionsData.
    QHash<QString, bool> m_actionDisabled;  ///< Action id -> listed with status false (first entry wins).
};

#endif // REMOTEANALYSISMANAGER_H
