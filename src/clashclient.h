#ifndef CLASHCLIENT_H
#define CLASHCLIENT_H

#include "connectionmodel.h"

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVector>
#include <QWebSocket>

#include <functional>

class QNetworkReply;

class ClashClient : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString apiUrl READ apiUrl WRITE setApiUrl NOTIFY apiUrlChanged)
    Q_PROPERTY(QString secret READ secret WRITE setSecret NOTIFY secretChanged)
    Q_PROPERTY(QString usageId READ usageId WRITE setUsageId NOTIFY usageIdChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(QString coreName READ coreName NOTIFY versionChanged)
    Q_PROPERTY(QString version READ version NOTIFY versionChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString actionError READ actionError NOTIFY actionErrorChanged)
    Q_PROPERTY(qreal uploadSpeed READ uploadSpeed NOTIFY speedsChanged)
    Q_PROPERTY(qreal downloadSpeed READ downloadSpeed NOTIFY speedsChanged)
    Q_PROPERTY(qint64 sessionUpload READ sessionUpload NOTIFY usageChanged)
    Q_PROPERTY(qint64 sessionDownload READ sessionDownload NOTIFY usageChanged)
    Q_PROPERTY(qint64 todayUpload READ todayUpload NOTIFY usageChanged)
    Q_PROPERTY(qint64 todayDownload READ todayDownload NOTIFY usageChanged)
    Q_PROPERTY(int connectionCount READ connectionCount NOTIFY connectionsChanged)
    Q_PROPERTY(ConnectionModel *connections READ connections CONSTANT)
    Q_PROPERTY(bool delayTesting READ delayTesting NOTIFY delayTestingChanged)
    Q_PROPERTY(QVariantList proxyGroups READ proxyGroups NOTIFY proxiesChanged)
    Q_PROPERTY(QVariantList trafficHistory READ trafficHistory NOTIFY trafficHistoryChanged)

public:
    explicit ClashClient(QObject *parent = nullptr);
    ~ClashClient() override;

    QString apiUrl() const;
    void setApiUrl(const QString &url);

    QString secret() const;
    void setSecret(const QString &secret);

    QString usageId() const;
    void setUsageId(const QString &id);

    bool active() const;
    void setActive(bool active);

    bool connected() const;
    QString coreName() const;
    QString version() const;
    QString lastError() const;
    QString actionError() const;

    qreal uploadSpeed() const;
    qreal downloadSpeed() const;

    qint64 sessionUpload() const;
    qint64 sessionDownload() const;
    qint64 todayUpload() const;
    qint64 todayDownload() const;

    int connectionCount() const;
    ConnectionModel *connections();
    bool delayTesting() const;
    QVariantList proxyGroups() const;
    QVariantList trafficHistory() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshProxies();
    Q_INVOKABLE void testGroupDelay(const QString &groupName);
    Q_INVOKABLE void selectProxy(const QString &groupName, const QString &proxyName);
    Q_INVOKABLE void closeConnection(const QString &id);
    Q_INVOKABLE void closeAllConnections();
    Q_INVOKABLE void resetTodayUsage();

signals:
    void apiUrlChanged();
    void secretChanged();
    void usageIdChanged();
    void activeChanged();
    void stateChanged();
    void versionChanged();
    void lastErrorChanged();
    void actionErrorChanged();
    void speedsChanged();
    void usageChanged();
    void connectionsChanged();
    void delayTestingChanged();
    void proxiesChanged();
    void trafficHistoryChanged();

private:
    struct Sample {
        qreal download = 0;
        qreal upload = 0;
    };

    void restartNetwork(bool resetStats = true);
    void openSocket();
    void scheduleReconnect();
    bool isConfigured() const;
    QUrl endpoint(const QString &path) const;
    QNetworkRequest makeRequest(const QString &path) const;
    void requestJson(const QString &path,
                     const std::function<void(const QJsonObject &)> &onSuccess,
                     const std::function<void(const QString &)> &onFailure);
    void requestJson(const QNetworkRequest &request,
                     const QString &label,
                     int timeoutMs,
                     const std::function<void(const QJsonObject &)> &onSuccess,
                     const std::function<void(const QString &)> &onFailure);
    void sendCommand(const QNetworkRequest &request,
                     const QString &method,
                     const QByteArray &body,
                     const std::function<void()> &onSuccess,
                     const std::function<void(const QString &)> &onFailure);

    void fetchConnections();
    void fetchProxies();
    void fetchVersion();
    void scheduleConnectionsRefresh();
    void scheduleProxiesRefresh();
    void applyGroupDelays(const QString &groupName, const QJsonObject &delays);

    void handleConnections(const QJsonObject &payload);
    void handleProxies(const QJsonObject &payload);
    void handleVersion(const QJsonObject &payload);
    void handleTrafficMessage(const QString &message);

    void appendSample();
    void setSpeeds(qreal download, qreal upload);
    void updateConnectedState();
    void noteSuccess();
    void setLastError(const QString &error);
    void setActionError(const QString &error);

    void loadUsage();
    void saveUsage();
    void addDailyUsage(qint64 upload, qint64 download);
    void syncUsageDate();

    QNetworkAccessManager m_network;
    QWebSocket m_socket;
    QTimer m_pollTimer;
    QTimer m_sampleTimer;
    QTimer m_versionTimer;
    QTimer m_reconnectTimer;
    QTimer m_socketTimer;
    QTimer m_saveTimer;

    QUrl m_apiUrl;
    QString m_secret;
    QString m_usageId;
    bool m_active = false;
    bool m_connected = false;
    bool m_isMihomo = false;
    QString m_version;
    QString m_lastError;
    QString m_actionError;

    qreal m_uploadSpeed = 0;
    qreal m_downloadSpeed = 0;
    qint64 m_sessionUpload = 0;
    qint64 m_sessionDownload = 0;
    qint64 m_todayUpload = 0;
    qint64 m_todayDownload = 0;
    QDate m_usageDate;

    int m_connectionCount = 0;
    ConnectionModel m_connections;
    bool m_delayTesting = false;
    QVariantList m_proxyGroups;
    QVector<Sample> m_history;

    bool m_connectionsInFlight = false;
    bool m_connectionsRefreshPending = false;
    bool m_proxiesInFlight = false;
    bool m_proxiesRefreshPending = false;
    bool m_versionInFlight = false;

    bool m_haveTotals = false;
    qint64 m_lastTotalUpload = 0;
    qint64 m_lastTotalDownload = 0;
    QDateTime m_lastConnectionsAt;
    QDateTime m_lastTrafficMessage;
    QDateTime m_lastSpeedUpdate;
    QDateTime m_lastSuccess;
    int m_reconnectDelay = 3000;

    bool m_usageDirty = false;
    quint64 m_generation = 0;
};

#endif
