#include "clashclient.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QNetworkReply>
#include <QSettings>
#include <QTimer>

#include <algorithm>

namespace {
constexpr int kPollIntervalMs = 2000;
constexpr int kSampleIntervalMs = 1000;
constexpr int kDetailsIntervalMs = 15000;
constexpr int kVersionIntervalMs = 300000;
constexpr int kReconnectIntervalMs = 3000;
constexpr int kSaveIntervalMs = 30000;
constexpr int kRequestTimeoutMs = 5000;
constexpr int kHistoryLimit = 600;
constexpr int kWebSocketStaleMs = 2500;
constexpr int kHttpFreshMs = 15000;

QString replyError(QNetworkReply *reply)
{
    if (reply->property("ksTimeout").toBool()) {
        return QStringLiteral("Request timed out");
    }
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 401 || status == 403) {
        return QStringLiteral("Authentication failed");
    }
    if (status > 0) {
        return QStringLiteral("HTTP %1").arg(status);
    }
    return reply->errorString();
}

QString usageGroupName(const QString &usageId)
{
    QString safe = usageId;
    for (int i = 0; i < safe.size(); ++i) {
        const QChar c = safe.at(i);
        if (!c.isLetterOrNumber() && c != QLatin1Char('-') && c != QLatin1Char('_')) {
            safe[i] = QLatin1Char('_');
        }
    }
    return QStringLiteral("instance-") + safe;
}
} // namespace

ClashClient::ClashClient(QObject *parent)
    : QObject(parent)
{
    m_pollTimer.setInterval(kPollIntervalMs);
    m_pollTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_pollTimer, &QTimer::timeout, this, &ClashClient::fetchConnections);
    m_pollTimer.start();

    m_sampleTimer.setInterval(kSampleIntervalMs);
    m_sampleTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_sampleTimer, &QTimer::timeout, this, &ClashClient::appendSample);
    m_sampleTimer.start();

    m_detailsTimer.setInterval(kDetailsIntervalMs);
    connect(&m_detailsTimer, &QTimer::timeout, this, &ClashClient::fetchConfigs);

    m_versionTimer.setInterval(kVersionIntervalMs);
    connect(&m_versionTimer, &QTimer::timeout, this, &ClashClient::fetchVersion);
    m_versionTimer.start();

    m_reconnectTimer.setSingleShot(true);
    m_reconnectTimer.setInterval(kReconnectIntervalMs);
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this]() {
        if (isConfigured() && m_socket.state() == QAbstractSocket::UnconnectedState) {
            openSocket();
        }
    });

    m_saveTimer.setInterval(kSaveIntervalMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &ClashClient::saveUsage);
    m_saveTimer.start();

    connect(&m_socket, &QWebSocket::connected, this, [this]() {
        m_socketTimer.stop();
        m_reconnectDelay = kReconnectIntervalMs;
        noteSuccess();
        updateConnectedState();
    });
    connect(&m_socket, &QWebSocket::disconnected, this, [this]() {
        m_socketTimer.stop();
        scheduleReconnect();
        updateConnectedState();
    });
    connect(&m_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        m_socketTimer.stop();
        if (m_socket.state() != QAbstractSocket::ConnectedState) {
            setLastError(m_socket.errorString());
        }
        scheduleReconnect();
        updateConnectedState();
    });
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &ClashClient::handleTrafficMessage);

    m_socketTimer.setSingleShot(true);
    m_socketTimer.setInterval(8000);
    connect(&m_socketTimer, &QTimer::timeout, this, [this]() {
        if (m_socket.state() == QAbstractSocket::ConnectingState) {
            m_socket.abort();
            scheduleReconnect();
            updateConnectedState();
        }
    });
}

ClashClient::~ClashClient()
{
    saveUsage();
    m_socket.abort();
}

QString ClashClient::apiUrl() const
{
    return m_apiUrl.toString();
}

void ClashClient::setApiUrl(const QString &url)
{
    QString text = url.trimmed();
    QUrl normalized;
    if (!text.isEmpty()) {
        QUrl parsed(text, QUrl::TolerantMode);
        const QString scheme = parsed.scheme().toLower();
        if (scheme == QLatin1String("ws")) {
            parsed.setScheme(QStringLiteral("http"));
            normalized = parsed;
        } else if (scheme == QLatin1String("wss")) {
            parsed.setScheme(QStringLiteral("https"));
            normalized = parsed;
        } else if (scheme == QLatin1String("http") || scheme == QLatin1String("https")) {
            normalized = parsed;
        } else {
            normalized = QUrl(QStringLiteral("http://") + text, QUrl::TolerantMode);
        }
        normalized.setQuery(QString());
        while (normalized.path().endsWith(QLatin1Char('/'))) {
            QString path = normalized.path();
            path.chop(1);
            normalized.setPath(path);
        }
    }

    if (normalized == m_apiUrl) {
        return;
    }
    m_apiUrl = normalized;
    emit apiUrlChanged();
    restartNetwork();
}

QString ClashClient::secret() const
{
    return m_secret;
}

void ClashClient::setSecret(const QString &secret)
{
    const QString trimmed = secret.trimmed();
    if (trimmed == m_secret) {
        return;
    }
    m_secret = trimmed;
    emit secretChanged();
    restartNetwork(false);
}

QString ClashClient::usageId() const
{
    return m_usageId;
}

void ClashClient::setUsageId(const QString &id)
{
    if (id == m_usageId) {
        return;
    }
    m_usageId = id;
    emit usageIdChanged();
    loadUsage();
}

bool ClashClient::active() const
{
    return m_active;
}

void ClashClient::setActive(bool active)
{
    if (active == m_active) {
        return;
    }
    m_active = active;
    emit activeChanged();
    if (active) {
        m_detailsTimer.start();
        setActionError(QString());
        fetchConfigs();
        fetchProxies();
        fetchVersion();
    } else {
        m_detailsTimer.stop();
    }
}

bool ClashClient::connected() const
{
    return m_connected;
}

QString ClashClient::coreName() const
{
    return m_isMihomo ? QStringLiteral("mihomo") : QStringLiteral("clash");
}

QString ClashClient::version() const
{
    return m_version;
}

QString ClashClient::mode() const
{
    return m_mode;
}

bool ClashClient::modeChanging() const
{
    return m_modeChanging;
}

void ClashClient::setMode(const QString &mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("rule")
        && normalized != QLatin1String("global")
        && normalized != QLatin1String("direct")) {
        return;
    }
    if (normalized == m_mode || m_modeChanging) {
        return;
    }

    const QString previous = m_mode;
    m_mode = normalized;
    emit modeChanged();
    m_modeChanging = true;
    emit modeChangingChanged();
    setActionError(QString());

    QJsonObject body;
    body.insert(QStringLiteral("mode"), normalized);
    sendCommand(makeRequest(QStringLiteral("/configs")),
                QStringLiteral("PATCH"),
                QJsonDocument(body).toJson(QJsonDocument::Compact),
                [this]() {
                    m_modeChanging = false;
                    m_modeAppliedAt = QDateTime::currentDateTime();
                    emit modeChangingChanged();
                    QTimer::singleShot(400, this, &ClashClient::fetchConfigs);
                },
                [this, normalized, previous](const QString &error) {
                    if (m_mode == normalized) {
                        m_mode = previous;
                        emit modeChanged();
                    }
                    m_modeChanging = false;
                    emit modeChangingChanged();
                    setActionError(QStringLiteral("Switching mode failed: %1").arg(error));
                    fetchConfigs();
                });
}

QString ClashClient::lastError() const
{
    return m_lastError;
}

QString ClashClient::actionError() const
{
    return m_actionError;
}

qreal ClashClient::uploadSpeed() const
{
    return m_uploadSpeed;
}

qreal ClashClient::downloadSpeed() const
{
    return m_downloadSpeed;
}

qint64 ClashClient::sessionUpload() const
{
    return m_sessionUpload;
}

qint64 ClashClient::sessionDownload() const
{
    return m_sessionDownload;
}

qint64 ClashClient::todayUpload() const
{
    return m_todayUpload;
}

qint64 ClashClient::todayDownload() const
{
    return m_todayDownload;
}

int ClashClient::connectionCount() const
{
    return m_connectionCount;
}

QVariantList ClashClient::proxyGroups() const
{
    return m_proxyGroups;
}

QVariantList ClashClient::trafficHistory() const
{
    QVariantList list;
    list.reserve(m_history.size());
    for (const Sample &sample : m_history) {
        QVariantMap point;
        point.insert(QStringLiteral("down"), sample.download);
        point.insert(QStringLiteral("up"), sample.upload);
        list.append(point);
    }
    return list;
}

void ClashClient::refresh()
{
    if (!isConfigured()) {
        setLastError(QStringLiteral("No API address configured"));
        return;
    }
    if (m_socket.state() == QAbstractSocket::UnconnectedState) {
        openSocket();
    }
    setActionError(QString());
    fetchConnections();
    fetchConfigs();
    fetchProxies();
    fetchVersion();
}

void ClashClient::refreshProxies()
{
    fetchProxies();
}

void ClashClient::selectProxy(const QString &groupName, const QString &proxyName)
{
    if (!isConfigured() || groupName.isEmpty() || proxyName.isEmpty()) {
        return;
    }

    const QVariantList previousGroups = m_proxyGroups;
    QVariantList groups = m_proxyGroups;
    bool changed = false;
    for (int i = 0; i < groups.size(); ++i) {
        QVariantMap group = groups.at(i).toMap();
        if (group.value(QStringLiteral("name")).toString() != groupName) {
            continue;
        }
        group.insert(QStringLiteral("now"), proxyName);
        QVariantList nodes = group.value(QStringLiteral("nodes")).toList();
        for (int j = 0; j < nodes.size(); ++j) {
            QVariantMap node = nodes.at(j).toMap();
            node.insert(QStringLiteral("selected"),
                        node.value(QStringLiteral("name")).toString() == proxyName);
            nodes[j] = node;
        }
        group.insert(QStringLiteral("nodes"), nodes);
        groups[i] = group;
        changed = true;
        break;
    }
    if (changed) {
        m_proxyGroups = groups;
        emit proxiesChanged();
    }
    setActionError(QString());

    QUrl base = endpoint(QString());
    QString command = base.toString(QUrl::FullyEncoded)
        + QStringLiteral("/proxies/")
        + QString::fromLatin1(QUrl::toPercentEncoding(groupName));

    QNetworkRequest request((QUrl(command)));
    if (!m_secret.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + m_secret.toUtf8());
    }
    QJsonObject body;
    body.insert(QStringLiteral("name"), proxyName);
    sendCommand(request,
                QStringLiteral("PUT"),
                QJsonDocument(body).toJson(QJsonDocument::Compact),
                [this]() {
                    QTimer::singleShot(600, this, [this]() {
                        if (m_active) {
                            fetchProxies();
                        }
                    });
                },
                [this, previousGroups](const QString &error) {
                    m_proxyGroups = previousGroups;
                    emit proxiesChanged();
                    setActionError(QStringLiteral("Selecting proxy failed: %1").arg(error));
                    if (m_active) {
                        fetchProxies();
                    }
                });
}

void ClashClient::resetTodayUsage()
{
    m_todayUpload = 0;
    m_todayDownload = 0;
    m_usageDate = QDate::currentDate();
    m_usageDirty = true;
    saveUsage();
    emit usageChanged();
}

void ClashClient::restartNetwork(bool resetStats)
{
    ++m_generation;
    m_reconnectTimer.stop();
    m_socketTimer.stop();
    m_socket.abort();
    m_reconnectTimer.stop();

    m_lastSuccess = QDateTime();
    m_lastTrafficMessage = QDateTime();
    m_lastConnectionsAt = QDateTime();
    m_reconnectDelay = kReconnectIntervalMs;
    m_connectionsInFlight = false;
    m_configsInFlight = false;
    m_proxiesInFlight = false;
    m_versionInFlight = false;
    m_modeChanging = false;
    m_modeAppliedAt = QDateTime();
    emit modeChangingChanged();
    setActionError(QString());

    if (resetStats) {
        m_haveTotals = false;
        m_lastTotalUpload = 0;
        m_lastTotalDownload = 0;

        m_sessionUpload = 0;
        m_sessionDownload = 0;
        emit usageChanged();

        setSpeeds(0, 0);

        m_version.clear();
        m_isMihomo = false;
        emit versionChanged();

        m_mode.clear();
        emit modeChanged();

        if (m_connectionCount != 0) {
            m_connectionCount = 0;
            emit connectionsChanged();
        }
        if (!m_proxyGroups.isEmpty()) {
            m_proxyGroups.clear();
            emit proxiesChanged();
        }
        if (!m_history.isEmpty()) {
            m_history.clear();
            emit trafficHistoryChanged();
        }
    }

    setLastError(QString());
    updateConnectedState();

    if (!isConfigured()) {
        if (m_apiUrl.toString().isEmpty()) {
            setLastError(QStringLiteral("No API address configured"));
        }
        return;
    }

    openSocket();
    fetchConnections();
    fetchConfigs();
    fetchVersion();
    if (m_active) {
        fetchProxies();
    }
}

void ClashClient::openSocket()
{
    m_reconnectTimer.stop();
    if (!isConfigured() || m_socket.state() != QAbstractSocket::UnconnectedState) {
        return;
    }

    QUrl url = endpoint(QStringLiteral("/traffic"));
    url.setScheme(m_apiUrl.scheme() == QLatin1String("https") ? QStringLiteral("wss")
                                                                : QStringLiteral("ws"));
    QNetworkRequest request(url);
    if (!m_secret.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + m_secret.toUtf8());
    }
    m_socket.open(request);
    m_socketTimer.start();
}

void ClashClient::scheduleReconnect()
{
    if (!isConfigured() || m_reconnectTimer.isActive()) {
        return;
    }
    m_reconnectTimer.setInterval(m_reconnectDelay);
    m_reconnectDelay = qMin(30000, m_reconnectDelay * 2);
    m_reconnectTimer.start();
}

bool ClashClient::isConfigured() const
{
    return m_apiUrl.isValid()
        && !m_apiUrl.host().isEmpty()
        && (m_apiUrl.scheme() == QLatin1String("http")
            || m_apiUrl.scheme() == QLatin1String("https"));
}

QUrl ClashClient::endpoint(const QString &path) const
{
    QUrl url = m_apiUrl;
    QString basePath = url.path();
    while (basePath.endsWith(QLatin1Char('/'))) {
        basePath.chop(1);
    }
    url.setPath(basePath + path);
    url.setQuery(QString());
    return url;
}

QNetworkRequest ClashClient::makeRequest(const QString &path) const
{
    QNetworkRequest request(endpoint(path));
    request.setRawHeader("Accept", "application/json");
    if (!m_secret.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + m_secret.toUtf8());
    }
    return request;
}

void ClashClient::requestJson(const QString &path,
                              const std::function<void(const QJsonObject &)> &onSuccess,
                              const std::function<void(const QString &)> &onFailure)
{
    if (!isConfigured()) {
        return;
    }

    const quint64 generation = m_generation;
    QNetworkReply *reply = m_network.get(makeRequest(path));

    QTimer *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, [reply]() {
        if (reply->isRunning()) {
            reply->setProperty("ksTimeout", true);
            reply->abort();
        }
    });
    timeout->start(kRequestTimeoutMs);

    connect(reply, &QNetworkReply::finished, this, [this, reply, generation, path, onSuccess, onFailure]() {
        const QNetworkReply::NetworkError error = reply->error();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString message = replyError(reply);
        QByteArray data;
        if (error == QNetworkReply::NoError) {
            data = reply->readAll();
        }
        reply->deleteLater();

        if (generation != m_generation) {
            return;
        }
        if (error != QNetworkReply::NoError) {
            if (onFailure) {
                onFailure(message);
            }
            return;
        }
        if (status < 200 || status >= 300) {
            if (onFailure) {
                onFailure(message);
            }
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            if (onFailure) {
                onFailure(QStringLiteral("Invalid response from %1").arg(path));
            }
            return;
        }
        noteSuccess();
        if (onSuccess) {
            onSuccess(document.object());
        }
    });
}

void ClashClient::sendCommand(const QNetworkRequest &request,
                              const QString &method,
                              const QByteArray &body,
                              const std::function<void()> &onSuccess,
                              const std::function<void(const QString &)> &onFailure)
{
    if (!isConfigured()) {
        return;
    }

    const quint64 generation = m_generation;
    QNetworkRequest networkRequest = request;
    networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QNetworkReply *reply = m_network.sendCustomRequest(networkRequest, method.toUtf8(), body);

    QTimer *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, [reply]() {
        if (reply->isRunning()) {
            reply->setProperty("ksTimeout", true);
            reply->abort();
        }
    });
    timeout->start(kRequestTimeoutMs);

    connect(reply, &QNetworkReply::finished, this, [this, reply, generation, onSuccess, onFailure]() {
        const QNetworkReply::NetworkError error = reply->error();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString message = replyError(reply);
        reply->deleteLater();

        if (generation != m_generation) {
            return;
        }
        if (error != QNetworkReply::NoError || status < 200 || status >= 300) {
            if (onFailure) {
                onFailure(message);
            }
            return;
        }
        noteSuccess();
        if (onSuccess) {
            onSuccess();
        }
    });
}

void ClashClient::fetchConnections()
{
    if (!isConfigured() || m_connectionsInFlight) {
        return;
    }
    m_connectionsInFlight = true;
    requestJson(QStringLiteral("/connections"),
                [this](const QJsonObject &payload) {
                    m_connectionsInFlight = false;
                    handleConnections(payload);
                },
                [this](const QString &error) {
                    m_connectionsInFlight = false;
                    setLastError(error);
                });
}

void ClashClient::fetchConfigs()
{
    if (!isConfigured() || m_configsInFlight) {
        return;
    }
    m_configsInFlight = true;
    requestJson(QStringLiteral("/configs"),
                [this](const QJsonObject &payload) {
                    m_configsInFlight = false;
                    handleConfigs(payload);
                },
                [this](const QString &error) {
                    m_configsInFlight = false;
                    setLastError(error);
                });
}

void ClashClient::fetchProxies()
{
    if (!isConfigured() || m_proxiesInFlight) {
        return;
    }
    m_proxiesInFlight = true;
    requestJson(QStringLiteral("/proxies"),
                [this](const QJsonObject &payload) {
                    m_proxiesInFlight = false;
                    handleProxies(payload);
                },
                [this](const QString &error) {
                    m_proxiesInFlight = false;
                    setLastError(error);
                });
}

void ClashClient::fetchVersion()
{
    if (!isConfigured() || m_versionInFlight) {
        return;
    }
    m_versionInFlight = true;
    requestJson(QStringLiteral("/version"),
                [this](const QJsonObject &payload) {
                    m_versionInFlight = false;
                    handleVersion(payload);
                },
                [this](const QString &error) {
                    m_versionInFlight = false;
                    setLastError(error);
                });
}

void ClashClient::handleConnections(const QJsonObject &payload)
{
    const QDateTime now = QDateTime::currentDateTime();
    const int count = payload.value(QStringLiteral("connections")).toArray().size();
    if (count != m_connectionCount) {
        m_connectionCount = count;
        emit connectionsChanged();
    }

    const qint64 totalUpload = static_cast<qint64>(payload.value(QStringLiteral("uploadTotal")).toDouble());
    const qint64 totalDownload = static_cast<qint64>(payload.value(QStringLiteral("downloadTotal")).toDouble());

    if (!m_haveTotals) {
        m_lastTotalUpload = totalUpload;
        m_lastTotalDownload = totalDownload;
        m_lastConnectionsAt = now;
        m_haveTotals = true;
        return;
    }

    const qint64 deltaUpload = totalUpload - m_lastTotalUpload;
    const qint64 deltaDownload = totalDownload - m_lastTotalDownload;

    if (deltaUpload >= 0 && deltaDownload >= 0 && (deltaUpload > 0 || deltaDownload > 0)) {
        m_sessionUpload += deltaUpload;
        m_sessionDownload += deltaDownload;
        addDailyUsage(deltaUpload, deltaDownload);
        emit usageChanged();

        const qreal seconds = m_lastConnectionsAt.isValid()
            ? m_lastConnectionsAt.msecsTo(now) / 1000.0
            : 0;
        const bool websocketFresh = m_lastTrafficMessage.isValid()
            && m_lastTrafficMessage.msecsTo(now) < kWebSocketStaleMs;
        if (!websocketFresh && seconds >= 0.25) {
            setSpeeds(static_cast<qreal>(deltaDownload) / seconds,
                      static_cast<qreal>(deltaUpload) / seconds);
        }
    }

    m_lastTotalUpload = totalUpload;
    m_lastTotalDownload = totalDownload;
    m_lastConnectionsAt = now;
}

void ClashClient::handleConfigs(const QJsonObject &payload)
{
    if (m_modeChanging) {
        return;
    }
    const QString mode = payload.value(QStringLiteral("mode")).toString();
    if (mode != m_mode
        && m_modeAppliedAt.isValid()
        && m_modeAppliedAt.msecsTo(QDateTime::currentDateTime()) < 3000) {
        return;
    }
    if (mode != QLatin1String("rule")
        && mode != QLatin1String("global")
        && mode != QLatin1String("direct")) {
        return;
    }
    if (mode != m_mode) {
        m_mode = mode;
        emit modeChanged();
    }
}

void ClashClient::handleProxies(const QJsonObject &payload)
{
    const QJsonObject proxies = payload.value(QStringLiteral("proxies")).toObject();
    const QStringList supported = {
        QStringLiteral("Selector"),
        QStringLiteral("URLTest"),
        QStringLiteral("Fallback"),
        QStringLiteral("LoadBalance"),
        QStringLiteral("Relay"),
    };

    QStringList groupNames;
    for (auto it = proxies.constBegin(); it != proxies.constEnd(); ++it) {
        const QJsonObject proxy = it.value().toObject();
        if (!proxy.contains(QStringLiteral("all"))) {
            continue;
        }
        if (!supported.contains(proxy.value(QStringLiteral("type")).toString())) {
            continue;
        }
        groupNames.append(it.key());
    }
    groupNames.sort();
    if (groupNames.contains(QStringLiteral("GLOBAL"))) {
        groupNames.removeAll(QStringLiteral("GLOBAL"));
        groupNames.append(QStringLiteral("GLOBAL"));
    }

    QVariantList groups;
    groups.reserve(groupNames.size());
    for (const QString &groupName : groupNames) {
        const QJsonObject groupObject = proxies.value(groupName).toObject();
        const QString now = groupObject.value(QStringLiteral("now")).toString();
        const QJsonArray all = groupObject.value(QStringLiteral("all")).toArray();

        QVariantList nodes;
        nodes.reserve(all.size());
        for (const QJsonValue &nodeValue : all) {
            const QString nodeName = nodeValue.toString();
            const QJsonObject nodeObject = proxies.value(nodeName).toObject();
            qint64 delay = 0;
            const QJsonArray history = nodeObject.value(QStringLiteral("history")).toArray();
            if (!history.isEmpty()) {
                delay = history.last().toObject().value(QStringLiteral("delay")).toVariant().toLongLong();
            }
            QVariantMap node;
            node.insert(QStringLiteral("name"), nodeName);
            node.insert(QStringLiteral("type"), nodeObject.value(QStringLiteral("type")).toString());
            node.insert(QStringLiteral("delay"), delay);
            node.insert(QStringLiteral("selected"), !now.isEmpty() && nodeName == now);
            nodes.append(node);
        }

        QVariantMap group;
        group.insert(QStringLiteral("name"), groupName);
        group.insert(QStringLiteral("type"), groupObject.value(QStringLiteral("type")).toString());
        group.insert(QStringLiteral("now"), now);
        group.insert(QStringLiteral("nodes"), nodes);
        groups.append(group);
    }

    if (groups == m_proxyGroups) {
        return;
    }
    m_proxyGroups = groups;
    emit proxiesChanged();
}

void ClashClient::handleVersion(const QJsonObject &payload)
{
    const QString version = payload.value(QStringLiteral("version")).toString();
    const bool isMihomo = payload.value(QStringLiteral("meta")).toBool(false);
    if (version == m_version && isMihomo == m_isMihomo) {
        return;
    }
    m_version = version;
    m_isMihomo = isMihomo;
    emit versionChanged();
}

void ClashClient::handleTrafficMessage(const QString &message)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(message.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return;
    }
    const QJsonObject payload = document.object();
    const QJsonValue upValue = payload.value(QStringLiteral("up"));
    const QJsonValue downValue = payload.value(QStringLiteral("down"));
    if (!upValue.isDouble() || !downValue.isDouble()) {
        return;
    }
    const qreal up = upValue.toDouble();
    const qreal down = downValue.toDouble();
    if (up < 0 || down < 0) {
        return;
    }

    m_lastTrafficMessage = QDateTime::currentDateTime();
    setSpeeds(down, up);
    noteSuccess();
}

void ClashClient::appendSample()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (!m_lastSpeedUpdate.isValid() || m_lastSpeedUpdate.msecsTo(now) > kWebSocketStaleMs) {
        setSpeeds(0, 0);
    }

    syncUsageDate();

    Sample sample;
    sample.download = m_downloadSpeed;
    sample.upload = m_uploadSpeed;
    m_history.append(sample);
    if (m_history.size() > kHistoryLimit) {
        m_history.remove(0, m_history.size() - kHistoryLimit);
    }
    emit trafficHistoryChanged();

    updateConnectedState();
}

void ClashClient::setSpeeds(qreal download, qreal upload)
{
    m_lastSpeedUpdate = QDateTime::currentDateTime();
    if (m_downloadSpeed == download && m_uploadSpeed == upload) {
        return;
    }
    m_downloadSpeed = download;
    m_uploadSpeed = upload;
    emit speedsChanged();
}

void ClashClient::updateConnectedState()
{
    const QDateTime now = QDateTime::currentDateTime();
    const bool socketConnected = m_socket.state() == QAbstractSocket::ConnectedState;
    const bool httpFresh = m_lastSuccess.isValid()
        && m_lastSuccess.msecsTo(now) < kHttpFreshMs;
    const bool online = isConfigured() && (socketConnected || httpFresh);
    if (online != m_connected) {
        m_connected = online;
        emit stateChanged();
        if (online && m_active) {
            fetchProxies();
            fetchConfigs();
        }
        if (!online && m_connectionCount != 0) {
            m_connectionCount = 0;
            emit connectionsChanged();
        }
    }
}

void ClashClient::noteSuccess()
{
    m_lastSuccess = QDateTime::currentDateTime();
    setLastError(QString());
    updateConnectedState();
}

void ClashClient::setLastError(const QString &error)
{
    if (error == m_lastError) {
        return;
    }
    m_lastError = error;
    emit lastErrorChanged();
}

void ClashClient::setActionError(const QString &error)
{
    if (error == m_actionError) {
        return;
    }
    m_actionError = error;
    emit actionErrorChanged();
}

void ClashClient::loadUsage()
{
    m_todayUpload = 0;
    m_todayDownload = 0;
    m_usageDate = QDate::currentDate();
    m_usageDirty = false;

    if (!m_usageId.isEmpty()) {
        QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                           QStringLiteral("ksingbox"), QStringLiteral("usage"));
        settings.beginGroup(usageGroupName(m_usageId));
        const QDate savedDate = QDate::fromString(settings.value(QStringLiteral("date")).toString(),
                                                  Qt::ISODate);
        if (savedDate == m_usageDate) {
            m_todayUpload = settings.value(QStringLiteral("upload"), 0).toLongLong();
            m_todayDownload = settings.value(QStringLiteral("download"), 0).toLongLong();
        }
    }

    emit usageChanged();
}

void ClashClient::saveUsage()
{
    syncUsageDate();
    if (!m_usageDirty || m_usageId.isEmpty()) {
        return;
    }
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("ksingbox"), QStringLiteral("usage"));
    settings.beginGroup(usageGroupName(m_usageId));
    settings.setValue(QStringLiteral("date"), m_usageDate.toString(Qt::ISODate));
    settings.setValue(QStringLiteral("upload"), m_todayUpload);
    settings.setValue(QStringLiteral("download"), m_todayDownload);
    settings.endGroup();
    settings.sync();
    m_usageDirty = false;
}

void ClashClient::syncUsageDate()
{
    const QDate today = QDate::currentDate();
    if (today == m_usageDate) {
        return;
    }
    m_usageDate = today;
    m_todayUpload = 0;
    m_todayDownload = 0;
    m_usageDirty = true;
    emit usageChanged();
}

void ClashClient::addDailyUsage(qint64 upload, qint64 download)
{
    syncUsageDate();
    m_todayUpload += upload;
    m_todayDownload += download;
    m_usageDirty = true;
}
