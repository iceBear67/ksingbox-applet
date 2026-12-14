#ifndef CONNECTIONMODEL_H
#define CONNECTIONMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QString>
#include <QVector>

class ConnectionModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(QString sortMode READ sortMode WRITE setSortMode NOTIFY sortModeChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY totalCountChanged)

public:
    enum Roles {
        ConnectionIdRole = Qt::UserRole + 1,
        HostRole,
        PortRole,
        DestinationIpRole,
        NetworkRole,
        InboundTypeRole,
        ProcessRole,
        ChainsRole,
        RuleRole,
        UploadRole,
        DownloadRole,
        UploadSpeedRole,
        DownloadSpeedRole,
        StartMsRole,
    };

    struct Entry {
        QString id;
        QString host;
        QString port;
        QString destinationIp;
        QString network;
        QString inboundType;
        QString process;
        QString chains;
        QString rule;
        qint64 upload = 0;
        qint64 download = 0;
        qreal uploadSpeed = 0;
        qreal downloadSpeed = 0;
        qint64 startMs = 0;

        bool operator==(const Entry &other) const;
        bool operator!=(const Entry &other) const { return !(*this == other); }
    };

    explicit ConnectionModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString filterText() const;
    void setFilterText(const QString &text);

    QString sortMode() const;
    void setSortMode(const QString &mode);

    int count() const;
    int totalCount() const;

    void updateFromJson(const QJsonArray &connections, const QDateTime &timestamp);
    void clear();

signals:
    void filterTextChanged();
    void sortModeChanged();
    void countChanged();
    void totalCountChanged();

private:
    struct TrafficSnapshot {
        qint64 upload = 0;
        qint64 download = 0;
    };

    void rebuildVisible();
    bool matchesFilter(const Entry &entry, const QString &needle) const;

    QVector<Entry> m_allEntries;
    QVector<Entry> m_visibleEntries;
    QHash<QString, TrafficSnapshot> m_previousTraffic;
    QDateTime m_lastTimestamp;

    QString m_filterText;
    QString m_sortMode = QStringLiteral("newest");
};

#endif
