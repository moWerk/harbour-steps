/*
 * Copyright (C) 2026 moWerk <mo@mowerk.net>
 * This file is part of sensorlogd, a sensor logger for the AsteroidOS smartwatch OS.
 *
 * sensorlogd is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
 * sensorlogd is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef STEPSOURCE_H
#define STEPSOURCE_H

/*
 * The step count source. AsteroidOS reads QtSensors' QStepCounterSensor; SailfishOS ships
 * QtSensors 5.6, which has no step counter, so there the count comes from sensorfw's
 * stepcountersensor through its client library (SENSORLOGD_SENSORFW).
 */

#include <QObject>

#ifdef SENSORLOGD_SENSORFW
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <sensormanagerinterface.h>
#include <stepcountersensor_i.h>

/* sensorfwd can restart under a running client (a package update, a crash): its session is
 * gone and no event comes again. The source watches the service and opens a new session when
 * it is back; until then steps() is -1, so no consumer takes a missing sensor for zero steps. */
class StepSource : public QObject
{
    Q_OBJECT
public:
    explicit StepSource(QObject *parent = nullptr) : QObject(parent)
    {
        const QString service = QStringLiteral("com.nokia.SensorService");
        auto *watcher = new QDBusServiceWatcher(service, QDBusConnection::systemBus(),
                QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
        connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this]() {
            qWarning() << "sensorfwd is gone, waiting for it";
            close();
            emit stepsChanged();
        });
        connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() {
            qWarning() << "sensorfwd is back, opening the step counter again";
            close();
            open();
            if (m_started)
                start();
            emit reopened();
            emit stepsChanged();
        });
        if (QDBusConnection::systemBus().interface()->isServiceRegistered(service))
            open();
    }
    /* standbyOverride: keep counting while the display is off, which is the point of a logger */
    void start()
    {
        m_started = true;
        if (!m_iface)
            return;
        m_iface->setStandbyOverride(true);
        m_iface->start();
    }
    bool isActive() const { return m_active; }
    /* Until the first event of this session the sensor's current value comes from its
     * D-Bus property: the sensor is an on-change one, a new session would otherwise read 0
     * until the next step (and a loader that just started would show the last log record).
     * -1 while there is no reading: no session with sensorfwd, or a new session whose
     * property still reads 0 (right after sensorfwd starts it does, before the adaptor has
     * its value). A counter that really is at 0 then waits for its first step event. */
    int steps() const
    {
        if (!m_iface)
            return -1;
        if (m_active)
            return m_steps;
        int value = m_iface->steps().x();
        return value > 0 ? value : -1;
    }

signals:
    void stepsChanged();
    void reopened();

private:
    void open()
    {
        SensorManagerInterface &sm = SensorManagerInterface::instance();
        if (!sm.loadPlugin("stepcountersensor"))
            qWarning() << "sensorfw has no stepcountersensor";
        sm.registerSensorInterface<StepCounterSensorChannelInterface>("stepcountersensor");
        m_iface = StepCounterSensorChannelInterface::interface("stepcountersensor");
        if (!m_iface) {
            qWarning() << "cannot open sensorfw's stepcountersensor";
            return;
        }
        connect(m_iface, &StepCounterSensorChannelInterface::StepCounterChanged,
                this, [this](const Unsigned &value) { m_steps = value.x(); m_active = true; emit stepsChanged(); });
    }
    void close()
    {
        if (m_iface) {
            m_iface->disconnect(this);
            m_iface->deleteLater();
            m_iface = nullptr;
        }
        m_active = false;
    }

    StepCounterSensorChannelInterface *m_iface = nullptr;
    int m_steps = 0;
    bool m_active = false;
    bool m_started = false;
};
#else
#include <QtSensors/QStepCounterSensor>

class StepSource : public QObject
{
    Q_OBJECT
public:
    explicit StepSource(QObject *parent = nullptr) : QObject(parent), m_sensor(new QStepCounterSensor(this))
    {
        connect(m_sensor, &QStepCounterSensor::readingChanged, this, &StepSource::stepsChanged);
    }
    void start() { m_sensor->start(); }
    bool isActive() const { return m_sensor->isActive(); }
    int steps() const { return m_sensor->reading() ? m_sensor->reading()->steps() : 0; }

signals:
    void stepsChanged();
    void reopened();

private:
    QStepCounterSensor *m_sensor;
};
#endif

#endif // STEPSOURCE_H
