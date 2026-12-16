/**
 * @file      src/appinterface.cpp
 * @brief     Implementation of AppInterface.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/appinterface.h"
#include <QHostAddress>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QUrl>
#include <QtCharts/QXYSeries>
#include "include/managers/remoteanalysismanager.h"
#include "include/viewmodels/chemistrytablevm.h"
#include "include/viewmodels/testresultlistmodel.h"

namespace {
Q_LOGGING_CATEGORY(lcApp, "terrier.app", QtInfoMsg)
} // namespace

/**
 * @brief Creates the transport, analysis manager and view-models and wires their signals.
 */
AppInterface::AppInterface(QObject *parent)
    : QObject(parent)
{

    m_webSocketClient = new MiddlewareClient(this);
    m_analysis = new RemoteAnalysisManager(m_webSocketClient, this);
    m_resultsModel = new TestResultListModel(m_analysis, this);
    m_chemistryTable = new ChemistryTableVm(m_analysis, this);
    m_methodListVm = new MethodListVm(m_analysis, this);
    m_settings = new SettingsManager(this);

    wireLegacySignals();

    QObject::connect(m_webSocketClient, &MiddlewareClient::errorOccurred,
                     this, &AppInterface::connectionErrorOccurred);
    QObject::connect(m_webSocketClient, &MiddlewareClient::handshakeReady,
                     this, &AppInterface::middlewareConnected);
}

/**
 * @brief Disconnects from the middleware and releases all owned backend objects.
 */
AppInterface::~AppInterface()
{
    m_webSocketClient->disconnectFromServer();
    delete m_settings;
    delete m_methodListVm;
    delete m_chemistryTable;
    delete m_resultsModel;
    delete m_analysis;
    delete m_webSocketClient;

}
/**
 * @brief Connects analysis manager signals to AppInterface signals and SettingsManager setters.
 */
void AppInterface::wireLegacySignals()
{
    connect(m_analysis, &RemoteAnalysisManager::snapshotChanged,
            this, &AppInterface::triggerThresholdChanged);
    connect(m_analysis, &RemoteAnalysisManager::sortChanged,
            this, &AppInterface::sortChanged);
    connect(m_analysis, &RemoteAnalysisManager::initialDataReady,
            this, &AppInterface::initialDataReady);

    connect(m_analysis, &RemoteAnalysisManager::methodChanging, this, [this]() {
        m_settings->setBeamConfiguration({});
        m_settings->setNotesSettings({});
        m_settings->setNotesTemplateList({});
        m_settings->setMethodDisplay({});
        m_settings->setMultipleTestSettings({});
        m_settings->setExportSettings({});
    });

    connect(m_analysis,
            &RemoteAnalysisManager::multipleTestSettingsReceived,
            this,
            [this](const QJsonObject &params) {
                m_settings->setMultipleTestSettings(params.toVariantMap());
            });

    connect(m_analysis,
            &RemoteAnalysisManager::batchModeTemplateListReceived,
            this,
            [this](const QJsonObject &params) {
                m_settings->setBatchModeTemplateList(params.toVariantMap());
            });

    connect(m_analysis, &RemoteAnalysisManager::methodDisplayReceived, this,[this](const QJsonObject &params) {
                m_settings->setMethodDisplay(params.toVariantMap());
            });

    connect(m_analysis, &RemoteAnalysisManager::beamConfigurationReceived,this, [this](const QJsonObject &params) {
        m_settings->setBeamConfiguration(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::elementOrderReceived,this,[this](const QJsonObject &params){
        m_settings->setElementOrder(params.toVariantMap());
    });

    connect(m_analysis, &RemoteAnalysisManager::exportSettingsChanged,this, [this](const QJsonObject &params) {
        m_settings->setExportSettings(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::notesTemplateListReceived,this,[this](const QStringList &list) {
        m_settings->setNotesTemplateList(list);
    });

    connect(m_analysis,&RemoteAnalysisManager::notesTemplateReceived,this,[this](const QString &templateName,const QVariant &templateData) {
        m_settings->setNotesTemplate(templateName,templateData);
    });

    connect(m_analysis,&RemoteAnalysisManager::pdfTemplateListChanged,this,[this](const QStringList &list) {
        m_settings->setPdfTemplateList(list);
    });

    connect(m_analysis,&RemoteAnalysisManager::pdfTemplateListReceived,this,[this](const QStringList &list) {
        m_settings->setPdfTemplateList(list);
    });


    connect(m_analysis,&RemoteAnalysisManager::exportTemplateListReceived,this,[this](const QStringList &list){
        m_settings->setExportTemplateList(list);
    });

    connect(m_analysis,&RemoteAnalysisManager::userListReceived,this,[this](const QStringList &list) {
        m_settings->setUserList(list);
    });

    connect(m_analysis,&RemoteAnalysisManager::notesSettingsReceived,this,[this](const QJsonObject &params) {
        if (params.contains(QStringLiteral("settings"))) {
            m_settings->setNotesSettings(params.toVariantMap());
            return;
        }
        QJsonObject wrapped;
        wrapped.insert(QStringLiteral("settings"), params);
        m_settings->setNotesSettings(wrapped.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::userFactorTemplateListReceived,this,[this](const QStringList &list) {
        m_settings->setUserFactorTemplateList(list);
    });

    connect(m_analysis,&RemoteAnalysisManager::activeTemplateReceived,this,[this](const QString &templateName) {
        m_settings->setActiveUserFactor(templateName);
    });

    connect(m_analysis,&RemoteAnalysisManager::sampleRegionTableReceived,this,[this](const QJsonObject &params) {
        m_settings->setSampleRegionTable(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::regionsOfInterestReceived,this,[this](const QJsonObject &params) {
        m_settings->setRegionsOfInterest(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::gradeMatchSettingsReceived,this,[this](const QJsonObject &params) {
        m_settings->setGradeMatchSettings(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::gradeListByBaseReceived,this,[this](const QJsonObject &params){
        m_settings->setGradeListByBase(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::gradeLibrariesReceived,this,[this](const QJsonObject &params) {
        m_settings->setGradeLibraries(params.toVariantMap());
    });

    connect(m_analysis,&RemoteAnalysisManager::trampLibrariesReceived,this, [this](const QJsonObject &params) {
        m_settings->setTrampLibraries(params.toVariantMap());
    });
}

/**
 * @brief Returns the number of remaining rows that triggers loading more results.
 */
int AppInterface::triggerThreshold() const
{
    return m_analysis->triggerThreshold();
}

/**
 * @brief Returns the chemistry table column (role) used for the last sort.
 */
int AppInterface::lastSortedColumn() const
{
    return m_analysis->lastSortedColumn();
}

/**
 * @brief Returns the current chemistry table sort order.
 */
int AppInterface::currentOrder() const
{
    return m_analysis->currentOrder();
}

/**
 * @brief Sorts the chemistry table of the loaded results by the given column.
 */
void AppInterface::sortTable(int role)
{
    m_chemistryTable->sortTable(role);
}

/**
 * @brief Requests the next page of older results from the middleware.
 */
void AppInterface::addRecordto()
{
    m_analysis->addOlderRecords();
}

/**
 * @brief Requests the next page of newer results from the middleware.
 */
void AppInterface::removeRecord()
{
    m_analysis->addNewerRecords();
}

/**
 * @brief Restores the default chemistry table ordering.
 */
void AppInterface::resetSorting()
{
    m_chemistryTable->resetSorting();
}

/**
 * @brief Replaces all points of a chart series with a spectrum in a single update.
 */
double AppInterface::setSpectrumPoints(QObject *series, const QVariant &counts) const
{
    auto *xySeries = qobject_cast<QXYSeries *>(series);
    if (!xySeries)
        return 0.0;

    QList<QPointF> points;
    double maxCount = 0.0;
    const auto addPoint = [&points, &maxCount](double count) {
        points.append(QPointF(points.size(), count));
        maxCount = qMax(maxCount, count);
    };

    if (counts.metaType() == QMetaType::fromType<QList<quint32>>()) {
        const QList<quint32> values = counts.value<QList<quint32>>();
        points.reserve(values.size());
        for (quint32 count : values)
            addPoint(count);
    } else {
        const QVariantList values = counts.toList();
        points.reserve(values.size());
        for (const QVariant &count : values)
            addPoint(count.toDouble());
    }

    xySeries->replace(points);
    return maxCount;
}

/**
 * @brief Connects (or reconnects) the WebSocket transport to the middleware.
 */
void AppInterface::connectToMiddleware(const QString &serverUrl)
{
    if (!m_webSocketClient)
        return;

    QString input = serverUrl.trimmed();
    if (input.isEmpty()) {
        emit connectionErrorOccurred(tr("Enter the device IP address"));
        return;
    }

    // Bare IP -> ws://IP:7860
    if (!input.contains(QStringLiteral("://"))) {
        if (input.contains(QLatin1Char(':'))) {
            input = QStringLiteral("ws://%1").arg(input);
        } else {
            input = QStringLiteral("ws://%1:7860").arg(input);
        }
    }

    const QUrl url(input);
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || url.host().isEmpty()
        || (scheme != QLatin1String("ws") && scheme != QLatin1String("wss"))) {
        emit connectionErrorOccurred(tr("Enter an IP address, host:port, or a ws:// or wss:// URL"));
        return;
    }

    // Plain ws:// sends the login PIN unencrypted; only loopback (the device itself) is safe.
    const bool isLoopback = url.host() == QLatin1String("localhost")
                            || QHostAddress(url.host()).isLoopback();
    if (scheme == QLatin1String("ws") && !isLoopback) {
#ifdef TERRIER_REQUIRE_TLS_FOR_REMOTE
        emit connectionErrorOccurred(tr("Remote devices must use a secure wss:// address"));
        return;
#else
        qCWarning(lcApp).noquote() << "Connecting to" << url.host()
                         << "without encryption; the login PIN is sent in plain text. Use wss:// for remote devices.";
#endif
    }

    qCInfo(lcApp).noquote() << "Connection requested to" << url.toString();
    m_webSocketClient->disconnectFromServer();
    // On the device the address is fixed and the middleware may start after this app.
    m_webSocketClient->setRetryInitialConnection(isIMXBuild());
    m_webSocketClient->setServerUrl(input);
    m_webSocketClient->connectToServer();
}
