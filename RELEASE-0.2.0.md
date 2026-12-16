Steps 0.2.0 fixes the day change: the count now starts from zero at midnight in the app, the cover and the top menu, without restarting anything.

**Fixed**
- After the first date change the app, cover and top menu could stay frozen on the old count until a restart. They now follow the daemon's records and the new day's file directly, with no timers polling the date.
- `sensorlogd` gets the day rollover from AsteroidOS upstream (asteroid-sensorlogd PRs #8 to #10), carried over to the Qt 5 build. Today starts with a zero record. The offset resets correctly after any number of nights. A boot into a day without a log file no longer brings back an old offset. The day closes at 00:00, and at the first wake after it if the phone slept through midnight.
- `sensorlogd` keeps counting when sensorfw restarts (a system update, a crash, or this package's own install). Before, the daemon and the top menu lost the sensor and stayed at their last value until the next reboot.
- `sensorlogd` writes today's count when it stops, so a restart or a reboot continues from that count instead of from the last record, which can be up to ten minutes old.
- The `sensorlogd` package now reloads and restarts its user service when installed or updated, so an update takes effect without a reboot and without the systemd "unit changed" warning.

**Update**
Install both RPMs, `sensorlogd` first (`pkcon install-local` as root, or a local file in Storeman). Then reboot, or restart the home screen, so that the top menu item loads the new version: lipstick keeps the old one until it restarts.

**Needs**
Sailfish OS 5.x, aarch64, and an Android HAL with a step counter. Tested on the Jolla Phone 2026 (5.2.0.22): the update from 0.1.0, and two day changes with the app open and the top menu loaded, both counting up from zero afterwards, and restarts of the daemon and of sensorfw keeping a count of 39. A midnight passed in deep sleep and several nights in a row are still to be seen in daily use.

**Authorship**
Written by an LLM (Claude), directed and tested by the author on a Jolla Phone 2026. Each commit carries an LLMGD disclosure line (github.com/moWerk/llmgd-specs). sensorlogd is GPL-3.0-or-later by Arseniy Movshev (dodoradio); its Sailfish OS packaging (upstream tree plus three patches) is the sensorlogd/ directory of this repository.
