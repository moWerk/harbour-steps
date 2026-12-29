Steps 0.3.0 makes the day close at midnight in every case: the step logger now starts right after a first install, and it closes the day at 00:00 also while the phone sleeps. The ring in the app no longer disappears.

**Fixed**
- `sensorlogd` starts as soon as it is installed. Before, the package only restarted a daemon that was already running, so after a first install it started with the next reboot. Until then nothing logged the days: the app showed the sensor hub's count since boot, which never went back to zero at midnight, and the history had only today.
- The ring in the app is drawn again when the app comes back from the background. Before, it stayed empty until the count or the goal changed.
- The day closes at 00:00 while the phone sleeps too. `sensorlogd` asks the system (dsme's heartbeat, through nemo-keepalive) for one wakeup a day at midnight, writes the day's last count, starts the new day and lets the phone sleep again. Before, a sleeping phone closed the day at the next display-on, and the steps walked between midnight and then went to the day before. The wakeup is armed again after a change of the clock or the time zone. There are no other wakeups and no polling.

**Update**
Install both RPMs, `sensorlogd` first (`pkcon install-local` as root, or a local file in Storeman). No reboot is needed for the counting: the package starts or restarts the daemon, and today's count continues. The top menu item loads with the home screen, so after a first install it appears in Settings > Top menu after a home screen restart or a reboot.

**Needs**
Sailfish OS 5.x, aarch64, and an Android HAL with a step counter. Tested on the Jolla Phone 2026 (5.2.0.22): a fresh install of both packages with the daemon running and logging right away, an update over itself keeping today's count, three background and foreground round trips with the ring in place, and the daemon's wakeup, set seven minutes ahead with a test-only setting and the display off: it fired at its time while the phone spent about four of those minutes suspended, and the phone went on suspending afterwards. The midnight itself, in deep sleep, is still to be seen in daily use.

**Credits**
Thanks to niquest for the report.

**Authorship**
Written by an LLM (Claude), directed and tested by the author on a Jolla Phone 2026. Each commit carries an LLMGD disclosure line (github.com/moWerk/llmgd-specs). sensorlogd is GPL-3.0-or-later by Arseniy Movshev (dodoradio); its Sailfish OS packaging (upstream tree plus four patches) is the sensorlogd/ directory of this repository.
