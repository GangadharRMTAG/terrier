#ifndef XRFOFFSETDATETIME_H
#define XRFOFFSETDATETIME_H

#include "Common_global.h"
#include <QDateTime>
#include <QTimeZone>
#include <QString>
#include <QJsonValue>
#include <QMetaType>
#include <QDataStream>
#include <QDebug>

class COMMON_EXPORT XrfOffsetDateTime {
public:
    XrfOffsetDateTime() : m_dateTime(QDateTime(QDate(), QTime(), Qt::OffsetFromUTC, 0)) {}

    explicit XrfOffsetDateTime(const QDateTime& dt) {
        // Fix 1 & 5: Fast-path optimization and absolute variant protection
        if (!dt.isValid()) {
            m_dateTime = QDateTime(QDate(), QTime(), Qt::OffsetFromUTC, 0);
        } else if (dt.timeSpec() == Qt::OffsetFromUTC) {
            m_dateTime = dt; // No math required!
        } else {
            m_dateTime = dt.toOffsetFromUtc(dt.offsetFromUtc());
        }
    }

    XrfOffsetDateTime(const QDate& date, const QTime& time, int offsetSeconds) {
        QDateTime dt(date, time, QTimeZone::fromSecondsAheadOfUtc(offsetSeconds));
        m_dateTime = dt.toOffsetFromUtc(offsetSeconds);
    }

    static XrfOffsetDateTime fromString(const QString& isoString, Qt::DateFormat format = Qt::ISODateWithMs) {
        return XrfOffsetDateTime(QDateTime::fromString(isoString, format));
    }

    // JSON Hooks
    QJsonValue toJson() const { return m_dateTime.isValid() ? QJsonValue(toString()) : QJsonValue(QJsonValue::Null); }
    static XrfOffsetDateTime fromJson(const QJsonValue& jsonValue) {
        return jsonValue.isString() ? fromString(jsonValue.toString()) : XrfOffsetDateTime(QDateTime());
    }

    // Core Interface
    bool isValid() const { return m_dateTime.isValid(); }
    QDateTime toQDateTime() const { return m_dateTime; }
    int offsetFromUtc() const { return m_dateTime.offsetFromUtc(); }
    Qt::TimeSpec timeSpec() const { return !offsetFromUtc() ? Qt::OffsetFromUTC : m_dateTime.timeSpec();  }
    QString toString(Qt::DateFormat format = Qt::ISODateWithMs) const {
        if (!m_dateTime.isValid()) return QString();

        QString result = m_dateTime.toString(format);
        if (result.endsWith(QLatin1Char('Z'))) {
            result.chop(1);
            result.append(QLatin1String("+00:00"));
        }
        return result;
    }
    // Safe Mutations
    XrfOffsetDateTime addDays(qint64 days) const { return XrfOffsetDateTime(m_dateTime.addDays(days)); }
    XrfOffsetDateTime addSecs(qint64 secs) const { return XrfOffsetDateTime(m_dateTime.addSecs(secs)); }
    XrfOffsetDateTime addMSecs(qint64 msecs) const { return XrfOffsetDateTime(m_dateTime.addMSecs(msecs)); }

    // Operators
    bool operator==(const XrfOffsetDateTime& other) const { return m_dateTime == other.m_dateTime; }
    bool operator!=(const XrfOffsetDateTime& other) const { return m_dateTime != other.m_dateTime; }
    bool operator<(const XrfOffsetDateTime& other) const { return m_dateTime < other.m_dateTime; }
    bool operator>(const XrfOffsetDateTime& other) const { return m_dateTime > other.m_dateTime; }

    // Binary Streaming Operators (Required for cross-thread Signals/Slots queued connections)
    friend QDataStream& operator<<(QDataStream& out, const XrfOffsetDateTime& obj) {
        out << obj.m_dateTime;
        return out;
    }
    friend QDataStream& operator>>(QDataStream& in, XrfOffsetDateTime& obj) {
        QDateTime dt; qint32 offset;
        in >> dt ;
        if (dt.isValid()) {
            obj.m_dateTime = dt;
        } else {
            obj.m_dateTime = QDateTime(QDate(), QTime(), Qt::OffsetFromUTC, 0);
        }
        return in;
    }

private:
    QDateTime m_dateTime;
    void fromQDateTime(const QDateTime& dt) {
        if (!dt.isValid()) {
            m_dateTime = QDateTime(QDate(), QTime(), QTimeZone::fromSecondsAheadOfUtc(0));
        } else {
            // Force strict retention of OffsetFromUTC layout via explicit QTimeZone definitions
            m_dateTime = dt.toTimeZone(QTimeZone::fromSecondsAheadOfUtc(dt.offsetFromUtc()));
        }
    }
};

// 1. Tell Qt's Meta Type Engine about the class structure at compile time
Q_DECLARE_METATYPE(XrfOffsetDateTime)

inline QDebug operator<<(QDebug debug, const XrfOffsetDateTime& dateTime) {
    QDebugStateSaver saver(debug);
    debug.nospace() << (dateTime.isValid() ? QString("XrfOffsetDateTime(%1)").arg(dateTime.toString()) : "XrfOffsetDateTime(Invalid)");
    return debug;
}

#endif // XRFOFFSETDATETIME_H