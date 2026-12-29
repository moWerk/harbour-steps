Steps 0.4.0 runs in the Sailfish OS sandbox. Nothing changes in how it looks or counts.

**Changed**
- The app runs sandboxed (Sailjail) instead of with `Sandboxing=Disabled`. It asks for two permissions: Sensors, for the live count from sensorfw, and "Step log", its own permission. The package installs that one as `/etc/sailjail/permissions/HarbourSteps.permission`. It gives read-only access to sensorlogd's step log (`~/.asteroid-sensorlogd`) and to sensorlogd's settings (`~/.config/asteroid`), where the daemon keeps the day's offset that turns the sensor hub's count into today's count. The app sees nothing else of the home directory and cannot write to either place.
- On the first start Sailfish OS asks to allow "Sensors" and "Step log" once.
- The goal stays where it was (dconf, `/apps/harbour-steps/goal`), so the goal set with 0.3.0 is kept.
- `sensorlogd` and the top menu item are not sandboxed and are unchanged: the daemon is a user service, and the top menu item runs inside the home screen.

**Update**
Install the `harbour-steps` RPM (`pkcon install-local` as root, or a local file in Storeman). `sensorlogd` is the same package as for 0.3.0 (release 7); it is attached again for a first install, `sensorlogd` first. No reboot is needed.

**Needs**
Sailfish OS 5.x, aarch64, and an Android HAL with a step counter. Tested on the Jolla Phone 2026 (5.2.0.22), updating 0.3.0 in place: the permission question on the first start, the app running under firejail (seccomp, no new privileges, both directories mounted read-only, a write attempt refused), its sensorfw session open through the sandbox, today's count from the live sensor value less sensorlogd's day offset (both read through the sandbox), the history with every logged day of the last two weeks, a goal set before the update still there, a new goal kept over a restart, the cover, a background and foreground round trip with the ring in place, the top menu item showing the same count, and a tap on it starting the sandboxed app. A day change while the sandboxed app is open is still to be seen in daily use.

**Credits**
Thanks to Rikudou_Sennin for the hint that the app can run sandboxed with a permission file of its own.

**Authorship**
Written by an LLM (Claude), directed and tested by the author on a Jolla Phone 2026. Each commit carries an LLMGD disclosure line (github.com/moWerk/llmgd-specs). sensorlogd is GPL-3.0-or-later by Arseniy Movshev (dodoradio); its Sailfish OS packaging (upstream tree plus four patches) is the sensorlogd/ directory of this repository.
