#include "AiAgentService.h"

#include "AiMessageModel.h"
#include "SessionManager.h"

#include <QAbstractSocket>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHash>
#include <QJsonParseError>
#include <QUrl>
#include <QUuid>

AiAgentService::AiAgentService(QObject *parent)
    : QObject(parent),
      m_messages(new AiMessageModel(this)),
      m_sessionId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    loadConfiguration();

    connect(&m_socket, &QWebSocket::connected, this, [this]() {
        setConnectionState(QStringLiteral("connected"));
        setStatusText(QStringLiteral("AI Agent 已连接，等待任务"));
        emit feedback(QStringLiteral("AI Agent 服务连接成功。"), QStringLiteral("success"));

        QJsonObject hello;
        hello.insert(QStringLiteral("type"), QStringLiteral("hello"));
        hello.insert(QStringLiteral("session_id"), m_sessionId);
        sendJson(hello);
    });

    connect(&m_socket, &QWebSocket::disconnected, this, [this]() {
        setConnectionState(QStringLiteral("disconnected"));
        setBusy(false);
        setStatusText(QStringLiteral("AI Agent 服务已断开"));
        resetStreamingRows();
    });

    connect(&m_socket, &QWebSocket::textMessageReceived,
            this, &AiAgentService::handleTextMessage);

    connect(&m_socket, &QWebSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
        setConnectionState(QStringLiteral("error"));
        setBusy(false);
        const QString errorText = m_socket.errorString().trimmed();
        setStatusText(errorText.isEmpty()
                          ? QStringLiteral("AI Agent 连接失败")
                          : QStringLiteral("连接失败：%1").arg(errorText));
        emit feedback(QStringLiteral("无法连接 Agent 服务，请先启动 ai_agent/main.py。"),
                      QStringLiteral("error"));
    });
}

bool AiAgentService::connected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

bool AiAgentService::busy() const
{
    return m_busy;
}

QString AiAgentService::connectionState() const
{
    return m_connectionState;
}

QString AiAgentService::statusText() const
{
    return m_statusText;
}

QString AiAgentService::serverUrl() const
{
    return m_serverUrl;
}

QString AiAgentService::sessionId() const
{
    return m_sessionId;
}

AiMessageModel *AiAgentService::messages()
{
    return m_messages;
}

void AiAgentService::connectToServer()
{
    if (connected() || m_socket.state() == QAbstractSocket::ConnectingState) {
        return;
    }

    const QUrl url(m_serverUrl);
    if (!url.isValid() || (url.scheme() != QStringLiteral("ws")
                           && url.scheme() != QStringLiteral("wss"))) {
        setConnectionState(QStringLiteral("error"));
        setStatusText(QStringLiteral("WebSocket 地址无效"));
        emit feedback(QStringLiteral("Config/ai_agent.json 中的 serverUrl 无效。"),
                      QStringLiteral("error"));
        return;
    }

    setConnectionState(QStringLiteral("connecting"));
    setStatusText(QStringLiteral("正在连接 Python AI Agent…"));
    m_socket.open(url);
}

void AiAgentService::disconnectFromServer()
{
    if (m_socket.state() == QAbstractSocket::UnconnectedState) {
        return;
    }
    m_socket.close();
}

void AiAgentService::sendMessage(const QString &message)
{
    const QString normalized = message.trimmed();
    if (normalized.isEmpty() || m_busy) {
        return;
    }
    if (!connected()) {
        emit feedback(QStringLiteral("Agent 服务尚未连接，请先启动 ai_agent/main.py。"),
                      QStringLiteral("warning"));
        connectToServer();
        return;
    }

    SessionManager *session = SessionManager::instance();
    if (!session || !session->loggedIn()) {
        emit feedback(QStringLiteral("登录状态已失效，请重新登录。"), QStringLiteral("error"));
        return;
    }

    resetStreamingRows();
    m_messages->appendMessage(QStringLiteral("user"),
                              session->name().isEmpty() ? QStringLiteral("我") : session->name(),
                              normalized);

    QJsonObject user;
    user.insert(QStringLiteral("id"), session->userId());
    user.insert(QStringLiteral("account"), session->account());
    user.insert(QStringLiteral("name"), session->name());
    user.insert(QStringLiteral("role"), session->role());

    QJsonObject payload;
    payload.insert(QStringLiteral("type"), QStringLiteral("chat"));
    payload.insert(QStringLiteral("session_id"), m_sessionId);
    payload.insert(QStringLiteral("message"), normalized);
    payload.insert(QStringLiteral("user"), user);
    sendJson(payload);

    setBusy(true);
    setStatusText(QStringLiteral("Agent 正在理解任务…"));
    emit streamUpdated();
}

void AiAgentService::stopGeneration()
{
    if (!connected() || !m_busy) {
        return;
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("type"), QStringLiteral("cancel"));
    payload.insert(QStringLiteral("session_id"), m_sessionId);
    sendJson(payload);
    setStatusText(QStringLiteral("正在停止当前任务…"));
}

void AiAgentService::clearConversation()
{
    m_messages->clear();
    resetStreamingRows();

    if (connected()) {
        QJsonObject payload;
        payload.insert(QStringLiteral("type"), QStringLiteral("clear"));
        payload.insert(QStringLiteral("session_id"), m_sessionId);
        sendJson(payload);
    }

    setBusy(false);
    setStatusText(connected()
                      ? QStringLiteral("对话已清空，等待新任务")
                      : QStringLiteral("AI Agent 服务未连接"));
}

void AiAgentService::reloadConfiguration()
{
    loadConfiguration();
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        m_socket.abort();
    }
    connectToServer();
}

void AiAgentService::loadConfiguration()
{
    QFile file(configurationPath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return;
    }

    const QString configuredUrl = document.object()
                                      .value(QStringLiteral("serverUrl"))
                                      .toString()
                                      .trimmed();
    if (!configuredUrl.isEmpty() && configuredUrl != m_serverUrl) {
        m_serverUrl = configuredUrl;
        emit serverUrlChanged();
    }
}

QString AiAgentService::configurationPath() const
{
#ifdef LIBRAI_PROJECT_DIR
    const QString projectPath = QDir(QString::fromUtf8(LIBRAI_PROJECT_DIR))
                                    .filePath(QStringLiteral("Config/ai_agent.json"));
    if (QFile::exists(projectPath)) {
        return projectPath;
    }
#endif
    return QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("Config/ai_agent.json"));
}

void AiAgentService::handleTextMessage(const QString &message)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(message.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        emit feedback(QStringLiteral("AI Agent 返回了无法解析的数据。"), QStringLiteral("error"));
        return;
    }

    const QJsonObject object = document.object();
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("hello")) {
        const QString model = object.value(QStringLiteral("model")).toString();
        setStatusText(model.isEmpty()
                          ? QStringLiteral("AI Agent 已就绪")
                          : QStringLiteral("AI Agent 已就绪 · %1").arg(model));
        return;
    }

    if (type == QStringLiteral("status")) {
        const QString text = object.value(QStringLiteral("message")).toString();
        if (!text.isEmpty()) {
            setStatusText(text);
        }
        return;
    }

    if (type == QStringLiteral("plan")) {
        const QString content = object.value(QStringLiteral("content")).toString();
        if (!content.isEmpty()) {
            m_messages->appendMessage(QStringLiteral("reasoning"),
                                      QStringLiteral("任务规划"),
                                      content,
                                      QStringLiteral("done"));
            emit streamUpdated();
        }
        return;
    }

    if (type == QStringLiteral("reasoning_delta")) {
        const QString delta = object.value(QStringLiteral("content")).toString();
        if (m_reasoningRow < 0) {
            m_reasoningRow = m_messages->appendMessage(QStringLiteral("reasoning"),
                                                       QStringLiteral("模型思考过程"),
                                                       QString(),
                                                       QStringLiteral("streaming"));
        }
        m_messages->appendContent(m_reasoningRow, delta);
        setStatusText(QStringLiteral("Agent 正在思考和规划下一步…"));
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("tool_start")) {
        if (m_reasoningRow >= 0) {
            m_messages->setState(m_reasoningRow, QStringLiteral("done"));
        }
        const QString tool = object.value(QStringLiteral("tool")).toString();
        const QString arguments = object.value(QStringLiteral("arguments")).toString();
        m_messages->appendMessage(QStringLiteral("tool"),
                                  QStringLiteral("执行工具 · %1").arg(displayToolName(tool)),
                                  arguments.isEmpty() ? QStringLiteral("正在读取项目数据…") : arguments,
                                  QStringLiteral("streaming"));
        setStatusText(QStringLiteral("正在执行工具：%1").arg(displayToolName(tool)));
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("tool_result")) {
        const QString tool = object.value(QStringLiteral("tool")).toString();
        const QString summary = object.value(QStringLiteral("summary")).toString();
        m_messages->appendMessage(QStringLiteral("tool"),
                                  QStringLiteral("工具结果 · %1").arg(displayToolName(tool)),
                                  summary.isEmpty() ? QStringLiteral("工具执行完成。") : summary,
                                  QStringLiteral("done"));
        setStatusText(QStringLiteral("工具执行完成，正在整理答案…"));
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("answer_delta")) {
        const QString delta = object.value(QStringLiteral("content")).toString();
        if (m_reasoningRow >= 0) {
            m_messages->setState(m_reasoningRow, QStringLiteral("done"));
        }
        if (m_answerRow < 0) {
            m_answerRow = m_messages->appendMessage(QStringLiteral("assistant"),
                                                    QStringLiteral("LibrAI Agent"),
                                                    QString(),
                                                    QStringLiteral("streaming"));
        }
        m_messages->appendContent(m_answerRow, delta);
        setStatusText(QStringLiteral("Agent 正在生成最终回答…"));
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("done")) {
        if (m_reasoningRow >= 0) {
            m_messages->setState(m_reasoningRow, QStringLiteral("done"));
        }
        if (m_answerRow >= 0) {
            m_messages->setState(m_answerRow, QStringLiteral("done"));
        }
        setBusy(false);
        setStatusText(QStringLiteral("任务完成，等待新指令"));
        resetStreamingRows();
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("cancelled")) {
        if (m_answerRow >= 0) {
            m_messages->setState(m_answerRow, QStringLiteral("cancelled"));
        }
        if (m_reasoningRow >= 0) {
            m_messages->setState(m_reasoningRow, QStringLiteral("cancelled"));
        }
        m_messages->appendMessage(QStringLiteral("system"),
                                  QStringLiteral("任务已停止"),
                                  QStringLiteral("当前生成任务已由用户终止。"),
                                  QStringLiteral("done"));
        setBusy(false);
        setStatusText(QStringLiteral("任务已停止"));
        resetStreamingRows();
        emit streamUpdated();
        return;
    }

    if (type == QStringLiteral("error")) {
        const QString errorText = object.value(QStringLiteral("message")).toString();
        m_messages->appendMessage(QStringLiteral("error"),
                                  QStringLiteral("Agent 执行失败"),
                                  errorText.isEmpty() ? QStringLiteral("AI 服务发生未知错误。") : errorText,
                                  QStringLiteral("error"));
        setBusy(false);
        setStatusText(QStringLiteral("Agent 执行失败"));
        resetStreamingRows();
        emit feedback(errorText.isEmpty() ? QStringLiteral("AI Agent 执行失败。") : errorText,
                      QStringLiteral("error"));
        emit streamUpdated();
    }
}

void AiAgentService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void AiAgentService::setConnectionState(const QString &state)
{
    if (m_connectionState == state) {
        return;
    }
    m_connectionState = state;
    emit connectionChanged();
}

void AiAgentService::setStatusText(const QString &text)
{
    if (m_statusText == text) {
        return;
    }
    m_statusText = text;
    emit statusTextChanged();
}

void AiAgentService::sendJson(const QJsonObject &object)
{
    if (!connected()) {
        return;
    }
    m_socket.sendTextMessage(QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)));
}

void AiAgentService::resetStreamingRows()
{
    m_reasoningRow = -1;
    m_answerRow = -1;
}

QString AiAgentService::displayToolName(const QString &toolName) const
{
    static const QHash<QString, QString> names = {
        {QStringLiteral("search_books"), QStringLiteral("检索馆藏")},
        {QStringLiteral("get_book_detail"), QStringLiteral("读取图书详情")},
        {QStringLiteral("get_borrow_rules"), QStringLiteral("读取借阅规则")},
        {QStringLiteral("get_user_profile"), QStringLiteral("读取用户信息")},
        {QStringLiteral("get_user_borrows"), QStringLiteral("查询借阅记录")},
        {QStringLiteral("get_user_reservations"), QStringLiteral("查询预约记录")},
        {QStringLiteral("get_user_cart"), QStringLiteral("查询购物车")},
        {QStringLiteral("get_user_orders"), QStringLiteral("查询订单")},
        {QStringLiteral("add_book_to_cart"), QStringLiteral("加入购物车")},
        {QStringLiteral("request_borrow"), QStringLiteral("提交借阅申请")},
        {QStringLiteral("reserve_book"), QStringLiteral("提交图书预约")},
        {QStringLiteral("get_platform_overview"), QStringLiteral("读取平台概览")}
    };
    return names.value(toolName, toolName.isEmpty() ? QStringLiteral("未知工具") : toolName);
}
