Name:       harbour-steps
Summary:    Steps, a step counter
Version:    0.5.0
Release:    1
License:    GPLv3+
URL:        https://github.com/moWerk/harbour-steps
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   libsailfishapp-launcher
Requires:   nemo-qml-plugin-configuration-qt5
# the export page: the share page and the saved-file notification
Requires:   sailfishshare-components
Requires:   nemo-qml-plugin-notifications-qt5
# the daemon that keeps the counter open and logs the days, with its QML module
Requires:   sensorlogd >= 1.0.0+git19a660f-7
Requires:   sensorfw-qt5
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  desktop-file-utils
# lupdate and lrelease for the translations
BuildRequires:  qt5-qttools-linguist

%description
Steps shows today's step count against a daily goal, the last weeks as a
list, and puts the count with its goal ring into the top menu. The steps are
counted by the phone's sensor hub and logged by sensorlogd; the app only
reads them. Needs a device whose sensorfw has a step counter adaptor.

%if 0%{?_chum}
Title: Steps
Type: desktop-application
DeveloperName: moWerk
Categories:
 - Utility
PackagerName: moWerk
Custom:
  Repo: https://github.com/moWerk/harbour-steps
Icon: https://raw.githubusercontent.com/moWerk/harbour-steps/main/icons/172x172/harbour-steps.png
%endif

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5 VERSION=%{version}
%make_build

%install
%qmake5_install
# top menu item: the settings entry and its QML
install -D -m 644 entries/harbour-steps-topmenu.json %{buildroot}%{_datadir}/jolla-settings/entries/harbour-steps-topmenu.json
install -D -m 644 topmenu/StepsTopMenu.qml %{buildroot}%{_datadir}/%{name}/topmenu/StepsTopMenu.qml
# sensorfw: the step counter sensor shown (90-), fed through the hybris
# adaptor unless the port configures its own (15-, early so a port's wins)
install -D -m 644 sensorfw/15-harbour-steps-hybris.conf %{buildroot}%{_sysconfdir}/sensorfw/sensord.conf.d/15-harbour-steps-hybris.conf
install -D -m 644 sensorfw/90-harbour-steps.conf %{buildroot}%{_sysconfdir}/sensorfw/sensord.conf.d/90-harbour-steps.conf
# the sandbox permission to read sensorlogd's log, named in the desktop file
install -D -m 644 sailjail/HarbourSteps.permission %{buildroot}%{_sysconfdir}/sailjail/permissions/HarbourSteps.permission
desktop-file-install --delete-original --dir %{buildroot}%{_datadir}/applications %{buildroot}%{_datadir}/applications/*.desktop

%post
# sensorfwd reads its config at start; pick the step counter up now
systemctl try-restart sensorfwd.service >/dev/null 2>&1 || :

%postun
if [ $1 -eq 0 ]; then
    systemctl try-restart sensorfwd.service >/dev/null 2>&1 || :
fi

%files
%defattr(-,root,root,-)
%config %{_sysconfdir}/sensorfw/sensord.conf.d/15-harbour-steps-hybris.conf
%config %{_sysconfdir}/sensorfw/sensord.conf.d/90-harbour-steps.conf
%{_sysconfdir}/sailjail/permissions/HarbourSteps.permission
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{_datadir}/jolla-settings/entries/harbour-steps-topmenu.json
