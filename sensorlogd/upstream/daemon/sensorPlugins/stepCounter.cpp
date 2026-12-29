/*
 * Copyright (C) 2023 Arseniy Movshev <dodoradio@outlook.com>
 * This file is part of sensorlogd, a sensor logger for the AsteroidOS smartwatch OS.
 *
 * sensorlogd is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
 * sensorlogd is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QString>
#include <QTime>
#include <QTimer>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSettings>
#include <time.h>
#ifdef SENSORLOGD_KEEPALIVE
#include <QDBusConnection>
#include <backgroundactivity.h>
#endif

#include "../logger.h"
#include "../../common.h"

#include "stepCounter.h"

StepCounterPlugin::StepCounterPlugin(QObject* parent, int initInterval, bool daemonFresh)
    : QObject(parent)
{
    interval = initInterval;

    stepcounterSensor = new StepSource(this);
    stepcounterSensor->start();

    qDebug() << "step counter sensor is enabled. interval is (ms) " << interval;
    recordIntervalTimer = new QTimer(this);
    connect(recordIntervalTimer, SIGNAL(timeout()), this, SLOT(triggerRecording()));
    recordIntervalTimer->setSingleShot(true);
    recordIntervalTimer->start(interval);
    // The day changes at 00:00, not at the next recording: without this an awake phone (the
    // app or the top menu open across midnight) carries yesterday's steps into the new day
    // until the next recording (a display-on, or the one-shot interval timer if it is still
    // pending). Not upstream.
#ifdef SENSORLOGD_KEEPALIVE
    // One wakeup a day through dsme's iphb, which also wakes the phone from suspend: the day
    // closes at 00:00 while it sleeps, then it sleeps again. A clock or time zone change
    // (timed) arms it anew; it never wakes the phone for anything else.
    midnightWake = new BackgroundActivity(this);
    connect(midnightWake, SIGNAL(running()), this, SLOT(midnight()));
    if (!QDBusConnection::systemBus().connect("com.nokia.time", "/com/nokia/time", "com.nokia.time",
            "settings_changed_1", this, SLOT(clockChanged())))
        qDebug() << "cannot follow timed's clock changes";
    // test only, never set in the package: the first day close this many seconds from now
    m_testDayCloseIn = qEnvironmentVariableIntValue("SENSORLOGD_TEST_DAYCLOSE_IN");
#else
    midnightTimer = new QTimer(this);
    midnightTimer->setSingleShot(true);
    connect(midnightTimer, SIGNAL(timeout()), this, SLOT(midnight()));
#endif
    armMidnightTimer();
    QDateTime currDateTime = QDateTime::currentDateTime();

    setupFilePath(sensorPathPrefix);
    // Wait for the first reading. Spinning without the event loop works with QtSensors'
    // synchronous start but never sees sensorfw's first sample, which arrives as a signal.
    QElapsedTimer waited;
    waited.start();
    while (!stepcounterSensor->isActive() && waited.elapsed() < 10000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
#ifdef SENSORLOGD_COUNTER_RESETS_ON_OPEN
    // The Qualcomm Sensor Core counts from 0 whenever the counter is opened, not since boot:
    // every daemon start continues from the last record, like the first start of a boot.
    daemonFresh = true;
#endif
    m_settings = new QSettings("asteroid", "sensorlogd");

    lastRecordTime = QDateTime::currentDateTime();
    if (daemonFresh) {
        // the counter restarts with the boot, so the stored offset cannot be trusted
        if (stepcounterSensor->steps() < 0) {
            // no sensor yet (sensorfwd starting or restarting): the offset waits for the first reading
            m_offsetPending = true;
        } else {
            continueFromLastRecord(stepcounterSensor->steps());
        }
    } else {
        // same boot, so the counter did not restart and the offset still holds
        m_stepsOffset = m_settings->value("StepCounterPrivate/stepsOffset", 0).toInt();
        m_settings->setValue("StepCounterPrivate/stepsOffset", m_stepsOffset);
        m_settings->sync();
    }
    // A sensorfwd restart ends our session; StepSource opens a new one and the count is
    // recorded at once. On stop (an update, a shutdown) the count since the last record is
    // written, so the next start continues from it instead of from up to an interval ago.
    // Not upstream.
    connect(stepcounterSensor, SIGNAL(reopened()), this, SLOT(triggerRecording()));
    connect(QCoreApplication::instance(), SIGNAL(aboutToQuit()), this, SLOT(triggerRecording()));
}

void StepCounterPlugin::continueFromLastRecord(int rawSteps)
{
    int todaySoFar = dayFileExists(sensorPathPrefix) ? fileGetPrevRecord(sensorPathPrefix)[1].toInt() : 0;
    m_stepsOffset = rawSteps - todaySoFar; // Devices which count steps independently will need custom code.
    m_settings->setValue("StepCounterPrivate/stepsOffset", m_stepsOffset);
    m_settings->sync();
}

#ifdef SENSORLOGD_KEEPALIVE
static qint64 clockSecs(clockid_t id)
{
    struct timespec ts;
    clock_gettime(id, &ts);
    return ts.tv_sec;
}

void StepCounterPlugin::armMidnightTimer()
{
    // iphb counts the time in suspend too; the delay comes from the wall clock, so it is
    // armed anew at every display-on and on clock or time zone changes.
    QDateTime now = QDateTime::currentDateTime();
    m_dayCloseAt = QDateTime(now.date().addDays(1), QTime(0, 0, 1));
    int delay = qMax(1, int((now.msecsTo(m_dayCloseAt) + 999) / 1000));
    if (m_testDayCloseIn > 0) {
        delay = m_testDayCloseIn;
        m_testDayCloseIn = 0;
        m_dayCloseAt = now.addSecs(delay);
    }
    // a wait() while waiting keeps the old wakeup: stop first
    if (midnightWake->isWaiting())
        midnightWake->stop();
    midnightWake->wait(delay, delay + 10);
    qDebug() << "day close armed for" << m_dayCloseAt.toString(Qt::ISODate) << "in" << delay
             << "s, boottime" << clockSecs(CLOCK_BOOTTIME) << "monotonic" << clockSecs(CLOCK_MONOTONIC);
}

void StepCounterPlugin::clockChanged()
{
    qDebug() << "clock or time zone changed";
    armMidnightTimer();
}

void StepCounterPlugin::midnight()
{
    qDebug() << "woke for the day close, boottime" << clockSecs(CLOCK_BOOTTIME)
             << "monotonic" << clockSecs(CLOCK_MONOTONIC);
    if (QDate::currentDate() < m_dayCloseAt.date()) {
        // early (the clock was set back): no day to close yet
        armMidnightTimer();
        return;
    }
    qDebug() << "midnight: closing the day";
    triggerRecording();
    armMidnightTimer(); // back to waiting, which ends the wakeup: the phone may sleep again
}
#else
void StepCounterPlugin::armMidnightTimer()
{
    // QTimer runs on the monotonic clock, which stops in suspend: a timer armed before a
    // suspend fires late by the time slept. Re-armed from the wall clock at every display-on.
    QDateTime next(QDate::currentDate().addDays(1), QTime(0, 0, 1));
    midnightTimer->start(QDateTime::currentDateTime().msecsTo(next));
}

void StepCounterPlugin::midnight()
{
    qDebug() << "midnight: closing the day";
    triggerRecording();
    armMidnightTimer();
}
#endif

void StepCounterPlugin::timeUpdate()
{
    QDateTime currDateTime = QDateTime::currentDateTime();
    uint elapsed = currDateTime.toMSecsSinceEpoch() - lastRecordTime.toMSecsSinceEpoch();
    qDebug() << "time until next steps recording" << recordIntervalTimer->remainingTime() << " elapsed = " << elapsed << " lastRecordTime " << lastRecordTime.toMSecsSinceEpoch();
    armMidnightTimer();
    if (lastRecordTime.date() != currDateTime.date()) { // a day boundary cannot wait for the interval
        triggerRecording();
    } else if (elapsed > interval) { // if too much time has passed, reset the timer and record
        triggerRecording();
    } else { // otherwise, restart the timer and compensate for time spent in suspend
        recordIntervalTimer->start(interval - elapsed);
    }
}

void StepCounterPlugin::triggerRecording()
{
    qDebug() << "stepcounter interval recording";
    int rawSteps = stepcounterSensor->steps();
    if (rawSteps < 0) {
        // no session with sensorfwd: a missing sensor is no reading, not zero steps
        qDebug() << "no step counter reading, not recording";
        return;
    }
    if (m_offsetPending) {
        m_offsetPending = false;
        continueFromLastRecord(rawSteps);
        m_lastRawSteps = rawSteps;
    }
#ifdef SENSORLOGD_COUNTER_RESETS_ON_OPEN
    if (rawSteps < m_lastRawSteps && dayFileExists(sensorPathPrefix)) {
        // The counter started over (sensord restarted and reopened it): continue from the last record
        m_stepsOffset = rawSteps - fileGetPrevRecord(sensorPathPrefix)[1].toInt();
        m_settings->setValue("StepCounterPrivate/stepsOffset", m_stepsOffset);
        m_settings->sync();
        qDebug() << "step counter restarted, offset is now" << m_stepsOffset;
    }
    m_lastRawSteps = rawSteps;
#endif
    if (lastRecordTime.date() != QDate::currentDate()) { // ok, so the date has changed.
        if (dayFileExists(sensorPathPrefix)) { // this likely means we have just had a system time change
            QStringList lastLineData = fileGetPrevRecord(sensorPathPrefix);
            m_stepsOffset = rawSteps - lastLineData[1].toInt(); // we scrap the current steps value, recover the last reading from today's file and count from there
                // The reset is necessary because asteroid doesn't have robust time when it boots up, it takes a while for that to happen. So, instead of dealing with that, we just reset the counter every time there's a date change
        } else {
            if (lastRecordTime.date() == QDate::currentDate().addDays(-1)) { // this means that a midnight just passed
                int steps = rawSteps - m_stepsOffset;
                fileAddRecord(sensorPathPrefix, QString::number(steps), QDateTime(QDate::currentDate().addDays(-1), QTime(23, 59, 59))); // this writes the current step count to the last second of the previous day
            }
            m_stepsOffset = rawSteps; // and then we 'reset' the step counter, whether one day passed or several
        }
        m_settings->setValue("StepCounterPrivate/stepsOffset", m_stepsOffset);
        m_settings->sync(); // consumers read the offset from their own QSettings
        qDebug() << "date change detected. Step counter value is " << rawSteps << " and offset is " << m_stepsOffset;
    }
    int steps = rawSteps - m_stepsOffset;
    qDebug() << QDateTime::currentDateTime().toString("hh:mm:ss") << " : " << steps << stepcounterSensor->isActive();
    int prevSteps = fileGetPrevRecord(sensorPathPrefix)[1].toInt();
    if (steps < prevSteps) { // this is an error condition which is either caused by a bad offset value or by the sensor being slow and returning a bad value
        m_consecutiveRefusals++;
        qDebug() << "error: offset value is less than previous value - not recording. refusals in a row:" << m_consecutiveRefusals;
        if (m_consecutiveRefusals < 2) return; // one low reading from a slow sensor is worth skipping
        m_stepsOffset = rawSteps - prevSteps; // a second one means the counter restarted under us
        m_settings->setValue("StepCounterPrivate/stepsOffset", m_stepsOffset);
        m_settings->sync();
        steps = prevSteps;
        qDebug() << "the step counter appears to have restarted. offset rebased to" << m_stepsOffset;
    }
    m_consecutiveRefusals = 0;
    fileAddRecord(sensorPathPrefix, QString::number(steps));
    lastRecordTime = QDateTime::currentDateTime();
}
