/*
 * Copyright (C) 2023 Arseniy Movshev <dodoradio@outlook.com>
 * This file is part of sensorlogd, a sensor logger for the AsteroidOS smartwatch OS.
 *
 * sensorlogd is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
 * sensorlogd is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDebug>
#include <QSocketNotifier>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include "logger.h"

// systemd stops the daemon with SIGTERM; quitting through the event loop lets the loggers
// write their last record (aboutToQuit). The handler only writes to a socket. Not upstream.
static int termFd[2];
static void onTerm(int)
{
    char c = 1;
    ssize_t r = ::write(termFd[0], &c, 1);
    (void)r;
}

int main(int argc, char **argv)
{
    QCoreApplication qcoreapp(argc, argv);
    if (!QDBusConnection::systemBus().isConnected()) {
        fprintf(stderr, "Cannot connect to the D-Bus system bus.\n");
        return 3;
    }
    if (!QDBusConnection::sessionBus().isConnected()) {
        fprintf(stderr, "Cannot connect to the D-Bus session bus.\n");
        return 2;
    }
    QCoreApplication::setOrganizationName("asteroid");
    QCoreApplication::setOrganizationDomain("asteroidos.org");
    QCoreApplication::setApplicationName("sensorlogd");
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, termFd) == 0) {
        QSocketNotifier *termNotifier = new QSocketNotifier(termFd[1], QSocketNotifier::Read, &qcoreapp);
        QObject::connect(termNotifier, &QSocketNotifier::activated, &qcoreapp, &QCoreApplication::quit);
        struct sigaction term = {};
        term.sa_handler = onTerm;
        sigemptyset(&term.sa_mask);
        term.sa_flags = SA_RESTART;
        sigaction(SIGTERM, &term, nullptr);
        sigaction(SIGINT, &term, nullptr);
    }
    Logger sensorsLogger;
    qDebug() << "sensorlogd starting";
    qcoreapp.exec();
    return 0;
}
