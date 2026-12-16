/**
 * @file      include/transport/middlewareclient.h
 * @brief     Declares the WebSocket transport for middleware communication.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef MIDDLEWARECLIENT_H
#define MIDDLEWARECLIENT_H

#include <QObject>
#include <QWebSocket>
#include <QJsonObject>
#include <QTimer>

#include "include/transport/middlewarecommand.h"

/**
 * @class MiddlewareClient
 * @brief WebSocket transport between the UI and the analyser middleware.
 * @details Opens the socket, performs the controller handshake ("Hi i am a
 * controller" / "Server ready"), sends numbered JSON commands
 * (<tt>{commandId, id, params}</tt>) as binary frames and emits every JSON object
 * received. After the first successful handshake a lost connection is retried
 * every 3 seconds.
 */
class MiddlewareClient : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)

public:
    /**
     * @brief Creates the client and wires the socket and reconnect timer.
     * @param parent Optional QObject parent.
     */
    explicit MiddlewareClient(QObject *parent = nullptr);
    /**
     * @brief Closes the connection.
     */
    ~MiddlewareClient();

    /**
     * @brief Reports whether the socket is connected.
     * @return @c true while the socket is open.
     */
    bool isConnected() const;
    /**
     * @brief Reports whether the middleware handshake has completed.
     * @return @c true once "Server ready" was received on the current connection.
     */
    bool isHandshakeReady() const { return m_handshakeDone; }

    /**
     * @brief Opens the socket to serverUrl() unless already connected or connecting.
     */
    void connectToServer();
    /**
     * @brief Stops reconnecting, closes (or aborts a pending) socket and resets the handshake state.
     */
    void disconnectFromServer();
    /**
     * @brief Chooses whether failed attempts are retried before the first successful connection.
     * @details Off by default, so a mistyped address is not retried forever. The device
     * itself turns it on because its address is fixed and the middleware may start later.
     * @param enabled @c true to keep retrying.
     */
    void setRetryInitialConnection(bool enabled);

    /**
     * @brief Sends a pre-built command object.
     * @details Dropped if the socket is not connected or the handshake is not done.
     * @param command Complete command JSON object.
     */
    void sendCommand(const QJsonObject &command);

    /**
     * @brief Requests the full results of one test (command 101).
     * @param testId Test identifier ("xrfString").
     */
    void getResults(const QString &testId);
    /**
     * @brief Requests the ids of the most recent tests (command 110).
     * @param count Number of ids to fetch; values <= 0 default to 25.
     */
    void getLatestTestIds(int count);

    /**
     * @brief Requests a notes template by name (command 790).
     * @param templateName Template name.
     */
    void getNotesSettings(const QString &templateName);
    /**
     * @brief Sends a command with the next request id.
     * @details Dropped if the socket is not connected or the handshake is not done.
     * @param command Middleware command.
     * @param params Command parameters.
     */
    void sendCommand(MiddlewareCommand command, const QJsonObject &params = {});
    /**
     * @brief Requests the list of notes templates (command 789).
     */
    void getNotesList();
    /**
     * @brief Logs a user in (command 301).
     * @param userID User name.
     * @param password PIN / password.
     * @param withSound Whether the device plays the login sound.
     * @param fullLogin Whether a full (not quick) login is performed.
     */
    void login(const QString &userID, const QString &password, bool withSound = true, bool fullLogin = true);
    /**
     * @brief Selects the analysis method (command 703).
     * @details 1.5 s later the method-specific settings (test time, multiple tests,
     * method display, notes, batch templates, export, user factors, grade match) are
     * re-requested; a newer method change cancels the pending refresh.
     * @param methodId Middleware method id.
     */
    void setCurrentMethod(const QString &methodId);
    /**
     * @brief Requests the list of analysis methods (command 701).
     */
    void getMethodList();
    /**
     * @brief Requests the beam configuration / test times (command 771).
     */
    void getTestTime();
    /**
     * @brief Writes the beam configuration (command 772).
     * @param params Beam configuration object.
     */
    void setBeamConfiguration(const QJsonObject &params);
    /**
     * @brief Writes the beam configuration (command 772) from a QML map.
     * @param config Beam configuration map.
     */
    void setBeamConfiguration(const QVariantMap &config);
    /**
     * @brief Writes the element display order (command 792).
     * @param params Element order object.
     */
    void setElementOrder(const QJsonObject &params);
    /**
     * @brief Requests the multiple test settings (command 747).
     */
    void getMultipleTestSettings();
    /**
     * @brief Writes the multiple test settings (command 748).
     * @param params Multiple test settings object.
     */
    void setMultipleTestSettings(const QJsonObject &params);
    /**
     * @brief Requests the export settings (command 779).
     */
    void getExportSettings();
    /**
     * @brief Requests the list of PDF report templates (command 818).
     */
    void getPDFTemplateList();
    /**
     * @brief Requests the list of export templates (command 781).
     */
    void getExportTemplateList();
    /**
     * @brief Writes the export settings (command 780).
     * @param params Export settings map.
     */
    void setExportSettings(const QVariantMap &params);

    /**
     * @brief Requests the method display settings (command 739).
     */
    void getMethodDisplay();
    /**
     * @brief Writes the method display settings (command 738).
     * @param params Method display map.
     */
    void setMethodDisplay(const QVariantMap &params);
    /**
     * @brief Requests the notes field settings (command 769).
     */
    void getNotesFieldSetting();
    /**
     * @brief Writes the notes settings (command 788).
     * @param params Notes settings object.
     */
    void setNotesSettings(const QJsonObject &params);
    /**
     * @brief Creates or updates a notes (test info) template (command 785).
     * @param params Template object.
     */
    void updateTestInfoTemplate(const QJsonObject &params);
    /**
     * @brief Writes the multiple test settings (command 748) from a QML map.
     * @param params Multiple test settings map.
     */
    void setMultipleTestSettings(const QVariantMap &params);
    /**
     * @brief Requests the batch mode templates (command 614).
     */
    void getBatchModeTemplateList();

    /**
     * @brief Requests the list of users (command 317).
     */
    void getUserList();
    /**
     * @brief Requests the list of user factor templates (command 750).
     */
    void getUserFactorsTemplateList();
    /**
     * @brief Requests the active user factor template (command 757).
     */
    void getActiveUserFactor();
    /**
     * @brief Requests one user factor template (command 751).
     * @param templateName Template name.
     */
    void getUserFactorTemplate(const QString &templateName);
    /**
     * @brief Writes the samples of a user factor template (command 755).
     * @param templateName Template name.
     * @param sampleArray Sample rows.
     */
    void updateUserFactorTemplate(const QString &templateName, const QJsonArray &sampleArray);
    /**
     * @brief Activates a user factor template (command 756).
     * @param templateName Template name.
     */
    void setActiveUserFactor(const QString &templateName);
    /**
     * @brief Sets the WebSocket URL used by connectToServer() and stops pending reconnects.
     * @param url WebSocket URL, e.g. "ws://192.168.1.10:7860".
     */
    void setServerUrl(const QString &url);
    /**
     * @brief Returns the WebSocket URL.
     * @return Current server URL.
     */
    QString serverUrl() const;

    /**
     * @brief Requests the grade match settings (command 744).
     */
    void getGradeMatchSettings();
    /**
     * @brief Writes the grade match settings (command 745).
     * @param params Grade match settings map.
     */
    void setGradeMatchSettings(const QVariantMap &params);
    /**
     * @brief Requests the grades grouped by base (command 723).
     */
    void getGradeListByBase();
    /**
     * @brief Requests the list of grade libraries (command 722).
     */
    void getGradeLibrariesList();
    /**
     * @brief Requests the list of tramp libraries (command 725).
     */
    void getTrampLibrariesList();
signals:
    /**
     * @brief Emitted when the socket has connected (before the handshake).
     */
    void connected();
    /**
     * @brief Emitted when the socket has disconnected.
     */
    void disconnected();
    /**
     * @brief Emitted when isConnected() changes.
     */
    void connectedChanged();
    /**
     * @brief Emitted when the middleware answered the handshake with "Server ready".
     */
    void handshakeReady();

    /**
     * @brief Emitted for every JSON object received.
     * @param json Parsed message.
     */
    void jsonReceived(const QJsonObject &json);
    /**
     * @brief Emitted for every text frame received, before parsing.
     * @param text Raw text message.
     */
    void textReceived(const QString &text);

    /**
     * @brief Emitted on socket errors and JSON parse errors.
     * @param error Error description.
     */
    void errorOccurred(const QString &error);
    /**
     * @brief Emitted for every JSON object received (consumed by RemoteAnalysisManager).
     * @param snapshot Parsed message.
     */
    void snapshotReceived(const QJsonObject &snapshot);
    /**
     * @brief Emitted when serverUrl() changes.
     */
    void serverUrlChanged();

private slots:
    /**
     * @brief Marks the socket connected and sends the controller handshake.
     */
    void onConnected();
    /**
     * @brief Resets the connection state and schedules a reconnect if previously connected.
     */
    void onDisconnected();

    /**
     * @brief Handles text frames: completes the handshake or parses JSON payloads.
     * @param message Text frame.
     */
    void onTextMessageReceived(const QString &message);
    /**
     * @brief Parses a binary frame as JSON.
     * @param message Binary frame.
     */
    void onBinaryMessageReceived(const QByteArray &message);

    /**
     * @brief Reconnect timer handler; calls connectToServer().
     */
    void reconnect();
    /**
     * @brief Connect timer handler; abandons an attempt without a completed handshake.
     */
    void onConnectTimeout();

private:
    /**
     * @brief Starts the reconnect timer if a connection is wanted and retrying is allowed.
     */
    void scheduleReconnect();
    /**
     * @brief Parses @p data and emits jsonReceived() / snapshotReceived(), or errorOccurred().
     * @param data UTF-8 JSON bytes.
     */
    void processJson(const QByteArray &data);
    /**
     * @brief Sends a complete command object as a binary frame.
     * @details Dropped (and logged) if the socket is not connected or the handshake
     * is not done. The logged copy has its password redacted.
     * @param command Complete command JSON object.
     */
    void sendFrame(const QJsonObject &command);

    QWebSocket m_socket;  ///< Underlying WebSocket.

    bool m_connected = false;  ///< Socket connected flag.
    bool m_handshakeDone = false;  ///< Handshake completed on the current connection.
    bool m_connectionWanted = false;  ///< connectToServer() was called and not undone by disconnectFromServer().
    bool m_retryInitialConnection = false;  ///< Retry even before the first successful handshake.
    bool m_hasConnectedOnce = false;  ///< Enables auto-reconnect after the first successful handshake.

    QString m_url = QStringLiteral("ws://127.0.0.1:7860");  ///< Middleware WebSocket URL.

    QTimer m_connectTimer;  ///< Single-shot limit for connecting plus handshake.
    QTimer m_reconnectTimer;  ///< Single-shot 3 s reconnect timer.
    int m_requestId = 1;  ///< Next command request id.
    int m_methodFetchGeneration = 0;  ///< Cancels stale post-method-change settings refreshes.
};

#endif
