/*
 * Steps: a step counter for Sailfish OS.
 * Copyright (C) 2027 moWerk
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef STEPLOG_H
#define STEPLOG_H

#include <QDate>
#include <QDateTime>
#include <QMap>
#include <QList>
#include <QObject>
#include <QPair>
#include <QVariant>

// Reads sensorlogd's step log (one file per day, "unixtime:steps since
// midnight" records) for the history and the export. Each file is read once
// and kept until its size or time stamp changes, so a year of logs is not
// read again on every page.
class StepLog : public QObject
{
    Q_OBJECT

public:
    explicit StepLog(QObject *parent = nullptr);

    // Sums per "day", "week", "month" or "year", newest first, for the periods
    // that overlap [from, to] (ISO dates, empty for no limit) and have steps.
    // todayLive replaces today's logged total; the period holding today is
    // always listed when it is in range. Each entry: start, end (ISO dates),
    // days (its length), total, and for weeks week and weekYear.
    Q_INVOKABLE QVariantList periods(const QString &period, const QString &from,
                                     const QString &to, int todayLive);

    // The "week", "month" or "year" that holds the ISO date d, in the same
    // keys as an entry of periods() without the total
    Q_INVOKABLE QVariantMap periodOf(const QString &period, const QString &d) const;

    // Writes an export ("intervals-icu", "garmin-connect", "daily",
    // "10-minute-intervals") to the user's Documents ("documents") or the
    // app's cache ("share"). Returns the file's path, empty on failure.
    Q_INVOKABLE QString exportFile(const QString &format, const QString &where);

private:
    typedef QPair<qint64, int> Record; // unix time, steps since midnight
    struct Day {
        QDateTime modified;
        qint64 size;
        QList<Record> records;
        int total;
    };

    QString logDir() const;
    void refresh();
    QDate periodStart(const QString &period, const QDate &d) const;
    QDate periodEnd(const QString &period, const QDate &start) const;
    QString content(const QString &format) const;
    QVariantMap entry(const QString &period, const QDate &start) const;

    QMap<QDate, Day> m_days;
};

#endif // STEPLOG_H
