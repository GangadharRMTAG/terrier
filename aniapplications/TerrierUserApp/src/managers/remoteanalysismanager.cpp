/**
 * @file      src/managers/remoteanalysismanager.cpp
 * @brief     Implements client-side analysis state synchronisation from IPC snapshots.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/managers/remoteanalysismanager.h"
#include "include/transport/qWebSocketClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

/**
 * @brief Creates the manager and subscribes to the transport's messages, state and errors.
 */
RemoteAnalysisManager::RemoteAnalysisManager(QWebSocketClient *xrfclient, QObject *parent)
    : QObject(parent)
    , m_xrfclient(xrfclient)
{
    if (!m_xrfclient)
        return;

    connect(m_xrfclient, &QWebSocketClient::jsonReceived,
            this, &RemoteAnalysisManager::applyRingoPayload);
    connect(m_xrfclient, &QWebSocketClient::connectedChanged,
            this, &RemoteAnalysisManager::middlewareConnectedChanged);
    connect(m_xrfclient, &QWebSocketClient::handshakeReady, this, [this]() {
        loadInitialData();
    });
    connect(m_xrfclient, &QWebSocketClient::errorOccurred,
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
    m_xrfclient->getUserList();
}

/**
 * @brief Queues the next triggerThreshold() older test ids for fetching.
 */
void RemoteAnalysisManager::addOlderRecords()
{

    if (!m_xrfclient || m_loadedTestIds.isEmpty())
        return;

    m_loadingOlder = true;
    m_loadingNewer = false;

    int oldest = *std::min_element(m_loadedTestIds.constBegin(), m_loadedTestIds.constEnd());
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

    m_loadingOlder = false;
    m_loadingNewer = true;

    const int newest = *std::max_element(m_loadedTestIds.constBegin(),m_loadedTestIds.constEnd());

    if (newest >= m_largestTestId)
        return;

    const int lastId = qMin(newest + m_triggerThreshold, m_largestTestId);

    for (int id = newest + 1; id <= lastId; ++id)
        enqueueFetch(QString::number(id));

    pumpFetchQueue();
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

        /**
         * @brief Handles sort.
         */
        std::sort(table.begin(), table.end(),
                  [role, order](const QVariantMap &a, const QVariantMap &b) {

                      switch (role) {
                      case ElementNameRole:
                          return (order == Qt::AscendingOrder)
                                     ? a["elementName"].toString() < b["elementName"].toString()
                                     : a["elementName"].toString() > b["elementName"].toString();

                      case ConcentrationRole:
                          return (order == Qt::AscendingOrder)
                                     ? a["concentration"].toDouble() < b["concentration"].toDouble()
                                     : a["concentration"].toDouble() > b["concentration"].toDouble();

                      case ErrorRole:
                          return (order == Qt::AscendingOrder)
                                     ? a["error"].toDouble() < b["error"].toDouble()
                                     : a["error"].toDouble() > b["error"].toDouble();
                      }

                      return false;
                  });

        item->setTable(table);
    }

    emit dataReset();
}

/**
 * @brief Sorts all chemistry tables by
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
 */
Model *RemoteAnalysisManager::createModelFromJson(const QJsonObject &source)
{
    auto *result = new Model(this);
    result->setTestId(source.value(QStringLiteral("testId")).toInt(-1));
    result->setHeader(source.value(QStringLiteral("header")).toString());
    result->setSubHeader(source.value(QStringLiteral("subHeader")).toString());
    result->setDateSubHeader(source.value(QStringLiteral("dateSubHeader")).toString());

    QList<QVariantMap> table;
    for (const QJsonValue &row : source.value(QStringLiteral("table")).toArray())
        table.append(row.toObject().toVariantMap());
    result->setTable(table);

    QList<quint32> chartData;
    for (const QJsonValue &sample : source.value(QStringLiteral("chartData")).toArray())
        chartData.append(static_cast<quint32>(sample.toInteger()));
    result->setChartData(chartData);

    result->setTestInfo(source.value(QStringLiteral("testInfo")).toArray().toVariantList());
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

    qDebug() << "===== Full Snapshot Received =====";
    // qDebug().noquote() << QJsonDocument(snapshot).toJson(QJsonDocument::Indented);

    const QJsonArray results = snapshot.value(QStringLiteral("results")).toArray();
    // qDebug() << "Results count =" << results.size();

    m_results = createModelsFromJsonArray(results);
    applySortMetadata(snapshot);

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
    const QList<Model *> newModels =
        createModelsFromJsonArray(snapshot.value(QStringLiteral("results")).toArray());
    const int deleteCount = snapshot.value(QStringLiteral("deleteCount")).toInt(0);

    qDebug() << "appendOlderSnapshot: insert =" << newModels.size()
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

    applySortMetadata(snapshot);
    setLastError(QString());
    emit snapshotChanged();
    emit sortChanged();
}

/**
 * @brief Prepends newer results from a delta snapshot and trims the oldest end.
 */
void RemoteAnalysisManager::prependNewerSnapshot(const QJsonObject &snapshot)
{
    const QList<Model *> newModels = createModelsFromJsonArray(snapshot.value(QStringLiteral("results")).toArray());
    const int deleteCount = snapshot.value(QStringLiteral("deleteCount")).toInt(0);

    qDebug() << "prependNewerSnapshot: insert =" << newModels.size()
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

    applySortMetadata(snapshot);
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
bool RemoteAnalysisManager::hasActionPermission(QString actionID) const
{
    if (actionID.isEmpty())
        return true;
    if (!m_isLoggedIn || m_actionsData.isEmpty())
        return true;

    // mainTrayActions is a list of groups -> subGroups -> actions[] each with
    // an "actionID" and a "status".
    const QVariantList tray = m_actionsData.value(QStringLiteral("mainTrayActions")).toList();
    for (const QVariant &groupV : tray) {
        const QVariantMap group = groupV.toMap();
        const QVariantList subGroups = group.value(QStringLiteral("subGroups")).toList();
        if (subGroups.isEmpty()) {
            if (checkActionsList(group.value(QStringLiteral("actions")).toList(), actionID))
                return true;
        }
        for (const QVariant &sgV : subGroups) {
            const QVariantMap sg = sgV.toMap();
            const QVariantList actions = sg.value(QStringLiteral("actions")).toList();
            if (checkActionsList(actions, actionID))
                return true;
        }
    }

    return false;
}

/**
 * @brief Checks whether an actions list contains
 */
bool RemoteAnalysisManager::checkActionsList(const QVariantList &actions, const QString &actionID)
{
    for (const QVariant &aV : actions) {
        const QVariantMap a = aV.toMap();
        const QString id = a.value(QStringLiteral("actionID")).toString();
        if (id.isEmpty())
            continue;
        if (id == actionID)
            return true;
        // actionID may be stored as a plain key in non-standard payloads.
        if (a.contains(actionID))
            return true;
    }
    return false;
}

/**
 * @brief Checks whether an action is listed but disabled for the logged-in user.
 */
bool RemoteAnalysisManager::isActionDisabled(QString actionID) const
{
    if (actionID.isEmpty() || !m_isLoggedIn || m_actionsData.isEmpty())
        return false;

    const QVariantMap map = m_actionsData;

    // mainTrayActions groups -> subGroups -> actions[] each carry "status".
    const QVariantList tray = map.value(QStringLiteral("mainTrayActions")).toList();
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
            const QVariantMap a = aV.toMap();
            if (a.value(QStringLiteral("actionID")).toString() == actionID)
                return !a.value(QStringLiteral("status")).toBool();
        }
    }

    return false;
}




/**
 * @brief Removes
 */
void RemoteAnalysisManager::trimFront(int count)
{
    if (m_results.size() <= m_pageSize)
        return;

    emit rowsAboutToBeRemoved(0, count - 1);

    for (int i = 0; i < count && !m_results.isEmpty(); ++i) {
        Model *model = m_results.takeFirst();
        m_loadedTestIds.remove(model->testId());
        delete model;
    }

    emit rowsRemoved(0, count - 1);
}

/**
 * @brief Removes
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
 * @brief Dispatches one middleware message by command id / content.
 */
void RemoteAnalysisManager::applyRingoPayload(const QJsonObject &payload)
{
    // qDebug().noquote() << QJsonDocument(payload).toJson(QJsonDocument::Indented);

    const int commandId = payload.value(QStringLiteral("commandId")).toInt(-1);
    QJsonObject params = payload.value(QStringLiteral("params")).toObject();
    if (params.isEmpty())
        params = payload;

    if (commandId == 101 || params.contains(QStringLiteral("testResult"))) {
        m_fetchInFlight = false;
        const QJsonObject testResult = params.value(QStringLiteral("testResult")).toObject();
        if (testResult.isEmpty()) {
            if (m_results.isEmpty())
                setLastError(QStringLiteral("Ringo payload missing params.testResult"));
            pumpFetchQueue();
            return;
        }

        Model *model = createModelFromTestResult(testResult);
        keepResultInModel(model);
        setLastError(QString());
        if (m_fetchQueue.isEmpty() && m_results.size() > m_pageSize) {
            if (m_loadingOlder){
                trimFront(m_triggerThreshold);
                m_loadingOlder = false;
            }
            if(m_loadingNewer){
                trimBack(m_triggerThreshold);
                m_loadingNewer =  false;
            }
        }

        pumpFetchQueue();
        return;
    }

    if (commandId == 110 || params.contains(QStringLiteral("tidInfo")) || params.contains(QStringLiteral("testIds"))) {

        const QList<int> ids = extractTestIds(params);

        if (!ids.isEmpty()) {
            m_largestTestId = ids.first();
        }

        for (int id : ids) {
            enqueueFetch(QString::number(id));
        }

        pumpFetchQueue();
        return;
    }
    if (commandId == 701)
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

    if (commandId == 771) {
        emit beamConfigurationReceived(params);
        return;
    }

    if (commandId == 747) {
        emit multipleTestSettingsReceived(params);
        return;
    }

    if (commandId == 301) {
        const int errorCode =payload.value(QStringLiteral("error")).toObject().value(QStringLiteral("errorCode")).toInt();

        if (errorCode != 0) {
            // qDebug() << "Login failed. Error code:" << errorCode;
            emit invalidPassword();
            return;
        }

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

        m_xrfclient->getLatestTestIds(m_pageSize);
    }

    if(commandId == 739){
        emit methodDisplayReceived(params);
    }

    if(commandId == 779){
        emit exportSettingsChanged(params);
    }
    if(commandId == 789){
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

    if(commandId == 790){
        QString templateName = params.value(QStringLiteral("templateName")).toString();
        if (templateName.isEmpty())
            return;

        QJsonValue dataValue = params.value(templateName);
        emit notesTemplateReceived(templateName, dataValue.toVariant());
        return;
    }

    if (commandId == 818) {

        if (commandId == 818) {
            QJsonArray templateArray =params.value(QStringLiteral("templateList")).toArray();
            QStringList templates;
            for (const QJsonValue &value : templateArray) {
                if (value.isString())
                    templates.append(value.toString());
            }
            qDebug() << "PDF Template List:" << templates;
            emit pdfTemplateListReceived(templates);
            return;
        }
    }
    if(commandId == 781){
        QJsonArray array =params.value("exportTemplates").toArray();
        QStringList templates;
        for(const QJsonValue &value : array){
            if(value.isString())
                templates.append(value.toString());
        }
        qDebug() << "Export Template List:" << templates;
        emit exportTemplateListReceived(templates);
        return;
    }

    if(commandId == 769){
        emit notesSettingsReceived(params);
    }

    if(commandId == 614){
        batchModeTemplateListReceived(params);
    }

    if(commandId == 317){
        QStringList userIdList =params.value(QStringLiteral("userIdList")).toString().split(',', Qt::SkipEmptyParts);
        emit userListReceived(userIdList);
    }

    if (commandId == 403){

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

            //qDebug().noquote() << "ELEMENT ORDER RECEIVED:" << QJsonDocument(elementOrder).toJson(QJsonDocument::Indented);

        }
        QJsonValue roiValue =
            params.value(QStringLiteral("regionsOfInterest"));

        if (!roiValue.isObject()) {
            roiValue =
                payload.value(QStringLiteral("regionsOfInterest"));
        }

        if (roiValue.isObject()) {
            //qDebug().noquote()<< "REGIONS OF INTEREST RECEIVED:"<< QJsonDocument(roiValue.toObject()).toJson(QJsonDocument::Indented);
            emit regionsOfInterestReceived(roiValue.toObject());
        }
    }

    if(commandId == 750){
        QStringList userFactorTemplateList = params.value(QStringLiteral("userFactorTemplateList")).toString().split(',', Qt::SkipEmptyParts);
        emit userFactorTemplateListReceived(userFactorTemplateList);
    }

    if(commandId == 757){
        QString activeTemplate = params.value(QStringLiteral("name")).toString();
        emit activeTemplateReceived(activeTemplate);
    }

    if(commandId == 751){
        emit sampleRegionTableReceived(params);
    }

    if (commandId == 744) {
        qDebug().noquote()
        << "GRADE MATCH SETTINGS RECEIVED:"
        << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeMatchSettingsReceived(params);
    }

    if (commandId == 723) {

        qDebug().noquote()
        << "GRADE LIST RECEIVED:"<< QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeListByBaseReceived(params);

        return;
    }

    if (commandId == 722) {

        qDebug().noquote()
        << "GRADE LIBRARIES RECEIVED:"
        << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit gradeLibrariesReceived(params);

        return;
    }

    if (commandId == 725) {

        qDebug().noquote()
        << "TRAMP LIBRARIES RECEIVED:"
        << QJsonDocument(params).toJson(QJsonDocument::Compact);

        emit trampLibrariesReceived(params);

        return;
    }

    // qDebug() << "RingoAnalysisManager: ignoring commandId" << commandId;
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


    // qDebug().noquote() <<"all Data"<< QJsonDocument(payload).toJson(QJsonDocument::Indented);
    const QVariantMap map = actionsValue.toObject().toVariantMap();
    if (map != m_actionsData) {
        m_actionsData = map;
        emit actionsDataChanged();
    }

    // Collect every actionID the middleware allows for this login so we can
    // verify why a menu row shows or hides.
    QStringList ids;
    const QVariantList tray = map.value(QStringLiteral("mainTrayActions")).toList();
    for (const QVariant &groupV : tray) {
        const QVariantList subGroups = groupV.toMap()
        .value(QStringLiteral("subGroups")).toList();
        if (subGroups.isEmpty()) {
            const QVariantList flat = groupV.toMap()
            .value(QStringLiteral("actions")).toList();
            for (const QVariant &aV : flat)
                ids << aV.toMap().value(QStringLiteral("actionID")).toString();
        }
        for (const QVariant &sgV : subGroups) {
            const QVariantList actions = sgV.toMap()
            .value(QStringLiteral("actions")).toList();
            for (const QVariant &aV : actions)
                ids << aV.toMap().value(QStringLiteral("actionID")).toString();
        }
    }
    ids.removeAll(QString());
    ids.sort();
    // qDebug().noquote() << "actionsData mainTray IDs:" << ids;

    // Dump each action with its status so it is obvious in the logs which
    // rows are enabled vs disabled (status false).
    QStringList statusPairs;
    QStringList disabledIds;
    const QVariantList trayDump = map.value(QStringLiteral("mainTrayActions")).toList();
    for (const QVariant &groupV : trayDump) {
        const QVariantMap group = groupV.toMap();
        QString groupName = group.value(QStringLiteral("groupHeading")).toString();
        if (groupName.isEmpty())
            groupName = group.value(QStringLiteral("group")).toString();
        const QVariantList subGroups = group.value(QStringLiteral("subGroups")).toList();
        QVariantList actions;
        if (subGroups.isEmpty())
            actions = group.value(QStringLiteral("actions")).toList();
        else
            for (const QVariant &sgV : subGroups)
                actions << sgV.toMap().value(QStringLiteral("actions")).toList();
        for (const QVariant &aV : actions) {
            const QVariantMap a = aV.toMap();
            const QString id = a.value(QStringLiteral("actionID")).toString();
            const bool st = a.value(QStringLiteral("status")).toBool();
            statusPairs << QStringLiteral("%1[%2]=%3")
                               .arg(id, groupName, st ? QStringLiteral("TRUE") : QStringLiteral("FALSE"));
            if (!st)
                disabledIds << id;
        }
    }
    // qDebug().noquote() << "actionsData mainTray (id[group]=status):" << statusPairs;
    disabledIds.sort();
    // qDebug().noquote() << "actionsData raw sample:"<< QJsonDocument::fromVariant(trayDump.first()).toJson(QJsonDocument::Indented);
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

    emit rowsAboutToBeInserted(insertAt, insertAt);
    m_results.insert(insertAt, model);
    if (testId > 0)
        m_loadedTestIds.insert(testId);
    emit rowsInserted(insertAt, insertAt);
    emit snapshotChanged();

    if (!m_initialReadyEmitted) {
        m_initialReadyEmitted = true;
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
    if (!m_xrfclient || m_fetchInFlight || m_fetchQueue.isEmpty())
        return;

    const QString nextId = m_fetchQueue.takeFirst();
    bool ok = false;
    const int id = nextId.toInt(&ok);
    if (!ok || id <= 0 || hasTestId(id)) {
        pumpFetchQueue();
        return;
    }

    m_fetchInFlight = true;
    m_xrfclient->getResults(nextId);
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
        /**
         * @brief Handles from string.
         */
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
void RemoteAnalysisManager::setCurrentMethod(QString methodId)
{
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
                  /**
                   * @brief Handles from variant.
                   */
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
    m_xrfclient->getExportSettings();
}

/**
 * @brief Requests the list of PDF report templates.
 */
void RemoteAnalysisManager::getPDFTemplateList()
{
    m_xrfclient->getPDFTemplateList();
}

/**
 * @brief Requests the list of export templates.
 */
void RemoteAnalysisManager::getExportTemplateList()
{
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
    m_xrfclient->getBatchModeTemplateList();
}

/**
 * @brief Logs a user in; the result arrives as loginSuccessful() or invalidPassword().
 */
void RemoteAnalysisManager::login(QString userID, QString password, bool withSound,bool fullLogin)
{
    m_xrfclient->login(userID,password);
}

/**
 * @brief Clears the session: results, paging state, sorting, user type and permissions.
 */
void RemoteAnalysisManager::logout()
{
    qDebug() << "Logout: clearing session data";

    // Result/session data
    m_results.clear();
    m_loadedTestIds.clear();
    m_fetchQueue.clear();

    // Fetch state
    m_fetchInFlight = false;
    m_initialReadyEmitted = false;
    m_loadingOlder = false;
    m_loadingNewer = false;

    // Pagination
    m_largestTestId = 0;

    // Table/UI state
    m_lastSortedColumn = -1;
    m_currentOrder = Qt::AscendingOrder;

    // Temporary error
    m_lastError.clear();

    // Session permissions
    m_userType.clear();
    m_actionsData.clear();
    if (m_isLoggedIn) {
        m_isLoggedIn = false;
        emit isLoggedInChanged();
    }
    emit userTypeChanged();
    emit actionsDataChanged();

    emit dataAboutToReset();
    emit dataReset();
    emit sortChanged();
    emit snapshotChanged();
    emit lastErrorChanged();

    qDebug() << "Logout: session data cleared";
}

/**
 * @brief Requests the list of user factor templates.
 */
void RemoteAnalysisManager::refreshUserFactorsTemplateList()
{
    m_xrfclient->getUserFactorsTemplateList();
}

/**
 * @brief Requests the active user factor template.
 */
void RemoteAnalysisManager::refreshActiveUserFactor()
{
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
void RemoteAnalysisManager::updateUserFactorTemplate(QString templateName, const QVariantList &sampleArray)
{
    if (!m_xrfclient || templateName.isEmpty())
        return;
    QJsonArray sampleJson = QJsonArray::fromVariantList(sampleArray);
    m_xrfclient->updateUserFactorTemplate(templateName, sampleJson);
}

/**
 * @brief Activates a user factor template.
 */
void RemoteAnalysisManager::setActiveUserFactor(QString templateName)
{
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
