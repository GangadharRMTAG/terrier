/**
 * @file      test/common/fakemiddleware.h
 * @brief     In-process stand-in for the analyser middleware, used by the transport tests.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef FAKEMIDDLEWARE_H
#define FAKEMIDDLEWARE_H

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

#include "include/transport/middlewareclient.h"

/**
 * @class FakeMiddleware
 * @brief Local WebSocket server that speaks the middleware handshake and records commands.
 * @details Listens on 127.0.0.1 on a free port. connectClient() connects a
 * MiddlewareClient, checks its greeting and answers "Server ready". Every binary
 * frame the client sends is parsed and kept in commands().
 */
class FakeMiddleware
{
public:
    /**
     * @brief Starts listening on a free loopback port.
     */
    FakeMiddleware()
        : m_server(QStringLiteral("FakeMiddleware"), QWebSocketServer::NonSecureMode)
    {
        m_listening = m_server.listen(QHostAddress::LocalHost, 0);
        QObject::connect(&m_server, &QWebSocketServer::newConnection, &m_server, [this]() {
            m_peer = m_server.nextPendingConnection();
            QObject::connect(m_peer, &QWebSocket::textMessageReceived, &m_server,
                             [this](const QString &text) { m_texts.append(text); });
            QObject::connect(m_peer, &QWebSocket::binaryMessageReceived, &m_server,
                             [this](const QByteArray &data) {
                                 m_commands.append(QJsonDocument::fromJson(data).object());
                             });
        });
    }

    /**
     * @brief Reports whether the server is listening.
     */
    bool isListening() const { return m_listening; }

    /**
     * @brief Returns the ws:// URL of the server.
     */
    QString url() const
    {
        return QStringLiteral("ws://127.0.0.1:%1").arg(m_server.serverPort());
    }

    /**
     * @brief Connects @p client and waits until its greeting arrived.
     * @param client Client under test.
     * @param completeHandshake Answers "Server ready" and waits for handshakeReady() when @c true.
     * @return @c true when every step happened within the timeout.
     */
    bool connectClient(MiddlewareClient &client, bool completeHandshake = true)
    {
        QSignalSpy ready(&client, &MiddlewareClient::handshakeReady);
        client.setServerUrl(url());
        client.connectToServer();
        if (!QTest::qWaitFor([this]() { return !m_texts.isEmpty(); }, TimeoutMs))
            return false;
        if (m_texts.constFirst() != QLatin1String("Hi i am a controller"))
            return false;
        if (!completeHandshake)
            return true;
        m_peer->sendTextMessage(QStringLiteral("Server ready"));
        return ready.wait(TimeoutMs) || ready.count() == 1;
    }

    /**
     * @brief Waits until at least @p count commands have been received.
     * @return @c true if they arrived within the timeout.
     */
    bool waitForCommands(int count)
    {
        return QTest::qWaitFor([this, count]() { return m_commands.size() >= count; }, TimeoutMs);
    }

    /**
     * @brief Commands received so far, in order.
     */
    const QList<QJsonObject> &commands() const { return m_commands; }

private:
    static constexpr int TimeoutMs = 3000;  ///< Wait limit for each network step.

    QWebSocketServer m_server;      ///< Listening server.
    QWebSocket *m_peer = nullptr;   ///< Connected client socket (owned by m_server).
    bool m_listening = false;       ///< listen() succeeded.
    QStringList m_texts;            ///< Text frames received.
    QList<QJsonObject> m_commands;  ///< Binary frames received, parsed as JSON.
};

#endif // FAKEMIDDLEWARE_H
