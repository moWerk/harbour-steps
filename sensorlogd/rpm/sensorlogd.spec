Name:       sensorlogd
Version:    1.0.0+git19a660f
Release:    7
Summary:    Step logger daemon and QML module (port of AsteroidOS's sensorlogd)
License:    GPL-3.0-or-later
URL:        https://github.com/AsteroidOS/asteroid-sensorlogd
Source0:    %{name}-%{version}.tar.bz2
# All already applied in upstream/ (mb2 builds the directory as it is), so the prep
# does not apply them again; listed for the record. Base: upstream 19a660f.
Patch1:     0001-Read-steps-from-sensorfw-and-make-the-other-sensors-optional.patch
Patch2:     0002-Day-rollover-from-upstream-on-Qt-5.patch
Patch3:     0003-Survive-sensorfwd-restarts-and-record-on-stop.patch
Patch4:     0004-Close-the-day-at-midnight-in-suspend-too.patch
BuildRequires: cmake
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5DBus)
BuildRequires: pkgconfig(Qt5Qml)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Sensors)
BuildRequires: pkgconfig(sensord-qt5)
BuildRequires: pkgconfig(keepalive)
Requires:   sensorfw-qt5
Requires:   systemd

%description
sensorlogd keeps the step counter open and writes the step count to one log file per day
(~/.asteroid-sensorlogd/stepCounter/), so steps taken while the phone sleeps are counted by
the sensor hub and recorded when it wakes. The QML module org.asteroid.sensorlogd reads the
logs for apps. Written for AsteroidOS by Arseniy Movshev (dodoradio); this build reads the step
counter from sensorfw (SailfishOS has no QtSensors step counter) and leaves out the heart rate
and barometer loggers. Any device whose sensorfw has a step counter adaptor works: the Jolla
Phone 2026 and other hybris devices through hybrisstepcounteradaptor, the F(x)tec Pro1-X
mainline port through sensorfw-qt5-ssc.

%prep
%setup -q -n %{name}-%{version}/upstream

%build
%cmake . -DSENSORLOGD_HEARTRATE=OFF -DSENSORLOGD_BAROMETER=OFF -DSENSORLOGD_SENSORFW=ON \
    -DSENSORLOGD_COUNTER_RESETS_ON_OPEN=ON -DSENSORLOGD_KEEPALIVE=ON -DINSTALL_QML_IMPORT_DIR=%{_libdir}/qt5/qml
%make_build

%install
%make_install
# SailfishOS starts user services with the user session, not basic.target
sed -i 's/^WantedBy=basic.target$/WantedBy=user-session.target/; s/^Description=Sensor logger for AsteroidOS$/Description=Step logger (sensorlogd)/' \
    %{buildroot}%{_userunitdir}/asteroid-sensorlogd.service
mkdir -p %{buildroot}%{_userunitdir}/user-session.target.wants
ln -s ../asteroid-sensorlogd.service %{buildroot}%{_userunitdir}/user-session.target.wants/

%post
# the user service: load the new unit and (re)start it, on a first install too, so no
# reboot is needed (an update keeps the count: the daemon records on stop)
systemctl-user daemon-reload || :
systemctl-user restart asteroid-sensorlogd.service || :

%preun
if [ $1 -eq 0 ]; then
    systemctl-user stop asteroid-sensorlogd.service || :
fi

%postun
systemctl-user daemon-reload || :

%files
%license LICENSE
%{_bindir}/sensorlogd
%{_userunitdir}/asteroid-sensorlogd.service
%{_userunitdir}/user-session.target.wants/asteroid-sensorlogd.service
%{_libdir}/qt5/qml/org/asteroid/sensorlogd
