#pragma once

#include <QObject>
#include <QJsonObject>
#include <QWebSocket>
#include <qqmlintegration.h>

#include "AiMessageModel.h"

class AiAgentService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(AiAgentService)

    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY serverUrlChanged)
    Q_PROPERTY(QString sessionId READ sessionId CONSTANT)
    Q_PROPERTY(AiMessageModel *messages READ messages CONSTANT)

public:
    explicit AiAgentService(QObject *parent = nullptr);

    bool connected() const;
    bool busy() const;
    QString connectionState() const;
    QString statusText() const;
    QString serverUrl() const;
    QString sessionId() const;
    AiMessageModel *messages();

    Q_INVOKABLE void connectToServer();
    Q_INVOKABLE void disconnectFromServer();
    Q_INVOKABLE void sendMessage(const QString &message);
    Q_INVOKABLE void stopGeneration();
    Q_INVOKABLE void clearConversation();
    Q_INVOKABLE void reloadConfiguration();

signals:
    void connectionChanged();
    void busyChanged();
    void statusTextChanged();
    void serverUrlChanged();
    void streamUpdated();
    void feedback(const QString &message, const QString &kind);

private:
    void loadConfiguration();
    QString configurationPath() const;
    void handleTextMessage(const QString &message);
    void setBusy(bool busy);
    void setConnectionState(const QString &state);
    void setStatusText(const QString &text);
    void sendJson(const QJsonObject &object);
    void resetStreamingRows();
    QString displayToolName(const QString &toolName) const;

    QWebSocket m_socket;
    AiMessageModel *m_messages = nullptr;
    QString m_serverUrl = QStringLiteral("ws://127.0.0.1:8765/ws/agent");
    QString m_sessionId;
    QString m_connectionState = QStringLiteral("disconnected");
    QString m_statusText = QStringLiteral("AI Agent 服务未连接");
    bool m_busy = false;
    int m_reasoningRow = -1;
    int m_answerRow = -1;
};
