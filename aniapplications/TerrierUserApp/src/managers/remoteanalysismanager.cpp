/**
 * @file      src/managers/remoteanalysismanager.cpp
 * @brief     Implements client-side analysis state synchronisation from IPC snapshots.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/managers/remoteanalysismanager.h"
#include "include/transport/middlewareclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLoggingCategory>

namespace {
Q_LOGGING_CATEGORY(lcAnalysis, "terrier.analysis", QtInfoMsg)

/**
 * @brief How long to wait for a test result before moving on, in milliseconds.
 */
constexpr int FetchTimeoutMs = 5000;
} // namespace

/**
 * @brief Creates the manager and subscribes to the transport's messages, state and errors.
 */
RemoteAnalysisManager::RemoteAnalysisManager(MiddlewareClient *xrfclient, QObject *parent)
    : QObject(parent)
    , m_xrfclient(xrfclient)
{
    m_fetchTimeoutTimer.setSingleShot(true);
    m_fetchTimeoutTimer.setInterval(FetchTimeoutMs);
    connect(&m_fetchTimeoutTimer, &QTimer::timeout, this, &RemoteAnalysisManager::onFetchTimeout);

    if (!m_xrfclient)
        return;

    connect(m_xrfclient, &MiddlewareClient::jsonReceived,
            this, &RemoteAnalysisManager::applyMiddlewarePayload);
    connect(m_xrfclient, &MiddlewareClient::connectedChanged,
            this, &RemoteAnalysisManager::middlewareConnectedChanged);
    connect(m_xrfclient, &MiddlewareClient::handshakeReady, this, [this]() {
        loadInitialData();
    });
    connect(m_xrfclient, &MiddlewareClient::errorOccurred,
            this, &RemoteAnalysisManager::setLastError);
}

/**
 * @brief Resets the fetch state and starts loading data (user list first).
 */
void RemoteAnalysisManager::loadInitialData()
{
    if (!m_xrfclient) {
        setLastError(QStringLiteral("No WebSocket client"));
        return;
    }
    m_initialReadyEmitted = false;
    m_fetchQueue.clear();
    m_fetchInFlight = false;
    m_fetchTimeoutTimer.stop();
    m_xrfclient->getUserList();
}

/**
 * @brief Queues the next triggerThreshold() older test ids for fetching.
 */
void RemoteAnalysisManager::addOlderRecords()
{

    if (!m_xrfclient || m_loadedTestIds.isEmpty())
        return;

    const int oldest = *std::min_element(m_loadedTestIds.constBegin(), m_loadedTestIds.constEnd());
    if (oldest <= 1)
        return;

    m_loadingOlder = true;
    m_loadingNewer = false;

    for (int id = oldest - 1; id >= qMax(1, oldest - m_triggerThreshold); --id)
        enqueueFetch(QString::number(id));
    pumpFetchQueue();
}

/**
 * @brief Queues up to triggerThreshold() newer test ids, if newer tests exist.
 */
void RemoteAnalysisManager::addNewerRecords()
{
    if (!m_xrfclient || m_loadedTestIds.isEmpty())
        return;

    const int newest = *std::max_element(m_loadedTestIds.constBegin(),m_loadedTestIds.constEnd());

    if (newest >= m_largestTestId)
        return;

    m_loadingOlder = false;
    m_loadingNewer = true;

    const int lastId = qMin(newest + m_triggerThreshold, m_largestTestId);

    for (int id = newest + 1; id <= lastId; ++id)
        enqueueFetch(QString::number(id));

    pumpFetchQueue();
}

void RemoteAnalysisManager::sortChemistryTable(QList<QVariantMap> &table, int role, Qt::SortOrder order)
{
    std::sort(table.begin(), table.end(), [role, order](const QVariantMap &a, const QVariantMap &b) {
        const auto cmp = [order](const auto &l, const auto &r) { return order == Qt::AscendingOrder ? l < r : l > r; };
        switch (role) {
        case ElementNameRole:   return cmp(a.value(QStringLiteral("elementName")).toString(), b.value(QStringLiteral("elementName")).toString());
        case ConcentrationRole: return cmp(a.value(QStringLiteral("concentration")).toDouble(), b.value(QStringLiteral("concentration")).toDouble());
        case ErrorRole:         return cmp(a.value(QStringLiteral("error")).toDouble(), b.value(QStringLiteral("error")).toDouble());
        }
        return false;
    });
}

void RemoteAnalysisManager::applyCurrentSort(Model *model) const
{
    if (!model || m_lastSortedColumn < 0)
        return;
    auto table = model->table();
    sortChemistryTable(table, m_lastSortedColumn, m_currentOrder);
    model->setTable(table);
}

/**
 * @brief Sorts the chemistry table of every loaded result.
 */
void RemoteAnalysisManager::sort(int role, Qt::SortOrder order)
{
    if (m_results.isEmpty())
        return;

    emit dataAboutToReset();
    for (Model *item : m_results) {
        auto table = item->table();
        sortChemistryTable(table, role, order);
        item->setTable(table);
    }
    emit dataReset();
}

/**
 * @brief Sorts all chemistry tables by @p role, toggling the order when the same column is sorted again.
 */
void RemoteAnalysisManager::sortTable(int role)
{
    if (m_lastSortedColumn == role) {
        m_currentOrder = (m_currentOrder == Qt::AscendingOrder)
        ? Qt::DescendingOrder
        : Qt::AscendingOrder;
    } else {
        m_currentOrder = Qt::AscendingOrder;
    }

    m_lastSortedColumn = role;

    sort(role, m_currentOrder);

    emit sortChanged();
}

/**
 * @brief Clears the sort column and restores ascending order.
 */
void RemoteAnalysisManager::resetSorting()
{
    if (m_lastSortedColumn != -1 || m_currentOrder != Qt::AscendingOrder) {
        m_lastSortedColumn = -1;
        m_currentOrder = Qt::AscendingOrder;
        emit sortChanged();
    }
}

/**
 * @brief Sets the displayed battery level.
 */
void RemoteAnalysisManager::setDisplayBattery(double percent)
{
    const double clamped = qBound(0.0, percent, 100.0);
    if (qFuzzyCompare(m_batteryPercentage + 1.0, clamped + 1.0))
        return;

    m_batteryPercentage = clamped;
    emit batteryPercentageChanged();
}

/**
 * @brief Sets the displayed Wi-Fi state.
 */
void RemoteAnalysisManager::setWifiEnabled(bool wifi){
    m_wifiEnabled = wifi;
    emit wifiEnabledChanged();
}

/**
 * @brief Sets the displayed Bluetooth state.
 */
void RemoteAnalysisManager::setBluetoothEnabled(bool bluetooth){
    m_bluetoothEnabled = bluetooth;
    emit bluetoothEnabledChanged();
}

/**
 * @brief Sets the displayed mute state.
 */
void RemoteAnalysisManager::setMuteEnabled(bool mute){
    m_muteEnabled = mute;
    emit muteEnabledChanged();
}

/**
 * @brief Sets lastError and emits lastErrorChanged() if it changed.
 */
void RemoteAnalysisManager::setLastError(const QString &error)
{
    if (m_lastError == error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

/**
 * @brief Reads trigger threshold, sort column and sort order from a snapshot.
 */
void RemoteAnalysisManager::applySortMetadata(const QJsonObject &snapshot)
{
    const QJsonObject config = snapshot.value(QStringLiteral("config")).toObject();
    if (!config.isEmpty()) {
        m_triggerThreshold = config.value(QStringLiteral("triggerThreshold"))
        .toInt(m_triggerThreshold);
    }

    m_lastSortedColumn = snapshot.value(QStringLiteral("lastSortedColumn")).toInt(-1);
    m_currentOrder = static_cast<Qt::SortOrder>(
        snapshot.value(QStringLiteral("currentOrder"))
            .toInt(static_cast<int>(Qt::AscendingOrder)));
}

/**
 * @brief Creates a Model from a snapshot result object.
 * @details Uses Model::fromJsonObject(). An object with wrongly typed keys still
 * yields an (empty) Model so the result list stays aligned with the snapshot.
 */
Model *RemoteAnalysisManager::createModelFromJson(const QJsonObject &source)
{
    auto *result = new Model(this);
    if (!result->fromJsonObject(source))
        qCWarning(lcAnalysis).noquote() << "Test result has fields of the wrong type; showing it with defaults:"
                                        << QJsonDocument(source).toJson(QJsonDocument::Compact);
    applyCurrentSort(result);
    return result;
}

/**
 * @brief Creates Models for every object in a snapshot results array.
 */
QList<Model *> RemoteAnalysisManager::createModelsFromJsonArray(const QJsonArray &array)
{
    QList<Model *> models;
    models.reserve(array.size());
    for (const QJsonValue &value : array)
        models.append(createModelFromJson(value.toObject()));
    return models;
}

/**
 * @brief Replaces all results with those of a full snapshot.
 */
void RemoteAnalysisManager::loadInitialSnapshot(const QJsonObject &snapshot)
{
    emit dataAboutToReset();
    qDeleteAll(m_results);
    m_results.clear();

    qCDebug(lcAnalysis) << "Full snapshot received";

    const QJsonArray results = snapshot.value(QStringLiteral("results")).toArray();

    applySortMetadata(snapshot);
    m_results = createModelsFromJsonArray(results);

    setLastError(QString());
    emit dataReset();
    emit snapshotChanged();
    emit sortChanged();
    emit initialDataReady(m_results.size());
}

/**
 * @brief Appends older results from a delta snapshot and trims the newest end.
 */
void RemoteAnalysisManager::appendOlderSnapshot(const QJsonObject &snapshot)
{
    applySortMetadata(snapshot);
    const QList<Model *> newModels =
        createModelsFromJsonArray(snapshot.value(QStringLiteral("results")).toArray());
    const int deleteCount = snapshot.value(QStringLiteral("deleteCount")).toInt(0);

    qCDebug(lcAnalysis) << "appendOlderSnapshot: insert =" << newModels.size()
             << "deleteCount =" << deleteCount;

    if (!newModels.isEmpty()) {
        const int first = m_results.size();
        const int last = first + newModels.size() - 1;
        emit rowsAboutToBeInserted(first, last);
        m_results.append(newModels);
        emit rowsInserted(first, last);
    }

    if (deleteCount > 0 && !m_results.isEmpty()) {
        const int removeCount = qMin(deleteCount, m_results.size());
        const int last = removeCount - 1;
        emit rowsAboutToBeRemoved(0, last);
        for (int i = 0; i < removeCount; ++i)
            delete m_results.takeFirst();
        emit rowsRemoved(0, last);
    }

    setLastError(QString());
    emit snapshotChanged();
    emit sortChanged();
}

/**
 * @brief Prepends newer results from a delta snapshot and trims the oldest end.
 */
void RemoteAnalysisManager::prependNewerSnapshot(const QJsonObject &snapshot)
{
    applySortMetadata(snapshot);
    const QList<Model *> newModels = createModelsFromJsonArray(snapshot.value(QStringLiteral("results")).toArray());
    const int deleteCount = snapshot.value(QStringLiteral("deleteCount")).toInt(0);

    qCDebug(lcAnalysis) << "prependNewerSnapshot: insert =" << newModels.size()
             << "deleteCount =" << deleteCount;

    if (!newModels.isEmpty()) {
        const int last = newModels.size() - 1;
        emit rowsAboutToBeInserted(0, last);
        for (int i = 0; i < newModels.size(); ++i)
            m_results.insert(i, newModels.at(i));
        emit rowsInserted(0, last);
    }

    if (deleteCount > 0 && !m_results.isEmpty()) {
        const int removeCount = qMin(deleteCount, m_results.size());
        const int first = m_results.size() - removeCount;
        const int last = m_results.size() - 1;
        emit rowsAboutToBeRemoved(first, last);
        for (int i = 0; i < removeCount; ++i)
            delete m_results.takeLast();
        emit rowsRemoved(first, last);
    }

    setLastError(QString());
    emit snapshotChanged();
    emit sortChanged();
}

/**
 * @brief Returns the displayed battery level.
 */
double RemoteAnalysisManager::batteryPercentage() const
{
    return m_batteryPercentage;
}

/**
 * @brief Returns whether Wi-Fi is shown as enabled.
 */
bool RemoteAnalysisManager::wifiEnabled() const
{
    return m_wifiEnabled;
}

/**
 * @brief Returns whether Bluetooth is shown as enabled.
 */
bool RemoteAnalysisManager::bluetoothEnabled() const
{
    return m_bluetoothEnabled;
}

/**
 * @brief Returns whether sound is muted.
 */
bool RemoteAnalysisManager::muteEnabled() const
{
    return m_muteEnabled;
}

/**
 * @brief Returns the type (role) of the logged-in user.
 */
QString RemoteAnalysisManager::userType() const
{
    return m_userType;
}

/**
 * @brief Returns whether a user is logged in.
 */
bool RemoteAnalysisManager::isLoggedIn() const
{
    return m_isLoggedIn;
}

/**
 * @brief Returns the action permissions of the logged-in user.
 */
QVariantMap RemoteAnalysisManager::actionsData() const
{
    return m_actionsData;
}

/**
 * @brief Checks whether the logged-in user may see an action.
 */
bool RemoteAnalysisManager::hasActionPermission(const QString &actionID) const
{
    if (actionID.isEmpty())
        return true;
    if (!m_isLoggedIn || m_actionsData.isEmpty())
        return true;

    return m_permittedActions.contains(actionID);
}

/**
 * @brief Checks whether an action is listed but disabled for the logged-in user.
 */
bool RemoteAnalysisManager::isActionDisabled(const QString &actionID) const
{
    if (actionID.isEmpty() || !m_isLoggedIn || m_actionsData.isEmpty())
        return false;

    return m_actionDisabled.value(actionID, false);
}

/**
 * @brief Rebuilds the permission lookup tables from m_actionsData.
 * @details mainTrayActions is a list of groups; a group's actions are in its
 * "subGroups"[].actions, or in its own "actions" when it has no subgroups. Each
 * action has an "actionID" and a "status" (false = shown but disabled).
 */
void RemoteAnalysisManager::rebuildActionIndex()
{
    m_permittedActions.clear();
    m_actionDisabled.clear();

    const QVariantList tray = m_actionsData.value(QStringLiteral("mainTrayActions")).toList();
    for (const QVariant &groupV : tray) {
        const QVariantMap group = groupV.toMap();
        const QVariantList subGroups = group.value(QStringLiteral("subGroups")).toList();

        QVariantList actions;
        if (subGroups.isEmpty())
            actions = group.value(QStringLiteral("actions")).toList();
        else
            for (const QVariant &sgV : subGroups)
                actions << sgV.toMap().value(QStringLiteral("actions")).toList();

        for (const QVariant &aV : actions) {
            const QVariantMap action = aV.toMap();
            const QString id = action.value(QStringLiteral("actionID")).toString();
            if (id.isEmpty())
                continue;

            m_permittedActions.insert(id);
            // Non-standard payloads may also carry the action id as a plain key.
            for (auto it = action.constKeyValueBegin(); it != action.constKeyValueEnd(); ++it)
                m_permittedActions.insert(it->first);

            if (!m_actionDisabled.contains(id))
                m_actionDisabled.insert(id, !action.value(QStringLiteral("status")).toBool());
        }
    }
}




/**
 * @brief Removes up to @p count results from the front (newest end) once more than a page is loaded.
 */
void RemoteAnalysisManager::trimFront(int count)
{
    if (m_results.size() <= m_pageSize)
        return;

    m_newestTrimmedId = qMax(m_newestTrimmedId, m_results.constFirst()->testId());
    emit rowsAboutToBeRemoved(0, count - 1);

    for (int i = 0; i < count && !m_results.isEmpty(); ++i) {
        Model *model = m_results.takeFirst();
        m_loadedTestIds.remove(model->testId());
        delete model;
    }

    emit rowsRemoved(0, count - 1);
}

/**
 * @brief Removes up to @p count results from the back (oldest end) once more than a page is loaded.
 */
void RemoteAnalysisManager::trimBack(int count)
{
    if (m_results.size() <= m_pageSize)
        return;

    const int first = m_results.size() - count;
    const int last  = m_results.size() - 1;

    emit rowsAboutToBeRemoved(first, last);

    for (int i = 0; i < count && !m_results.isEmpty(); ++i) {
        Model *model = m_results.takeLast();
        m_loadedTestIds.remove(model->testId());
        delete model;
    }

    emit rowsRemoved(first, last);
}

/**
 * @brief Ends a paging batch: trims the list back to one page and clears the paging flags.
 * @details Paging to older results drops the newest ones. Otherwise the oldest are
 * dropped, which also keeps the list bounded when the middleware sends results itself.
 */
void RemoteAnalysisManager::finishPagingBatch()
{
    const int excess = m_results.size() - m_pageSize;
    if (excess > 0) {
        if (m_loadingOlder)
            trimFront(excess);
        else
            trimBack(excess);
    }
    m_loadingOlder = false;
    m_loadingNewer = false;
}

/**
 * @brief Handles a test result (command 101), requested or sent by the middleware itself.
 */
void RemoteAnalysisManager::applyTestResult(const QJsonObject &params)
{
    if (!m_acceptResults) {
        qCInfo(lcAnalysis) << "Ignoring a test result that arrived after logout";
        return;
    }

    const QJsonObject testResult = params.value(QStringLiteral("testResult")).toObject();
    if (testResult.isEmpty()) {
        m_fetchInFlight = false;
        m_fetchTimeoutTimer.stop();
        qCWarning(lcAnalysis).noquote() << "Response for test" << m_fetchInFlightId << "has no testResult; skipping it";
        if (m_results.isEmpty())
            setLastError(QStringLiteral("Test result message is missing params.testResult"));
        pumpFetchQueue();
        return;
    }

    Model *model = createModelFromTestResult(testResult);
    const int testId = model->testId();

    // A result sent by the middleware itself must not end the wait for a requested one.
    if (testId <= 0 || QString::number(testId) == m_fetchInFlightId) {
        m_fetchInFlight = false;
        m_fetchTimeoutTimer.stop();
    }

    const bool isNewTest = testId > m_largestTestId;
    if (isNewTest)
        m_largestTestId = testId;

    // While the user has paged away from the newest results, adding a new one would leave a
    // gap that is never filled; addNewerRecords() loads it when the user pages back.
    if (isNewTest && !m_results.isEmpty() && m_results.constFirst()->testId() < m_newestTrimmedId)
        delete model;
    else
        keepResultInModel(model);

    setLastError(QString());
    pumpFetchQueue();
}


/**
 * @brief Dispatches one middleware message by command id / content.
 */
void RemoteAnalysisManager::applyMiddlewarePayload(const QJsonObject &payload)
{

    const auto commandId = static_cast<MiddlewareCommand>(
        payload.value(QStringLiteral("commandId")).toInt(static_cast<int>(MiddlewareCommand::Invalid)));
    QJsonObject params = payload.value(QStringLiteral("params")).toObject();
    if (params.isEmpty())
        params = payload;

    if (commandId == MiddlewareCommand::GetTestResult || params.contains(QStringLiteral("testResult"))) {
        applyTestResult(params);
        return;
    }

    if (commandId == MiddlewareCommand::GetLatestTestIds || params.contains(QStringLiteral("tidInfo")) || params.contains(QStringLiteral("testIds"))) {
        if (!m_acceptResults) {
            qCInfo(lcAnalysis) << "Ignoring a test list that arrived after logout";
            return;
        }

        const QList<int> ids = extractTestIds(params);
        if (ids.isEmpty())
            qCInfo(lcAnalysis) << "Middleware reported no tests";
        else
            qCInfo(lcAnalysis).nospace() << "Middleware reported " << ids.size() << " test(s), newest " << ids.first();

        if (!ids.isEmpty()) {
            m_largestTestId = ids.first();
        }

        for (int id : ids) {
            enqueueFetch(QString::number(id));
        }

        pumpFetchQueue();
        return;
    }
    if (commandId == MiddlewareCommand::GetMethodList)
    {
        QJsonArray methodList = params.value("methodList").toArray();

        emit methodListReceived(methodList);

        if (!methodList.isEmpty())
        {
            QJsonObject firstMethod = methodList.first().toObject();
            QString methodId = firstMethod.value("id").toString();
            setCurrentMethod(methodId);
        }

        return;
    }

    if (commandId == MiddlewareCommand::GetTestTime) {
        emit beamConfigurationReceived(params);
        return;
    }

    if (commandId == MiddlewareCommand::GetMultipleTestSettings) {
        emit multipleTestSettingsReceived(params);
        return;
    }

    if (commandId == MiddlewareCommand::Login) {
        const int errorCode =payload.value(QStringLiteral("error")).toObject().value(QStringLiteral("errorCode")).toInt();

        if (errorCode != 0) {
            qCInfo(lcAnalysis).nospace() << "Login rejected by middleware (error code " << errorCode << ")";
            emit invalidPassword();
            return;
        }

        qCInfo(lcAnalysis).noquote() << "Login successful; user type" << params.value(QStringLiteral("userType")).toString();
        m_acceptResults = true;
        emit loginSuccessful();

        // The 301 login response carries the authenticated user type in "params".
        const QString userType = params.value(QStringLiteral("userType")).toString();
        if (userType != m_userType) {
            m_userType = userType;
            emit userTypeChanged();
        }
        if (!m_isLoggedIn) {
            m_isLoggedIn = true;
            emit isLoggedInChanged();
        }

        // Selects the first method once the list arrives, so only ask after the PIN was accepted.
        m_xrfclient->getMethodList();
        m_xrfclient->getLatestTestIds(m_pageSize);
    }

    if (commandId == MiddlewareCommand::GetMethodDisplay){
        emit methodDisplayReceived(params);
    }

    if (commandId == MiddlewareCommand::GetExportSettings){
        emit exportSettingsChanged(params);
    }
    if (commandId == MiddlewareCommand::GetNotesTemplateList){
        const QJsonArray array = params.value(QStringLiteral("tifTemplateList")).toArray();
        QStringList list;
        for (const QJsonValue &value : array)
            list.append(value.toString());

        if (list.contains(QStringLiteral("None")))
            list.removeAll(QStringLiteral("None"));

        list.sort();
        emit notesTemplateListReceived(list);

        for (const QString &templateName : list)
            m_xrfclient->getNotesSettings(templateName);

        return;
    }

    if (commandId == MiddlewareCommand::GetNotesTemplate){
        QString templateName = params.value(QStringLiteral("templateName")).toString();
        if (templateName.isEmpty())
            return;

        QJsonValue dataValue = params.value(templateName);
        emit notesTemplateReceived(templateName, dataValue.toVariant());
        return;
    }

    if (commandId == MiddlewareCommand::GetPdfTemplateList) {
        const QJsonArray templateArray = params.value(QStringLiteral("templateList")).toArray();
        QStringList templates;
        for (const QJsonValue &value : templateArray) {
            if (value.isString())
                templates.append(value.toString());
        }
        qCDebug(lcAnalysis) << "PDF template list:" << templates;
        emit pdfTemplateListReceived(templates);
        return;
    }
    if (commandId == MiddlewareCommand::GetExportTemplateList){
        QJsonArray array =params.value("exportTemplates").toArray();
        QStringList templates;
        for(const QJsonValue &value : array){
            if(value.isString())
                templates.append(value.toString());
        }
        qCDebug(lcAnalysis) << "Export template list:" << templates;
        emit exportTemplateListReceived(templates);
        return;
    }

    if (commandId == MiddlewareCommand::GetNotesFieldSettings){
        emit notesSettingsReceived(params);
    }

    if (commandId == MiddlewareCommand::GetBatchModeTemplateList){
        emit batchModeTemplateListReceived(params);
    }

    if (commandId == MiddlewareCommand::GetUserList){
        QStringList userIdList =params.value(QStringLiteral("userIdList")).toString().split(',', Qt::SkipEmptyParts);
        emit userListReceived(userIdList);
    }

    if (commandId == MiddlewareCommand::CurrentSettingsDataChanged){

        handleActionsData(params, payload);

        QJsonValue elementValue = params.value(QStringLiteral("elementOrder"));

        if (!elementValue.isObject())
        {
            elementValue = payload.value(QStringLiteral("elementOrder"));
        }

        if (elementValue.isObject())
        {
            QJsonObject elementOrder = elementValue.toObject();

            emit elementOrderReceived(elementOrder);


        }
        QJsonValue roiValue =
            params.value(QStringLiteral("regionsOfInterest"));

        if (!roiValue.isObject()) {
            roiValue =
                payload.value(QStringLiteral("regionsOfInterest"));
        }

        if (roiValue.isObject()) {
            emit regionsOfInterestReceived(roiValue.toObject());
        }
    }

    if (commandId == MiddlewareCommand::GetUserFactorTemplateList){
        QStringList userFactorTemplateList = params.value(QStringLiteral("userFactorTemplateList")).toString().split(',', Qt::SkipEmptyParts);
        emit userFactorTemplateListReceived(userFactorTemplateList);
    }

    if (commandId == MiddlewareCommand::GetActiveUserFactor){
        QString activeTemplate = params.value(QStringLiteral("name")).toString();
        emit activeTemplateReceived(activeTemplate);
    }

    if (commandId == MiddlewareCommand::GetUserFactorTemplate){
        emit sampleRegionTableReceived(params);
    }

    if (commandId == MiddlewareCommand::GetGradeMatchSettings) {
        qCDebug(lcAnalysis).noquote() << "Grade match settings received:" << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeMatchSettingsReceived(params);
    }

    if (commandId == MiddlewareCommand::GetGradeListByBase) {

        qCDebug(lcAnalysis).noquote() << "Grade list received:" << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeListByBaseReceived(params);

        return;
    }

    if (commandId == MiddlewareCommand::GetGradeLibrariesList) {

        qCDebug(lcAnalysis).noquote() << "Grade libraries received:" << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeLibrariesReceived(params);

        return;
    }

    if (commandId == MiddlewareCommand::GetTrampLibrariesList) {

        qCDebug(lcAnalysis).noquote() << "Tramp libraries received:" << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit trampLibrariesReceived(params);

        return;
    }

    qCDebug(lcAnalysis) << "No handler for middleware command" << static_cast<int>(commandId) << "; ignored";
}

/**
 * @brief Stores the logged-in user's "actionsData" permissions.
 * @details Called from the 403 (CurrentSettingsDataChanged) handler. Reads the map,
 * stores it and notifies QML so menu rows can be enabled or disabled.
 */
void RemoteAnalysisManager::handleActionsData(const QJsonObject &params,
                                              const QJsonObject &payload)
{
    QJsonValue actionsValue = params.value(QStringLiteral("actionsData"));
    if (actionsValue.isNull() || !actionsValue.isObject())
        actionsValue = payload.value(QStringLiteral("actionsData"));
    if (!actionsValue.isObject())
        return;

    const QVariantMap map = actionsValue.toObject().toVariantMap();
    if (map != m_actionsData) {
        m_actionsData = map;
        rebuildActionIndex();
        emit actionsDataChanged();
    }
}

/**
 * @brief Inserts a result in descending test-id order, or deletes it if already loaded.
 */
void RemoteAnalysisManager::keepResultInModel(Model *model)
{
    if (!model)
        return;

    const int testId = model->testId();
    if (testId > 0 && m_loadedTestIds.contains(testId)) {
        delete model;
        return;
    }

    // Newest testId at index 0 so scroll UI matches kept list order.
    int insertAt = m_results.size();
    for (int i = 0; i < m_results.size(); ++i) {
        if (testId > m_results.at(i)->testId()) {
            insertAt = i;
            break;
        }
    }

    applyCurrentSort(model);
    emit rowsAboutToBeInserted(insertAt, insertAt);
    m_results.insert(insertAt, model);
    if (testId > 0)
        m_loadedTestIds.insert(testId);
    emit rowsInserted(insertAt, insertAt);
    emit snapshotChanged();

    if (!m_initialReadyEmitted) {
        m_initialReadyEmitted = true;
        qCInfo(lcAnalysis).nospace() << "First result loaded (test " << testId << "); showing results while the rest load";
        emit initialDataReady(m_results.size());
        emit sortChanged();
    }
}

/**
 * @brief Checks whether a test is already loaded.
 */
bool RemoteAnalysisManager::hasTestId(int testId) const
{
    return testId > 0 && m_loadedTestIds.contains(testId);
}

/**
 * @brief Adds a test id to the fetch queue unless invalid, loaded or already queued.
 */
void RemoteAnalysisManager::enqueueFetch(const QString &testId)
{
    bool ok = false;
    const int id = testId.toInt(&ok);
    if (!ok || id <= 0 || hasTestId(id) || m_fetchQueue.contains(testId))
        return;
    m_fetchQueue.append(testId);
}

/**
 * @brief Requests the next queued test if no request is in flight.
 */
void RemoteAnalysisManager::pumpFetchQueue()
{
    if (!m_xrfclient || m_fetchInFlight)
        return;

    if (m_fetchQueue.isEmpty()) {
        finishPagingBatch();
        finishInitialLoadIfIdle();
        return;
    }

    const QString nextId = m_fetchQueue.takeFirst();
    bool ok = false;
    const int id = nextId.toInt(&ok);
    if (!ok || id <= 0 || hasTestId(id)) {
        pumpFetchQueue();
        return;
    }

    m_fetchInFlight = true;
    m_fetchInFlightId = nextId;
    m_fetchTimeoutTimer.start();
    m_xrfclient->getResults(nextId);
}

/**
 * @brief Emits initialDataReady() once per load when there is nothing left to fetch.
 */
void RemoteAnalysisManager::finishInitialLoadIfIdle()
{
    if (m_initialReadyEmitted || m_fetchInFlight || !m_fetchQueue.isEmpty())
        return;

    m_initialReadyEmitted = true;
    qCInfo(lcAnalysis) << "Initial load finished with" << m_results.size() << "result(s)";
    emit initialDataReady(m_results.size());
    emit sortChanged();
}

/**
 * @brief Gives up on a test result request that got no answer and fetches the next one.
 */
void RemoteAnalysisManager::onFetchTimeout()
{
    if (!m_fetchInFlight)
        return;

    qCWarning(lcAnalysis).noquote().nospace() << "No answer for test " << m_fetchInFlightId << " within "
                                              << FetchTimeoutMs << " ms; skipping it (" << m_fetchQueue.size()
                                              << " still queued)";
    m_fetchInFlight = false;
    pumpFetchQueue();
}

/**
 * @brief Extracts test ids from "tidInfo", "testIds" or "xrfString".
 */
QList<int> RemoteAnalysisManager::extractTestIds(const QJsonObject &params)
{
    QList<int> ids;

    for (const QJsonValue &value : params.value(QStringLiteral("tidInfo")).toArray()) {
        const int id = value.toObject().value(QStringLiteral("tid")).toInt(-1);
        if (id > 0)
            ids.append(id);
    }

    if (ids.isEmpty()) {
        for (const QJsonValue &value : params.value(QStringLiteral("testIds")).toArray()) {
            const int id = value.isObject()
            ? value.toObject().value(QStringLiteral("tid")).toInt(-1)
            : value.toInt(-1);
            if (id > 0)
                ids.append(id);
        }
    }

    if (ids.isEmpty() && params.contains(QStringLiteral("xrfString"))) {
        bool ok = false;
        const int id = params.value(QStringLiteral("xrfString")).toString().toInt(&ok);
        if (ok && id > 0)
            ids.append(id);
    }

    return ids;
}

/**
 * @brief Computes the grade specification bar for one element.
 */
QString RemoteAnalysisManager::calculateGradeSpec(double concentration, double errorValue,
                                                  double minVal, double maxVal)
{
    if (maxVal <= minVal)
        return QString();

    const double matchNSigma = 3.0;
    const double errorVal = errorValue * matchNSigma;

    const double width1 = (minVal <= 0.0) ? 0.0 : errorVal;
    const double width2 = (maxVal >= 100.0) ? 0.0 : errorVal;

    double totalWidth = maxVal - minVal + width1 + width2;

    if ((width1 > 0.0 && width2 == 0.0) || (width1 == 0.0 && width2 > 0.0))
        totalWidth = totalWidth * 10.0 / 9.0;
    else if (width1 > 0.0 && width2 > 0.0)
        totalWidth = totalWidth * 5.0 / 4.0;

    const double errorPercent = (totalWidth > 0.0) ? (errorVal / totalWidth) : 0.0;

    const double lowerBound = qBound(0.0,
                                     minVal - (minVal == 0 ? 0 : errorVal),
                                     100.0);
    const double upperBound = qBound(0.0,
                                     maxVal + (maxVal == 0 ? 0 : errorVal),
                                     100.0);

    double arrowPercent = 0.0;
    if (upperBound > lowerBound)
        arrowPercent = (concentration - lowerBound) / (upperBound - lowerBound);

    arrowPercent = qBound(0.0, arrowPercent, 1.0);
    arrowPercent = arrowPercent * (1.0 - (minVal == 0 ? 0 : 0.10) - (maxVal == 0 ? 0 : 0.10))
                   + (minVal == 0 ? 0 : 0.10);

    return QStringLiteral(",")
           + QString::number(minVal, 'f', 2) + QLatin1Char(',')
           + QString::number(maxVal, 'f', 2) + QLatin1Char(',')
           + QString::number(arrowPercent, 'f', 2) + QLatin1Char(',')
           + (minVal == 0 ? QStringLiteral("0") : QStringLiteral("0.10")) + QLatin1Char(',')
           + (minVal == 0 ? QStringLiteral("0") : QString::number(errorPercent, 'f', 2)) + QLatin1Char(',')
           + (maxVal == 0 ? QStringLiteral("0") : QString::number(errorPercent, 'f', 2)) + QLatin1Char(',')
           + (maxVal == 0 ? QStringLiteral("0") : QStringLiteral("0.10"));
}

/**
 * @brief Creates a Model from a command 101 test result.
 */
Model *RemoteAnalysisManager::createModelFromTestResult(const QJsonObject &testResult)
{
    const QJsonObject analysis = testResult.value(QStringLiteral("analysis")).toObject();
    const QJsonArray chemistry = testResult.value(QStringLiteral("chemistry")).toArray();
    const QJsonArray gradeMatch = testResult.value(QStringLiteral("gradeMatch")).toArray();
    const QString gradeMatchMessage = gradeMatch.isEmpty() ? QStringLiteral("No grade match") : QString();
    const QString testErrorInfo = analysis.value(QStringLiteral("testErrorInfo")).toString().trimmed();
    const QString userFactorName = analysis.value(QStringLiteral("userFactorName")).toString().trimmed();
    const QJsonArray spectra = testResult.value(QStringLiteral("spectra")).toArray();
    const QJsonObject testInfoObj = testResult.value(QStringLiteral("testInfo")).toObject();
    const QJsonArray notesOrder = testResult.value(QStringLiteral("notesOrder")).toArray();

    // Convert device grade-match data into a QVariantList for QML.
    QVariantList gradeMatchList;

    for (const QJsonValue &gradeValue : gradeMatch) {
        const QJsonObject gradeObject = gradeValue.toObject();

        QVariantMap grade;
        grade.insert(QStringLiteral("gradeName"),gradeObject.value(QStringLiteral("gradeName")).toString());
        grade.insert(QStringLiteral("matchNumberNew"), gradeObject.value(QStringLiteral("matchNumberNew")).toVariant());
        grade.insert(QStringLiteral("compGrade"), gradeObject.value(QStringLiteral("compGrade")).toVariant());
        gradeMatchList.append(grade);
    }

    const int testId = analysis.value(QStringLiteral("testId")).toInt(
        testResult.value(QStringLiteral("testId")).toInt(-1));

    QString gradeName;
    QHash<QString, QJsonObject> gradeSpecByElement;
    if (!gradeMatch.isEmpty()) {
        const QJsonObject firstGrade = gradeMatch.at(0).toObject();
        gradeName = firstGrade.value(QStringLiteral("gradeName")).toString();
        for (const QJsonValue &specVal : firstGrade.value(QStringLiteral("gradeSpec")).toArray()) {
            const QJsonObject spec = specVal.toObject();
            gradeSpecByElement.insert(spec.value(QStringLiteral("elementName")).toString(), spec);
        }
    }

    QList<QVariantMap> table;
    table.reserve(chemistry.size());
    for (const QJsonValue &chemVal : chemistry) {
        const QJsonObject chem = chemVal.toObject();
        QVariantMap row;

        const QString elementName = chem.value(QStringLiteral("elementName")).toString();
        const double concentration = chem.value(QStringLiteral("concentration")).toDouble();
        const double errorValue = chem.value(QStringLiteral("error")).toDouble();

        row.insert(QStringLiteral("elementName"), elementName);
        row.insert(QStringLiteral("concentration"), QString::number(concentration, 'f', 3));
        row.insert(QStringLiteral("error"), QString::number(errorValue, 'f', 3));
        row.insert(QStringLiteral("value"), concentration);

        if (gradeSpecByElement.contains(elementName)) {
            const QJsonObject spec = gradeSpecByElement.value(elementName);
            const double minVal = spec.value(QStringLiteral("minVal")).toDouble();
            const double maxVal = spec.value(QStringLiteral("maxVal")).toDouble();
            row.insert(QStringLiteral("gradeSpec"),
                       calculateGradeSpec(concentration, errorValue, minVal, maxVal));
            row.insert(QStringLiteral("matchResult"),
                       spec.value(QStringLiteral("matchResult")).toString());
        } else {
            row.insert(QStringLiteral("gradeSpec"), QString());
        }

        table.append(row);
    }

    QList<quint32> chartData;
    if (!spectra.isEmpty()) {
        const QJsonArray data = spectra.at(0).toObject().value(QStringLiteral("data")).toArray();
        chartData.reserve(data.size());
        for (const QJsonValue &sample : data)
            chartData.append(static_cast<quint32>(sample.toInteger()));
    }

    const QString testDateTimeStr = analysis.value(QStringLiteral("testDateTime")).toString();
    const QDateTime testDateTime =
        QDateTime::fromString(testDateTimeStr, QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    const QString formattedDate = testDateTime.isValid()
                                      ? testDateTime.toString(QStringLiteral("MMM dd"))
                                      : testDateTimeStr;
    const QString dateWithTid =
        formattedDate + QLatin1Char(' ') + analysis.value(QStringLiteral("tidName")).toString();

    QVariantList testInfo;
    if (!notesOrder.isEmpty()) {
        for (const QJsonValue &keyVal : notesOrder) {
            const QString key = keyVal.toString();
            QVariantMap row;
            row.insert(QStringLiteral("label"), key);
            row.insert(QStringLiteral("info"), testInfoObj.value(key).toString());
            testInfo.append(row);
        }
    } else {
        for (auto it = testInfoObj.begin(); it != testInfoObj.end(); ++it) {
            QVariantMap row;
            row.insert(QStringLiteral("label"), it.key());
            row.insert(QStringLiteral("info"), it.value().toString());
            testInfo.append(row);
        }
    }

    auto *model = new Model(this);
    model->setTestId(testId);
    model->setHeader(analysis.value(QStringLiteral("methodDispName")).toString());
    model->setSubHeader(gradeName);
    model->setDateSubHeader(dateWithTid);
    model->setTable(table);
    model->setChartData(chartData);
    model->setTestInfo(testInfo);
    model->setGradeMatch(gradeMatchList);
    model->setTestErrorInfo(testErrorInfo);
    model->setUserFactorName(userFactorName);
    model->setGradeMatchMessage(gradeMatchMessage);
    return model;
}


/**
 * @brief Switches the analysis method.
 */
void RemoteAnalysisManager::setCurrentMethod(const QString &methodId)
{
    if (!m_xrfclient)
        return;
    emit methodChanging();
    emit currentMethodIdChanged(methodId);
    m_xrfclient->setCurrentMethod(methodId);
}

/**
 * @brief Sends a beam configuration from QML (ignored if empty).
 */
void RemoteAnalysisManager::setBeamConfiguration(const QVariantMap &config)
{
    if (config.isEmpty() || !m_xrfclient)
        return;

    m_xrfclient->setBeamConfiguration(config);
}

/**
 * @brief Sends a beam configuration to the middleware (ignored if empty).
 */
void RemoteAnalysisManager::setBeamConfiguration(const QJsonObject &params)
{
    if (params.isEmpty() || !m_xrfclient)
        return;
    m_xrfclient->setBeamConfiguration(params);
}

/**
 * @brief Sends multiple test settings to the middleware (ignored if empty).
 */
void RemoteAnalysisManager::setMultipleTestSettings(const QJsonObject &params)
{
    if (params.isEmpty() || !m_xrfclient)
        return;
    m_xrfclient->setMultipleTestSettings(params);
}

/**
 * @brief Sends method display settings (ignored if empty).
 */
void RemoteAnalysisManager::setMethodDisplay(const QVariantMap &params)
{
    if (params.isEmpty() || !m_xrfclient)
        return;
    m_xrfclient->setMethodDisplay(params);
}

/**
 * @brief Requests the beam configuration / test times.
 */
void RemoteAnalysisManager::refreshBeamConfiguration()
{
    if (m_xrfclient)
        m_xrfclient->getTestTime();
}

/**
 * @brief Requests the multiple test settings.
 */
void RemoteAnalysisManager::refreshMultipleTestSettings()
{
    if (m_xrfclient)
        m_xrfclient->getMultipleTestSettings();
}

/**
 * @brief Requests the method display settings.
 */
void RemoteAnalysisManager::refreshMethodDisplay()
{
    if (m_xrfclient)
        m_xrfclient->getMethodDisplay();
}

/**
 * @brief Requests the list of notes templates.
 */
void RemoteAnalysisManager::refreshNotesList()
{
    if (m_xrfclient)
        m_xrfclient->getNotesList();
}

/**
 * @brief Requests the notes field settings.
 */
void RemoteAnalysisManager::refreshNotesSettings()
{
    if (m_xrfclient)
        m_xrfclient->getNotesFieldSetting();
}

/**
 * @brief Sends notes settings; a nested "testInfo" object is unwrapped first.
 */
void RemoteAnalysisManager::setNotesSettings(const QVariantMap &testInfoData)
{
    if (!m_xrfclient)
        return;

    QJsonObject root = QJsonObject::fromVariantMap(testInfoData);
    QJsonObject params = root.value(QStringLiteral("testInfo")).toObject();
    if (params.isEmpty())
        params = root;
    m_xrfclient->setNotesSettings(params);
}

/**
 * @brief Saves a notes template and updates the local copy immediately.
 */
void RemoteAnalysisManager::updateTestInfoTemplate(const QVariantMap &templateData)
{
    if (templateData.isEmpty() || !m_xrfclient)
        return;

    QJsonObject params;
    params.insert(QStringLiteral("templateName"),
                  templateData.value(QStringLiteral("templateName")).toString());
    params.insert(QStringLiteral("optionalTemplate"),
                  QJsonValue::fromVariant(templateData.value(QStringLiteral("optionalTemplate"))));

    m_xrfclient->updateTestInfoTemplate(params);
    emit notesTemplateReceived(templateData.value(QStringLiteral("templateName")).toString(),
                               templateData.value(QStringLiteral("optionalTemplate")));
}

/**
 * @brief Returns whether the middleware connection is up.
 */
bool RemoteAnalysisManager::middlewareConnected() const
{
    return m_middlewareConnected;
}

/**
 * @brief Sends multiple test settings from QML (ignored if empty).
 */
void RemoteAnalysisManager::setMultipleTestSettings(const QVariantMap &config)
{
    if (config.isEmpty() || !m_xrfclient)
        return;

    m_xrfclient->setMultipleTestSettings(config);
}

/**
 * @brief Sends the element display order.
 */
void RemoteAnalysisManager::setElementOrder(const QVariantMap &params)
{
    if (!m_xrfclient)
        return;

    QJsonObject jsonParams =QJsonObject::fromVariantMap(params);
    m_xrfclient->setElementOrder(jsonParams);
}

/**
 * @brief Requests the export settings.
 */
void RemoteAnalysisManager::getExportSettings()
{
    if (m_xrfclient)
        m_xrfclient->getExportSettings();
}

/**
 * @brief Requests the list of PDF report templates.
 */
void RemoteAnalysisManager::getPDFTemplateList()
{
    if (m_xrfclient)
        m_xrfclient->getPDFTemplateList();
}

/**
 * @brief Requests the list of export templates.
 */
void RemoteAnalysisManager::getExportTemplateList()
{
    if (m_xrfclient)
        m_xrfclient->getExportTemplateList();
}

/**
 * @brief Sends the export settings.
 */
void RemoteAnalysisManager::setExportSettings(const QVariantMap &params)
{
    if (params.isEmpty() || !m_xrfclient)
        return;

    m_xrfclient->setExportSettings(params);
}

/**
 * @brief Requests the batch mode templates.
 */
void RemoteAnalysisManager::getBatchModeTemplateList()
{
    if (m_xrfclient)
        m_xrfclient->getBatchModeTemplateList();
}

/**
 * @brief Logs a user in; the result arrives as loginSuccessful() or invalidPassword().
 */
void RemoteAnalysisManager::login(const QString &userID, const QString &password, bool withSound, bool fullLogin)
{
    if (m_xrfclient)
        m_xrfclient->login(userID, password, withSound, fullLogin);
}

/**
 * @brief Clears the session: results, paging state, sorting, user type and permissions.
 */
void RemoteAnalysisManager::logout()
{
    qCInfo(lcAnalysis) << "Logout: clearing session data";

    // Answers to requests still under way belong to the ended session.
    m_acceptResults = false;

    emit dataAboutToReset();

    // Result/session data
    qDeleteAll(m_results);
    m_results.clear();
    m_loadedTestIds.clear();
    m_fetchQueue.clear();

    // Fetch state
    m_fetchInFlight = false;
    m_fetchTimeoutTimer.stop();
    m_initialReadyEmitted = false;
    m_loadingOlder = false;
    m_loadingNewer = false;

    // Pagination
    m_largestTestId = 0;
    m_newestTrimmedId = 0;

    // Table/UI state
    m_lastSortedColumn = -1;
    m_currentOrder = Qt::AscendingOrder;

    // Temporary error
    m_lastError.clear();

    // Session permissions
    m_userType.clear();
    m_actionsData.clear();
    rebuildActionIndex();
    if (m_isLoggedIn) {
        m_isLoggedIn = false;
        emit isLoggedInChanged();
    }
    emit userTypeChanged();
    emit actionsDataChanged();

    emit dataReset();
    emit sortChanged();
    emit snapshotChanged();
    emit lastErrorChanged();

}

/**
 * @brief Requests the list of user factor templates.
 */
void RemoteAnalysisManager::refreshUserFactorsTemplateList()
{
    if (m_xrfclient)
        m_xrfclient->getUserFactorsTemplateList();
}

/**
 * @brief Requests the active user factor template.
 */
void RemoteAnalysisManager::refreshActiveUserFactor()
{
    if (m_xrfclient)
        m_xrfclient->getActiveUserFactor();
}

/**
 * @brief Requests one user factor template (answered with sampleRegionTableReceived()).
 */
void RemoteAnalysisManager::getUserFactorTemplate(const QString &templateName)
{
    if (!m_xrfclient || templateName.isEmpty())
        return;
    m_xrfclient->getUserFactorTemplate(templateName);
}

/**
 * @brief Saves the samples of a user factor template.
 */
void RemoteAnalysisManager::updateUserFactorTemplate(const QString &templateName, const QVariantList &sampleArray)
{
    if (!m_xrfclient || templateName.isEmpty())
        return;
    QJsonArray sampleJson = QJsonArray::fromVariantList(sampleArray);
    m_xrfclient->updateUserFactorTemplate(templateName, sampleJson);
}

/**
 * @brief Activates a user factor template.
 */
void RemoteAnalysisManager::setActiveUserFactor(const QString &templateName)
{
    if (m_xrfclient)
        m_xrfclient->setActiveUserFactor(templateName);
}

/**
 * @brief Requests the grade match settings.
 */
void RemoteAnalysisManager::refreshGradeMatchSettings()
{
    if (m_xrfclient)
        m_xrfclient->getGradeMatchSettings();
}

/**
 * @brief Sends the grade match settings.
 */
void RemoteAnalysisManager::setGradeMatchSettings(const QVariantMap &params)
{
    if (params.isEmpty() || !m_xrfclient)
        return;

    m_xrfclient->setGradeMatchSettings(params);
}

/**
 * @brief Requests the grades grouped by base.
 */
void RemoteAnalysisManager::getGradeListByBase()
{
    if (m_xrfclient)
        m_xrfclient->getGradeListByBase();
}

/**
 * @brief Requests the list of grade libraries.
 */
void RemoteAnalysisManager::getGradeLibrariesList()
{
    if (m_xrfclient)
        m_xrfclient->getGradeLibrariesList();
}

/**
 * @brief Requests the list of tramp libraries.
 */
void RemoteAnalysisManager::getTrampLibrariesList()
{
    if (m_xrfclient)
        m_xrfclient->getTrampLibrariesList();

}
