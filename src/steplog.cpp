/*
 * Steps: a step counter for Sailfish OS.
 * Copyright (C) 2027 moWerk
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#include "steplog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

StepLog::StepLog(QObject *parent) : QObject(parent)
{
}

// Where sensorlogd writes, resolved as its common.cpp does
QString StepLog::logDir() const
{
    QSettings settings("asteroid", "sensorlogd");
    return settings.value("loggerRootPath",
                          QStandardPaths::writableLocation(QStandardPaths::HomeLocation)
                              + "/.asteroid-sensorlogd/").toString() + "stepCounter/";
}

void StepLog::refresh()
{
    QDir dir(logDir());
    const QFileInfoList files = dir.entryInfoList(QStringList("*.log"), QDir::Files);
    QMap<QDate, Day> days;
    for (const QFileInfo &info : files) {
        const QDate date = QDate::fromString(info.completeBaseName(), "yyyy-MM-dd");
        if (!date.isValid())
            continue;
        auto cached = m_days.constFind(date);
        if (cached != m_days.constEnd() && cached->size == info.size()
                && cached->modified == info.lastModified()) {
            days.insert(date, *cached);
            continue;
        }
        Day day;
        day.modified = info.lastModified();
        day.size = info.size();
        day.total = 0;
        QFile file(info.filePath());
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                // skips empty and half-written lines
                const QStringList parts = in.readLine().split(':');
                if (parts.size() != 2)
                    continue;
                bool okTime, okSteps;
                const qint64 time = parts[0].toLongLong(&okTime);
                const int steps = parts[1].toInt(&okSteps);
                if (okTime && okSteps)
                    day.records.append(qMakePair(time, steps));
            }
        }
        // a day's total is its last record
        if (!day.records.isEmpty())
            day.total = day.records.last().second;
        days.insert(date, day);
    }
    m_days = days;
}

QDate StepLog::periodStart(const QString &period, const QDate &d) const
{
    if (period == "week") {
        const int first = QLocale().firstDayOfWeek();
        return d.addDays(-((d.dayOfWeek() - first + 7) % 7));
    }
    if (period == "month")
        return QDate(d.year(), d.month(), 1);
    if (period == "year")
        return QDate(d.year(), 1, 1);
    return d;
}

QDate StepLog::periodEnd(const QString &period, const QDate &start) const
{
    if (period == "week")
        return start.addDays(6);
    if (period == "month")
        return start.addMonths(1).addDays(-1);
    if (period == "year")
        return start.addYears(1).addDays(-1);
    return start;
}

QVariantList StepLog::periods(const QString &period, const QString &from,
                              const QString &to, int todayLive)
{
    refresh();
    const QDate today = QDate::currentDate();
    const QDate rangeFrom = QDate::fromString(from, Qt::ISODate);
    const QDate rangeTo = QDate::fromString(to, Qt::ISODate);

    QMap<QDate, int> sums;
    for (auto it = m_days.constBegin(); it != m_days.constEnd(); ++it) {
        if (it.key() == today)
            continue;
        sums[periodStart(period, it.key())] += it->total;
    }
    const QDate current = periodStart(period, today);
    sums[current] += todayLive;

    QVariantList result;
    for (auto it = sums.constEnd(); it != sums.constBegin();) {
        --it;
        const QDate start = it.key();
        const QDate end = periodEnd(period, start);
        if ((rangeFrom.isValid() && end < rangeFrom) || (rangeTo.isValid() && start > rangeTo))
            continue;
        if (it.value() <= 0 && start != current)
            continue;
        QVariantMap e = entry(period, start);
        e["total"] = it.value();
        result.append(e);
    }
    return result;
}

QVariantMap StepLog::entry(const QString &period, const QDate &start) const
{
    const QDate end = periodEnd(period, start);
    QVariantMap e;
    e["start"] = start.toString(Qt::ISODate);
    e["end"] = end.toString(Qt::ISODate);
    e["days"] = start.daysTo(end) + 1;
    if (period == "week") {
        // the ISO week of the week's fourth day: exactly ISO 8601 for weeks
        // that start on Monday, the week most of the days are in otherwise
        int weekYear;
        e["week"] = start.addDays(3).weekNumber(&weekYear);
        e["weekYear"] = weekYear;
    }
    return e;
}

QVariantMap StepLog::periodOf(const QString &period, const QString &d) const
{
    return entry(period, periodStart(period, QDate::fromString(d, Qt::ISODate)));
}

static QString isoWithOffset(const QDateTime &local)
{
    // toString(Qt::ISODate) leaves the offset out for local time on Qt 5
    return local.toOffsetFromUtc(local.offsetFromUtc()).toString(Qt::ISODate);
}

QString StepLog::content(const QString &format) const
{
    QString out;
    QTextStream s(&out);
    if (format == "garmin-connect") {
        // The layout of Fitbit's old CSV export, which Garmin Connect's web
        // "Import Data" accepts (no Garmin documentation; forum reports): a line
        // "Activities", all ten columns present, zeros allowed, dates as
        // YYYY-MM-DD, every value in quotes as in the example confirmed working:
        // https://forums.garmin.com/apps-software/mobile-apps-web/f/garmin-connect-web/415292/what-is-the-format-for-importing-fitbit-csv-files
        // https://forums.garmin.com/apps-software/mobile-apps-web/f/garmin-connect-web/414170/help-with-importing-steps---an-error-occurred-each-time
        s << "Activities\n"
          << "Date,Calories Burned,Steps,Distance,Floors,Minutes Sedentary,"
             "Minutes Lightly Active,Minutes Fairly Active,Minutes Very Active,"
             "Activity Calories\n";
        for (auto it = m_days.constBegin(); it != m_days.constEnd(); ++it) {
            if (it->total <= 0)
                continue;
            s << "\"" << it.key().toString(Qt::ISODate) << "\",\"0\",\"" << it->total
              << "\",\"0\",\"0\",\"0\",\"0\",\"0\",\"0\",\"0\"\n";
        }
    } else if (format == "10-minute-intervals") {
        s << "start,end,steps\n";
        for (auto it = m_days.constBegin(); it != m_days.constEnd(); ++it) {
            // a day starts at 0 at local midnight; a lower count than the one
            // before (a counter reset) gives 0, and counting goes on from it
            QDateTime start(it.key(), QTime(0, 0));
            int previous = 0;
            for (const Record &r : it->records) {
                const QDateTime end = QDateTime::fromMSecsSinceEpoch(r.first * 1000);
                s << isoWithOffset(start) << "," << isoWithOffset(end) << ","
                  << qMax(0, r.second - previous) << "\n";
                start = end;
                previous = r.second;
            }
        }
    } else {
        // intervals.icu's wellness CSV and the plain daily CSV are the same:
        // a date column yyyy-mm-dd and the wellness field key "steps"
        s << "date,steps\n";
        for (auto it = m_days.constBegin(); it != m_days.constEnd(); ++it) {
            if (it->total > 0)
                s << it.key().toString(Qt::ISODate) << "," << it->total << "\n";
        }
    }
    s.flush();
    return out;
}

QString StepLog::exportFile(const QString &format, const QString &where)
{
    refresh();
    const QString dirPath = QStandardPaths::writableLocation(
        where == "documents" ? QStandardPaths::DocumentsLocation : QStandardPaths::CacheLocation);
    if (dirPath.isEmpty() || !QDir().mkpath(dirPath))
        return QString();
    const QString path = dirPath + "/steps-" + format + "-"
        + QDate::currentDate().toString(Qt::ISODate) + ".csv";
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return QString();
    file.write(content(format).toUtf8());
    if (!file.commit())
        return QString();
    return path;
}
