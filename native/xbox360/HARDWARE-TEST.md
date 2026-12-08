# Halo 3 resident-runtime MVP hardware test

## Copy to the Xbox

Keep these in one folder:

- `default.xex` — xex-dashboard launcher
- `xex-dashboard-runtime.xex` — resident system DLL
- `dashboard.ini`
- `scanpaths.ini`
- `media\dashboard-background.png`
- `media\halo3-art.png`
- `media\Inter-Regular.ttf`
- `media\Inter-SemiBold.ttf`
- `media\LICENSE.txt`

No DashLaunch `launch.ini` plugin entry is required for this MVP. The launcher
reads the companion from its own folder and loads it from memory on a system
thread immediately before it asks XAM to launch Halo 3. XeUnshackle and its
DashLaunch/kernel patches must already be active.

## Expected Halo 3 layout

The scanner checks `Usb0:`, `Usb1:`, `Usb2:`, and `Usb:` for:

```text
Content\<profile>\4D5307E6\00007000\<extensionless STFS container>
Content\<profile>\4D5307E6\00007000\<matching name>.data\
```

`0000000000000000` is the usual GOD profile directory. The container header
must be `LIVE`, `PIRS`, or `CON `.

## Test steps

1. Start the console through BadAvatar/XeUnshackle and confirm DashLaunch is loaded.
2. Start this package's `default.xex` from Aurora.
3. Check `xex-dashboard.log` and confirm its video line reports
   `backbuffer=1920x1080 scale=150%`. If it reports 1280x720, confirm the Xbox
   system video output is set to 1080p; a failed 1080p device creation also
   deliberately falls back to 720p.
4. Confirm a `Halo 3` card appears automatically in Games.
5. Confirm Halo 3 has a wide cinematic hero image on the right and a matching
   landscape tile in the six-card rail. The selected tile should lift and gain
   a bright outline without overlapping the footer.
6. Select Halo 3 and press A.
7. Confirm there is no `RetroAchievements runtime active` popup while the launcher is still visible.
8. Let Halo 3 reach its loading/title screen. About three seconds after Halo 3 becomes the active title, expect exactly one `RetroAchievements runtime active` Xbox notification.
9. Remain in Halo 3 for at least ten seconds. The notification must not repeat.
10. Exit Halo 3, launch it again, and confirm one new notification for the new launch.

## No-reboot update loop

1. Exit the game and xex-dashboard back to Aurora.
2. Replace `default.xex`, `xex-dashboard-runtime.xex`, and any changed media or
   configuration files in the same dashboard folder. Do not overwrite the
   foreground `default.xex` while xex-dashboard itself is open.
3. Start `default.xex` again.
4. Launch a game. The launcher hot-reloads the resident component immediately
   before it hands off to the game.

The first update from the previously supplied resident runtime should work
without a reboot because that module was loaded from an in-memory copy and its
detach handler already stops its monitor thread. Future packages use the same
loop. A reboot remains the recovery path if Xbox reports that the resident
module could not be unloaded.

## Diagnostics

The launcher creates `xex-dashboard.log` beside `default.xex`. Expected lines are:

```text
xex-dashboard: resident runtime loaded as a system DLL
```

When replacing an already resident runtime, expect these lines between the
image read and the new load:

```text
xex-dashboard: resident runtime detected; preparing hot reload
xex-dashboard: hot reload unload thread result=0x00000000 ...
xex-dashboard: hot reload unload verification remaining=00000000
xex-dashboard: resident runtime unloaded for hot reload
xex-dashboard-runtime: detach requested for hot reload/unload
xex-dashboard-runtime: detach wait result=0x00000000 stopped=1
xex-dashboard-runtime: monitor exited; detach complete
xex-dashboard: resident runtime loaded as a system DLL
```

The detach lines are written by the runtime and can appear in its separate log.
If unload creation, completion, or verification fails, the launcher logs that
the existing runtime was retained and still launches the selected game.

The resident module writes its own log after it loads. It first tries the USB
root (`Usb:\xex-dashboard-runtime.log`) and falls back to the internal drive
root (`Hdd1:\xex-dashboard-runtime.log`). On a successful title transition it
should contain:

```text
xex-dashboard-runtime: resident monitor started
xex-dashboard-runtime: active title changed to 0x4D5307E6
xex-dashboard-runtime: Halo 3 title ID detected
xex-dashboard-runtime: activation notification queued
```

On startup it also records any aliases it had to create, for example:

```text
xex-dashboard: mount Usb0: -> \Device\Mass0 returned 0x00000000 (available)
```

or, on the fail-open path:

```text
xex-dashboard: no resident runtime candidate could be read; launch continues
xex-dashboard: resident runtime load failed (0x........); launch continues
```

The same resident lines are also sent to XBDM/debug output when attached:

```text
xex-dashboard-runtime: resident monitor started
xex-dashboard-runtime: Halo 3 title ID detected
xex-dashboard-runtime: activation notification queued
```

The GOD handoff should also record:

```text
xex-dashboard: GOD launch worker started on a non-D3D thread
xex-dashboard: GOD launch worker calling XContentLaunchImageFromFile
```

The detailed build records the friendly and native paths independently. If the
friendly path returns file-not-found, expect a retry resembling:

```text
xex-dashboard: GOD alias attempt path=Usb0:\... result=0x00000002
xex-dashboard: GOD physical attempt path=\Device\Mass0\... result=...
```

Resident loading records `ExLoadedImageName`, every companion-path probe, the
source file and byte count, system-thread creation, and the final
`XexLoadImageFromMemory` status. A successful load resembles:

```text
xex-dashboard: runtime probe[0] path=game:\xex-dashboard-runtime.xex attributes=...
xex-dashboard: runtime image read from game:\xex-dashboard-runtime.xex (... bytes)
xex-dashboard: system-thread XexLoadImageFromMemory completed result=0x00000000 module=...
xex-dashboard: resident runtime loaded as a system DLL
```

Once resident, the runtime logs a heartbeat every five seconds containing the
active title ID and whether it has attempted the notification.

Every new active title also produces a generic build fingerprint. For Halo 3,
expect a module line followed by an execution-ID line resembling:

```text
xex-dashboard-runtime: fingerprint module mode=indirect ... name=default.xex ... imageBase=... timestamp=...
xex-dashboard-runtime: fingerprint execution observedTitle=0x4D5307E6 titleId=0x4D5307E6 mediaId=... version=... baseVersion=...
```

The same two lines are emitted for any other game started from the dashboard.
If the kernel has not published the new executable module immediately after a
handoff, the runtime retries up to 12 times (about three seconds) and logs each
attempt.

On success, the second call does not return because XAM replaces the current title.

Likely failure points:

- Halo card missing: USB mounted under an unhandled alias, wrong title/content-type directories, or invalid STFS header.
- Halo card appears but launch fails: damaged container, missing matching `.data` directory, or internal image not named `default.xex`.
- Game launches but no popup: system-DLL load failure, XeUnshackle/DashLaunch patches inactive, base-address collision at `0x91D00000`, or unexpected XAM ordinals.
- `hot reload unload timed out` or a nonzero `remaining` module: Xbox retained the old runtime; reboot once, install the same package again, and continue using the no-reboot update loop afterward.
- `required XAM exports were not resolved`: the runtime expects dashboard 17559/XDK 21256 ordinals 463 and 656.

The resident load is deliberately fail-open: a runtime failure does not prevent
the call that launches Halo 3.
