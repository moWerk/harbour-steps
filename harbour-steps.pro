# Steps: a step counter for Sailfish OS. The counting is done by the sensor
# hub and logged by sensorlogd; this is the Silica UI, the cover and the
# top menu item around it.
TARGET = harbour-steps

isEmpty(VERSION): VERSION = 0.5.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

CONFIG += sailfishapp sailfishapp_i18n

SOURCES += src/main.cpp src/steplog.cpp
HEADERS += src/steplog.h

# translations/harbour-steps.ts is the English source. A language joins
# TRANSLATIONS once a native reader has approved it (German: the author,
# 2027-01-02).
TRANSLATIONS += translations/harbour-steps-de.ts

DISTFILES += qml/harbour-steps.qml \
    qml/pages/*.qml \
    qml/cover/*.qml \
    qml/components/*.qml \
    topmenu/*.qml \
    entries/*.json \
    rpm/harbour-steps.spec \
    harbour-steps.desktop \
    sensorfw/*.conf \
    sailjail/*.permission \
    tools/*.sh \
    translations/*.ts

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172
