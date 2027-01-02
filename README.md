# Steps

A step counter for Sailfish OS: today's steps inside a goal ring, the history by week,
month and year, an export for intervals.icu, Garmin Connect and spreadsheets, the daily
goal (5 000 to 20 000 in steps of 1 000, in Settings), a cover, and a top menu item that
shows the count with its goal ring.

The app does not count. The phone's sensor hub does (through sensorfw's step counter
sensor), and [sensorlogd](https://github.com/AsteroidOS/asteroid-sensorlogd) by Arseniy
Movshev, ported to sensorfw, keeps the counter open and logs each day. Steps reads
the daemon's log and the live count from its QML module `org.asteroid.sensorlogd`.

Needs `sensorlogd` (the Sailfish OS build; its packaging is the `sensorlogd/` directory
of this repository, upstream tree plus four patches, RPM attached to the releases) and a
device whose Android HAL has a step counter. The package ships
`/etc/sensorfw/sensord.conf.d/90-harbour-steps.conf`, which shows sensorfw's step
counter sensor, and `15-harbour-steps-hybris.conf`, which feeds it through the hybris
adaptor unless the port sets its own (a higher number wins), and restarts sensorfwd
once on install.
Whether the HAL has one: as root,
`/system/bin/dumpsys android.hardware.sensors.ISensors/default | grep -i step` on an AIDL
HAL, `lshal debug android.hardware.sensors@2.1::ISensors/default` on a HIDL one. First
used on the Jolla Phone 2026, whose MediaTek SCP hub counts while the phone sleeps and
hands the count over in batches.

Top menu: Settings > Top menu > add "Steps". A tap on the ring opens the app. The item is
installed as `/usr/share/jolla-settings/entries/harbour-steps-topmenu.json`; lipstick picks
it up at its next start.

Because of the daemon and the top menu entry the package is for Chum and OpenRepos, not
the Jolla Store.

Sandbox: since 0.4.0 the app runs in Sailjail with the Sensors permission (the live count
from sensorfw) and its own permission `HarbourSteps`, installed as
`/etc/sailjail/permissions/HarbourSteps.permission`, which gives read-only access to
sensorlogd's step log (`~/.asteroid-sensorlogd`) and its settings
(`~/.config/asteroid`, where the day offset is kept) and nothing else. The goal stays in
dconf. Since 0.5.0 it also has the Documents permission, where the export saves its files.
On the first start Sailfish OS asks to allow "Documents", "Sensors" and "Step log". The daemon
and the top menu item (which runs in the home screen) are not sandboxed.

## Devices

Tested 2026-11-11. The test for any device: install, then `journalctl -u sensorfwd` after
the restart; `HYBRIS CTL invalid sensor type: 19` means the HAL has no step counter and
nothing can be done in software. The vendor's `android.hardware.sensor.stepcounter.xml`
says nothing (both Sonys below ship it).

| Device | Sailfish OS | HAL step counter | Result |
|---|---|---|---|
| Jolla Phone 2026 | 5.2.0.22 | MediaTek SCP hub, `step_count` | works, batches every 5 s, counts while asleep |
| F(x)tec Pro¹-X (hybris port) | 5.1.0.11 | Qualcomm SSC pedometer | works, one event per step in batches ~37 s apart |
| Jolla C2 | 5.2.0.22 | Unisoc hub, listed | works, counts while asleep; the hub hands the count over in batches minutes apart, so the live number can lag (tested 2027-01-02) |
| Sony Xperia XA2 | 5.1.0.11 | none (sensors@1.0) | no |
| Sony Xperia X | 4.6.0.15 | none | no |

Debug: `dconf write /apps/harbour-steps/testValue 12345` shows that number in the app, the
cover and the top menu item instead of the live count (0 switches it off).

## Credits

- Arseniy Movshev (dodoradio): sensorlogd, the step logger underneath.
- niquest: reported the day that did not reset at midnight and the ring that vanished after
  the background (fixed in 0.3.0).
- Rikudou_Sennin: the hint that the app can run sandboxed with a permission file of its own
  (0.4.0).

## Authorship

Written by an LLM (Claude), directed and tested by the author on a Jolla Phone 2026.
Every commit carries an LLMGD disclosure line; the grading scheme is described at
[moWerk/llmgd-specs](https://github.com/moWerk/llmgd-specs).

## Licence

GPL-3.0-or-later.
