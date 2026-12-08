# Native XEX roadmap

## Runtime decision

XeUnshackle applies temporary hypervisor/kernel patches and loads Dashlaunch support. Its documented compatibility with retail- and devkit-signed XEX files means xex-dashboard should be a normal Xbox 360 executable using the console runtime, Direct3D, and XInput.

Libxenon is valuable reference code but is a bare-metal environment intended for ELF applications loaded by XeLL. Building the dashboard on libxenon would prevent it from behaving like Aurora inside the patched retail dashboard environment.

No proprietary SDK binaries, headers, or libraries will be committed to this repository. A developer with legitimate access can point the Windows build at an installed Xbox 360 SDK.

## Milestones

### M1 — interaction prototype

- Lock visual language, spacing, focus states, and motion.
- Validate 1280×720 TV-safe layout and controller-only navigation.
- Define the library item, section, selection, and action models.

### M2 — native shell

- [x] Create the Xbox 360 Visual Studio project and XEX configuration.
- [x] Initialize Direct3D at 720p and render the complete first-pass UI.
- [x] Poll XInput and reproduce rail selection/repeat behavior.
- [x] Add host-side C++98 state tests and platform-source syntax checks.
- [ ] Link `default.xex` after an Xbox 360 XDK is legitimately installed on the Windows VM.

### M3 — library and artwork

- [x] Scan configured HDD/USB roots for `default.xex` executables.
- Read launch paths from a cache built without modifying game folders.
- Decode scaled PNG artwork and use an LRU texture cache sized for 512 MB consoles.
- Keep UI and I/O on separate stages so scanning never blocks controller input.

### M4 — launching and return flow

- Launch selected XEX paths through the patched kernel runtime.
- Persist the last selection and recently played order before launch.
- Configure Dashlaunch return behavior so exiting a title returns to xex-dashboard.
- Include a safe fallback to the stock dashboard/Aurora.

### M5 — dashboard replacement hardening

- Recover cleanly from missing drives, malformed metadata, and corrupt images.
- Add temperature/storage/network panels using read-only system APIs.
- Test cold exploit boot, USB removal, controller disconnect, and 4:3/overscan cases.
- Package only original xex-dashboard assets and redistributable dependencies.

## Performance budget

- Design resolution: 1280×720; scale to the active output.
- UI frame target: 60 fps with a 30 fps degraded fallback.
- Prefer atlased sprites, pre-sized artwork, and transform/opacity animation.
- Cap decoded artwork and release off-screen textures deterministically.
- Avoid background video in the first native build; use gradients and a small number of animated primitives.

## Safety boundary

xex-dashboard should never write to NAND/flash or replace files in the stock dashboard. All configuration, cache, artwork, and logs belong on HDD or USB. This follows XeUnshackle's own warning to avoid flash changes on a temporary softmod.
