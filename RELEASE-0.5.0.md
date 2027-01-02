Steps 0.5.0 brings the history by week, month and year, an export for sports trackers, a settings page, German, and the Jolla C2.

**History on the main page**
- Next to "History" a button names the view. It starts with this week's days ("Week 53"). A long press offers the week's month and year: the month view lists its weeks, the year view lists every recorded month with a header for each earlier year. A tap on a row opens it: a month shows its weeks, a week its days.
- The sums come from sensorlogd's daily logs; today counts live.

**Export**
- The pulley's Export page offers four files, each with a line on where to import it: intervals.icu (wellness CSV, daily totals), Garmin Connect (its web import, daily totals; imported days do not count for badges, and days a Garmin device recorded stay as they were), a CSV with daily totals, and a CSV with 10-minute intervals (it shows your day's rhythm, so share it only where you want that).
- A tap or a long press opens Share or Save. Save writes the file to Documents. Days with 0 steps are left out of the daily files, so a 0 cannot overwrite another source.

**Settings**
- The daily goal moves from the main page to its own Settings page in the pulley. The goal you set before is kept.

**German**
- The app is translated to German.

**Jolla C2**
- The C2 counts: its Unisoc sensor hub counts while the phone sleeps, and sensorlogd logs it. The hub hands the count over in batches minutes apart, so the live number can lag behind for a while; the daily history is right.

**Update**
Install the `harbour-steps` RPM (`pkcon install-local` as root, or a local file in Storeman). On the first start Sailfish OS asks once more, now also for "Documents". `sensorlogd` is the same package as for 0.3.0 and 0.4.0 (release 7); it is attached again for a first install, `sensorlogd` first. No reboot is needed.

**Needs**
Sailfish OS 5.x, aarch64, and an Android HAL with a step counter. Tested on the Jolla Phone 2026 (5.2.0.22): the week, month and year sums checked against the logs (including week 53 across the new year), the drill down from year to month to week to days, the goal on the Settings page kept over a restart and followed by the ring, the history bars, the cover and the top menu item, the four export files written to Documents and handed to the share page, their contents checked. On the Jolla C2 (5.2.0.22) a walk was counted while the phone slept and logged after the hub's next batch.

**Authorship**
Written by an LLM (Claude), directed and tested by the author on a Jolla Phone 2026 and a Jolla C2. Each commit carries an LLMGD disclosure line (github.com/moWerk/llmgd-specs). sensorlogd is GPL-3.0-or-later by Arseniy Movshev (dodoradio); its Sailfish OS packaging (upstream tree plus four patches) is the sensorlogd/ directory of this repository.
