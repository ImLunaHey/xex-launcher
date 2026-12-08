# xex-dashboard

xex-dashboard is a controller-first Xbox 360 launcher for consoles running temporary XeUnshackle patches through BadUpdate/BadAvatar. The repository now contains both the design prototype and a real native Xbox 360 C++ application; producing the final `.xex` requires a legitimately installed Xbox 360 XDK.

## Native Xbox 360 build

The native app lives in `native/xbox360` and already includes:

- original Direct3D 9 dashboard rendering and bitmap text
- XInput navigation with held-input repeat
- HDD/USB game and app discovery plus `dashboard.ini`
- real `XLaunchNewImage` title launching
- automatic Halo 3 GOD discovery and content launch from USB
- a minimal resident system-DLL proof that shows an XNotify after Halo 3 takes over
- stock-dashboard fallback without NAND or flash modification

On a Windows machine with the Xbox 360 XDK and Visual Studio integration installed:

```bat
cd native\xbox360
build.cmd
```

See `native/xbox360/README.md` for packaging and console layout. Proprietary XDK headers, libraries, and executables are intentionally excluded.

## Prototype

```sh
npm install
npm run dev
```

Keyboard controls mirror the intended controller layout:

- Left / Right: move through the content rail
- Enter or Space: launch the selected item
- Q / E: previous or next section (LB / RB)
- X: toggle favorite
- Y: search
- Escape: close the current overlay

The browser Gamepad API supports an Xbox controller using A, B, X, Y, LB, RB, D-pad, and the left stick.

## Project direction

The prototype deliberately uses a small state model in `src/navigation.js` instead of tying navigation to the DOM. The native XEX will reproduce that model in C++ and bind it to:

- Direct3D 9 rendering at 1280×720 with TV-safe layout margins
- XInput controller polling and repeat timing
- FATX/USB title discovery and metadata caching
- PNG/DDS artwork loading with a bounded texture cache
- XEX launch calls provided by the patched kernel environment
- A JSON or INI configuration file stored beside the launcher

The native state model lives in `native/core`; the host CMake build tests it and syntax-checks the XDK-facing application source.

See `docs/native-xex-roadmap.md` for milestones and platform constraints.
