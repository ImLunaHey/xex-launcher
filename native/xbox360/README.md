# Xbox 360 native launcher

This directory is the source for the actual xex-dashboard executable. It is a raw XDK application and has no dependency on the Microsoft ATG sample framework.

Implemented in the first native build:

- Direct3D 9 device setup at 1280×720, with a 640×480 fallback
- TV-safe modern dashboard UI rendered with original code and a built-in bitmap font
- 1280x720 cinematic hero layout with a six-item landscape game rail, dynamic
  artwork, restrained ambient colour, and a dimmed slide-over settings surface
- XInput edge detection and held-direction repeat
- Home, Games, and Apps filters
- `dashboard.ini` entries plus bounded HDD/USB `default.xex` discovery
- controller-driven Settings > Library folders UI with mounted-drive browsing
- persistent game/app discovery roots in `scanpaths.ini`
- native XUI-rendered Inter typography and a texture-backed ambient background
- automatic `tile.png`, `cover.png`, `tile.jpg`, or `cover.jpg` artwork beside a title's `default.xex`
- selected-title launch through `XLaunchNewImage`
- automatic Halo 3 GOD discovery under USB `Content` roots
- explicit title-local aliases for the physical HDD and USB devices before scanning
- Halo 3 GOD launch through `XContentLaunchImageFromFile`
- a minimal resident system-DLL monitor that proves it survived the title change with an XNotify popup
- safe resident-runtime hot reloads, so normal dashboard/runtime updates do not require a console reboot
- safe return to the stock dashboard with B
- no NAND/flash writes

## Build

The build machine needs a legitimately installed Xbox 360 XDK with its Visual Studio 2010 integration:

```bat
build.cmd
```

This produces both `build\xex-dashboard.xex` and `build\xex-dashboard-runtime.xex`. If your XeUnshackle/BadUpdate entry path requires retail-format images with restrictions removed, place your own lawful `xextool.exe` in `tools\` and run:

```bat
finalize-for-xeunshackle.cmd
```

The ready-to-copy files will be under `package\` as `default.xex`, `xex-dashboard-runtime.xex`, `dashboard.ini`, and `scanpaths.ini`. No XDK or packaging binaries are included in this repository.

## Halo 3 resident-runtime MVP

At scan time, `LibraryScanner::FindHalo3God` checks `Usb0:`, `Usb1:`, `Usb2:`, and the XeUnshackle-compatible `Usb:` alias. It searches this three-directory GOD layout:

```text
Content\<profile or 0000000000000000>\4D5307E6\00007000\<container>
```

The final file must have an STFS `LIVE`, `PIRS`, or `CON ` header. A match is added to the Games library as `Halo 3`. Selecting it does the following:

Before that scan, `MountStorageDevices` creates title-local aliases for `\Device\Harddisk0\Partition1` and `\Device\Mass0` through `Mass2`. This is required on XeUnshackle launches where DashLaunch has not populated `Hdd1:`/`Usb0:` in the new title's device namespace.

1. `EnsureResidentRuntime` reads `game:\xex-dashboard-runtime.xex` completely into memory. If an older copy is already resident, it stops and unloads that module on an `ExCreateThread` system thread, verifies that the module handle has disappeared, and then calls `XexLoadImageFromMemory` from another system thread as a system DLL (`DLL | TITLE_IMPORTS`). Reading first means a missing or incomplete replacement cannot evict the working copy. A missing, failed, or refused runtime update does not block the game.
2. A dedicated non-render worker launches the GOD package with `XContentLaunchImageFromFile(container, "default.xex")`. The main thread stops rendering during the handoff because the XDK forbids calling this API from the thread that owns D3D.
3. The resident module polls XAM ordinal 463 (`XamGetCurrentTitleId`). After title ID `0x4D5307E6` remains active for three seconds, it queues `RetroAchievements runtime active` through XAM ordinal 656 (`XNotifyQueueUI`).
4. A per-title-transition flag prevents duplicate notifications. Leaving and launching Halo 3 again arms it for the next launch.

The resident runtime is installed before every library item classified as a
game. On every foreground-title transition it records a generic executable
fingerprint: module name and path, observed and execution Title IDs, Media ID,
version and base version, save-game ID, image base and sizes, entry point,
timestamp, checksum, flags, platform/type, and disc information. Halo 3 is only
the current notification rule; the monitor and fingerprinting code are not
Halo-specific.

### Updating without rebooting

For changes to `default.xex`, `xex-dashboard-runtime.xex`, configuration, or
media, a full console reboot is not normally needed:

1. Exit xex-dashboard to Aurora so the foreground launcher XEX is no longer in use.
2. Replace the files in the existing xex-dashboard folder.
3. Launch the new `default.xex` from Aurora.
4. Start any game. Immediately before the handoff, the new launcher reads the
   replacement runtime, stops and unloads the resident copy, then installs the
   new one.

This also upgrades the older runtime builds that did not contain detach
logging: their detach handler already stops the monitor thread. Reboot only if
the unload is refused/times out, the dashboard crashes, or XeUnshackle,
DashLaunch, or other kernel-level configuration was changed.

Launcher diagnostics are appended to `xex-dashboard.log` beside `default.xex` and also sent to the debugger. Resident-module messages use debugger output with the prefix `xex-dashboard-runtime:`.

### Hardware test

1. Run XeUnshackle normally and confirm its DashLaunch component reports as loaded.
2. Copy `default.xex`, `xex-dashboard-runtime.xex`, `dashboard.ini`, `scanpaths.ini`, and the complete `media` directory into one dashboard folder. Keep both XEX files beside each other.
3. Confirm the Halo 3 GOD install is on a mounted USB under `Content\...\4D5307E6\00007000`. The folder must contain the extensionless STFS file and its matching `.data` directory.
4. Launch `default.xex` from Aurora. The dashboard scan should add a `Halo 3` card automatically; no manual discovery folder is required.
5. Select `Halo 3` and press A. No runtime popup should appear while still in xex-dashboard.
6. Wait for Halo 3 to become the foreground title. Roughly three seconds after XAM reports title ID `4D5307E6`, expect exactly one `RetroAchievements runtime active` notification.
7. Stay in Halo 3 for at least ten seconds and confirm there are no duplicate notifications. Exit, launch Halo 3 again, and confirm one new notification for that new launch.

Likely failure points are an unexpected USB mount alias, a damaged/non-STFS container, a GOD image whose internal launch image is not `default.xex`, system-DLL base-address conflict at `0x91D00000`, XeUnshackle/DashLaunch not active, or XAM ordinals differing from dashboard 17559/XDK 21256. If the runtime cannot load, Halo 3 is still launched and `xex-dashboard.log` records the load status.

## Library configuration

Each non-comment line in `dashboard.ini` has six pipe-separated fields; artwork is optional:

```text
type | title | XEX path | subtitle | ARGB accent colour | artwork path
```

`type` is `game` or `app`. Open Settings with Start, choose Library folders, and add any HDD or USB folder with the controller. The selected roots are saved to `scanpaths.ini` beside the XEX. Its format is:

```text
type | folder | recursive depth
```

The initial configuration searches:

- `Hdd1:\Games`, `Usb0-2:\Games` (depth 4)
- `Hdd1:\Applications`, `Usb0-1:\Applications` (depth 4)

Keep the packaged `media` directory beside `default.xex`; it contains the dashboard background and the open-source Inter fonts used by the native renderer.
The detected Halo 3 GOD entry uses the original bundled
`media\halo3-art.png` composition in both its hero panel and library tile.

On a console whose active video mode reports 1920x1080, the renderer creates a
native 1920x1080 backbuffer. It keeps the dashboard's 1280x720 layout grid as
logical coordinates, then rasterizes geometry, masks, textures, and fonts at
1.5x into that backbuffer. If the device rejects the full-HD surface, startup
automatically retries at 1280x720. For emulator diagnostics, placing an empty
`force-1080p.ini` beside `default.xex` requests the same path even when the
emulator reports a 720p display mode; this marker is not needed on a console
configured for 1080p.

The portable state model in `../core` and the complete Xbox adapter are C++98-compatible. The host CMake target syntax-checks the platform code against declaration-only stubs; only the real XDK can link and package an Xbox executable.
