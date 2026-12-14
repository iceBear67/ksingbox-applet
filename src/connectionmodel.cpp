#include "connectionmodel.h"

#include <QFileInfo>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

namespace {
qint64 parseStartMs(const QJsonValue &value)
{
    if (value.isDouble()) {
        return static_cast<qint64>(value.toDouble());
    }
    const QString text = value.toString();
    if (text.isEmpty()) {
        return 0;
    }
    QDateTime dt = QDateTime::fromString(text, Qt::ISODateWithMs);
    if (!dt.isValid()) {
        dt = QDateTime::fromString(text, Qt::ISODate);
    }
    return dt.isValid() ? dt.toMSecsSinceEpoch() : 0;
}

QString formatChains(const QJsonArray &chains)
{
    QStringList parts;
    parts.reserve(chains.size());
    for (int i = chains.size() - 1; i >= 0; --i) {
        const QString item = chains.at(i).toString().trimmed();
        if (!item.isEmpty()) {
            parts.append(item);
        }
    }
    return parts.join(QStringLiteral(" \u2192 "));
}

QString formatRule(const QString &rule, const QString &payload)
{
    const QString cleanRule = rule.trimmed();
    const QString cleanPayload = payload.trimmed();
    if (cleanRule.isEmpty()) {
        return cleanPayload;
    }
    if (cleanPayload.isEmpty()) {
        return cleanRule;
    }
    return cleanRule + QStringLiteral(": ") + cleanPayload;
}
} // namespace

bool ConnectionModel::Entry::operator==(const Entry &other) const
{
    return id == other.id
        && host == other.host
        && port == other.port
        && destinationIp == other.destinationIp
        && network == other.network
        && inboundType == other.inboundType
        && process == other.process
        && chains == other.chains
        && rule == other.rule
        && upload == other.upload
        && download == other.download
        && uploadSpeed == other.uploadSpeed
        && downloadSpeed == other.downloadSpeed
        && startMs == other.startMs;
}

ConnectionModel::ConnectionModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ConnectionModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_visibleEntries.size();
}

QVariant ConnectionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleEntries.size()) {
        return {};
    }
    const Entry &entry = m_visibleEntries.at(index.row());
    switch (role) {
    case ConnectionIdRole:
        return entry.id;
    case HostRole:
        return entry.host;
    case PortRole:
        return entry.port;
    case DestinationIpRole:
        return entry.destinationIp;
    case NetworkRole:
        return entry.network;
    case InboundTypeRole:
        return entry.inboundType;
    case ProcessRole:
        return entry.process;
    case ChainsRole:
        return entry.chains;
    case RuleRole:
        return entry.rule;
    case UploadRole:
        return entry.upload;
    case DownloadRole:
        return entry.download;
    case UploadSpeedRole:
        return entry.uploadSpeed;
    case DownloadSpeedRole:
        return entry.downloadSpeed;
    case StartMsRole:
        return entry.startMs;
    default:
        return {};
    }
}

QHash<int, QByteArray> ConnectionModel::roleNames() const
{
    return {
        { ConnectionIdRole, QByteArrayLiteral("connectionId") },
        { HostRole, QByteArrayLiteral("host") },
        { PortRole, QByteArrayLiteral("port") },
        { DestinationIpRole, QByteArrayLiteral("destinationIp") },
        { NetworkRole, QByteArrayLiteral("network") },
        { InboundTypeRole, QByteArrayLiteral("inboundType") },
        { ProcessRole, QByteArrayLiteral("process") },
        { ChainsRole, QByteArrayLiteral("chains") },
        { RuleRole, QByteArrayLiteral("rule") },
        { UploadRole, QByteArrayLiteral("upload") },
        { DownloadRole, QByteArrayLiteral("download") },
        { UploadSpeedRole, QByteArrayLiteral("uploadSpeed") },
        { DownloadSpeedRole, QByteArrayLiteral("downloadSpeed") },
        { StartMsRole, QByteArrayLiteral("startMs") },
    };
}

QString ConnectionModel::filterText() const
{
    return m_filterText;
}

void ConnectionModel::setFilterText(const QString &text)
{
    if (text == m_filterText) {
        return;
    }
    m_filterText = text;
    emit filterTextChanged();
    rebuildVisible();
}

QString ConnectionModel::sortMode() const
{
    return m_sortMode;
}

void ConnectionModel::setSortMode(const QString &mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QLatin1String("newest")
        && normalized != QLatin1String("download")
        && normalized != QLatin1String("upload")
        && normalized != QLatin1String("speed")) {
        return;
    }
    if (normalized == m_sortMode) {
        return;
    }
    m_sortMode = normalized;
    emit sortModeChanged();
    rebuildVisible();
}

int ConnectionModel::count() const
{
    return m_visibleEntries.size();
}

int ConnectionModel::totalCount() const
{
    return m_allEntries.size();
}

void ConnectionModel::updateFromJson(const QJsonArray &connections, const QDateTime &timestamp)
{
    const qreal seconds = m_lastTimestamp.isValid()
        ? m_lastTimestamp.msecsTo(timestamp) / 1000.0
        : 0.0;
    const bool canComputeSpeed = seconds >= 0.25;

    QVector<Entry> nextEntries;
    nextEntries.reserve(connections.size());

    QHash<QString, TrafficSnapshot> nextTraffic;
    nextTraffic.reserve(connections.size());

    for (const QJsonValue &value : connections) {
        const QJsonObject obj = value.toObject();
        const QString id = obj.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) {
            continue;
        }
        const QJsonObject meta = obj.value(QStringLiteral("metadata")).toObject();

        Entry entry;
        entry.id = id;
        entry.destinationIp = meta.value(QStringLiteral("destinationIP")).toString().trimmed();
        entry.host = meta.value(QStringLiteral("host")).toString().trimmed();
        if (entry.host.isEmpty()) {
            entry.host = entry.destinationIp;
        }
        entry.port = meta.value(QStringLiteral("destinationPort")).toString().trimmed();
        entry.network = meta.value(QStringLiteral("network")).toString().trimmed().toUpper();
        entry.inboundType = meta.value(QStringLiteral("type")).toString().trimmed();
        entry.process = meta.value(QStringLiteral("process")).toString().trimmed();
        if (entry.process.isEmpty()) {
            const QString processPath = meta.value(QStringLiteral("processPath")).toString().trimmed();
            if (!processPath.isEmpty()) {
                entry.process = QFileInfo(processPath).fileName();
            }
        }
        entry.chains = formatChains(obj.value(QStringLiteral("chains")).toArray());
        entry.rule = formatRule(obj.value(QStringLiteral("rule")).toString(),
                                obj.value(QStringLiteral("rulePayload")).toString());
        entry.upload = static_cast<qint64>(obj.value(QStringLiteral("upload")).toDouble());
        entry.download = static_cast<qint64>(obj.value(QStringLiteral("download")).toDouble());
        entry.startMs = parseStartMs(obj.value(QStringLiteral("start")));

        if (canComputeSpeed) {
            const auto it = m_previousTraffic.constFind(id);
            if (it != m_previousTraffic.constEnd()) {
                const qint64 deltaUp = entry.upload - it->upload;
                const qint64 deltaDown = entry.download - it->download;
                if (deltaUp > 0) {
                    entry.uploadSpeed = static_cast<qreal>(deltaUp) / seconds;
                }
                if (deltaDown > 0) {
                    entry.downloadSpeed = static_cast<qreal>(deltaDown) / seconds;
                }
            }
        }

        nextTraffic.insert(id, TrafficSnapshot{ entry.upload, entry.download });
        nextEntries.append(entry);
    }

    const int oldTotal = m_allEntries.size();
    m_allEntries = std::move(nextEntries);
    m_previousTraffic = std::move(nextTraffic);
    m_lastTimestamp = timestamp;

    if (m_allEntries.size() != oldTotal) {
        emit totalCountChanged();
    }
    rebuildVisible();
}

void ConnectionModel::clear()
{
    const int oldTotal = m_allEntries.size();
    const int oldVisible = m_visibleEntries.size();

    m_allEntries.clear();
    m_previousTraffic.clear();
    m_lastTimestamp = QDateTime();

    if (oldVisible > 0) {
        beginRemoveRows(QModelIndex(), 0, oldVisible - 1);
        m_visibleEntries.clear();
        endRemoveRows();
        emit countChanged();
    }
    if (oldTotal != 0) {
        emit totalCountChanged();
    }
}

bool ConnectionModel::matchesFilter(const Entry &entry, const QString &needle) const
{
    if (needle.isEmpty()) {
        return true;
    }
    return entry.host.contains(needle, Qt::CaseInsensitive)
        || entry.destinationIp.contains(needle, Qt::CaseInsensitive)
        || entry.port.contains(needle, Qt::CaseInsensitive)
        || entry.process.contains(needle, Qt::CaseInsensitive)
        || entry.chains.contains(needle, Qt::CaseInsensitive)
        || entry.rule.contains(needle, Qt::CaseInsensitive)
        || entry.network.contains(needle, Qt::CaseInsensitive)
        || entry.inboundType.contains(needle, Qt::CaseInsensitive);
}

void ConnectionModel::rebuildVisible()
{
    const QString needle = m_filterText.trimmed();

    QVector<Entry> target;
    target.reserve(m_allEntries.size());
    for (const Entry &entry : m_allEntries) {
        if (matchesFilter(entry, needle)) {
            target.append(entry);
        }
    }

    const QString mode = m_sortMode;
    std::sort(target.begin(), target.end(), [&mode](const Entry &a, const Entry &b) {
        if (mode == QLatin1String("download")) {
            if (a.download != b.download) {
                return a.download > b.download;
            }
        } else if (mode == QLatin1String("upload")) {
            if (a.upload != b.upload) {
                return a.upload > b.upload;
            }
        } else if (mode == QLatin1String("speed")) {
            const qreal speedA = a.downloadSpeed + a.uploadSpeed;
            const qreal speedB = b.downloadSpeed + b.uploadSpeed;
            if (speedA != speedB) {
                return speedA > speedB;
            }
            const qint64 totalA = a.download + a.upload;
            const qint64 totalB = b.download + b.upload;
            if (totalA != totalB) {
                return totalA > totalB;
            }
        }
        if (a.startMs != b.startMs) {
            return a.startMs > b.startMs;
        }
        return a.id < b.id;
    });

    const int oldCount = m_visibleEntries.size();

    QSet<QString> targetIds;
    targetIds.reserve(target.size());
    for (const Entry &entry : target) {
        targetIds.insert(entry.id);
    }

    for (int i = m_visibleEntries.size() - 1; i >= 0; --i) {
        if (!targetIds.contains(m_visibleEntries.at(i).id)) {
            beginRemoveRows(QModelIndex(), i, i);
            m_visibleEntries.removeAt(i);
            endRemoveRows();
        }
    }

    for (int i = 0; i < target.size(); ++i) {
        const Entry &nextEntry = target.at(i);
        if (i < m_visibleEntries.size() && m_visibleEntries.at(i).id == nextEntry.id) {
            if (m_visibleEntries.at(i) != nextEntry) {
                m_visibleEntries[i] = nextEntry;
                const QModelIndex idx = index(i);
                emit dataChanged(idx, idx);
            }
            continue;
        }

        int existingIndex = -1;
        for (int j = i + 1; j < m_visibleEntries.size(); ++j) {
            if (m_visibleEntries.at(j).id == nextEntry.id) {
                existingIndex = j;
                break;
            }
        }

        if (existingIndex >= 0) {
            beginMoveRows(QModelIndex(), existingIndex, existingIndex, QModelIndex(), i);
            Entry moved = m_visibleEntries.takeAt(existingIndex);
            m_visibleEntries.insert(i, moved);
            endMoveRows();
            if (m_visibleEntries.at(i) != nextEntry) {
                m_visibleEntries[i] = nextEntry;
                const QModelIndex idx = index(i);
                emit dataChanged(idx, idx);
            }
        } else {
            beginInsertRows(QModelIndex(), i, i);
            m_visibleEntries.insert(i, nextEntry);
            endInsertRows();
        }
    }

    if (m_visibleEntries.size() != oldCount) {
        emit countChanged();
    }
}
