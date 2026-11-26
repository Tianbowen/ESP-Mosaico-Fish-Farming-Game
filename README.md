# fish_farm

> This repository is the standalone `projects/fish_farm` game project. To build it
> with the ESP-Mosaico Vibe workspace, place it at `projects/fish_farm` or clone
> the workspace and add this project under `projects/`. The commands below assume
> that workspace layout.

A 480x480 pixel-art arcade game. A blocky clownfish swims through a reef, eats
smaller fish and falling food pellets, and accumulates score. The visual language
is deliberately coarse: every fish, bubble, plant, shell and pellet is drawn from
one 8-pixel block grid, in the spirit of a classic falling-block game.

## Gameplay

- Small fish enter from the left or right at random heights and swim across.
- Tilt the board (IMU) or drag on the screen to steer the clownfish.
- Touch the top edge, press `W`/Space on Host, or use the feed action to drop three
  bright food pellets. A sharp accelerometer pitch spike from rest also feeds.
- Touch a small fish for 10-25 points; catch a pellet for 5 points.
- There is no save file or start screen: the game is playable immediately.
- The HUD is drawn directly over the reef; there is no separate opaque top bar.

From the workspace root:

```sh
python mosaico.py game sim --project projects/fish_farm
python mosaico.py game sim --project projects/fish_farm --headless --frames 300
python mosaico.py game build --project projects/fish_farm
python mosaico.py iris system-update --project projects/fish_farm
```

Host keyboard fallback: `A`/`D` steer, `W`/Space feeds, `P` pauses, `Enter`
restarts. Touch/pointer drag steers, and a fresh press in the top strip feeds.

Run `python mosaico.py recover` before first installation on a blank or unverified
device. New applications, changed layouts or external resources use
`iris system-update`. The immutable Vibe Mode partitions and OTA routing are
already configured; the engine starts Iris and accepts the image after its first
frame. USB High-Speed remains owned by Iris. Physical input/display behavior
still requires device validation after Host checks.

To add an Iris UART link, run from the generated project directory with ESP-IDF
activated:

```sh
idf.py -B build-uart -D SDKCONFIG_DEFAULTS=sdkconfig.uart.defaults build
```

For USB Serial/JTAG, replace `uart` with `usj` in the build directory and overlay
filename. The game CMake helper loads its base defaults before the selected
overlay. These optional overlays retain the default transports. UART uses the
UART0 console pins at 115200 baud. Separate build directories keep each generated
`sdkconfig` independent; changing defaults does not override an existing config.

- `components/app_game`: pure C state and gameplay rules, no graphics dependency.
- `components/app_game_runtime`: Engine input/lifecycle adapter, rendering and JSON.
- `components/app_game_runtime/private/game_config.h`: identity, pixel dimensions
  and tick frequency; never included by another component.
- `main/game_entry.c`: selects the adapter for the unchanged Engine module ABI.
- `game.sim.json`: explicit list of the same sources used by the Host module.

Dependencies flow `main -> app_game_runtime -> app_game`, with the Engine as a
platform dependency of the runtime. The model never depends on its caller or on
rendering. Public headers live under each component's `include/`; internal state
and configuration stay private. Component READMEs document contracts and usage.

Keep new application components cohesive and prefixed `app_`; keep dependencies
acyclic and entry points limited to composition/startup. Exchange handles and
value snapshots, never extern business globals or private structures. Keep public
API comments within three lines; put detailed contracts in the component README
and document units/ranges beside fields. Add an
abstraction only when a concrete independent responsibility requires it.
Third-party code retains upstream names. Pins and workspace overrides live in
`main/idf_component.yml` and the root CMake configuration. Apply local patches in
a dedicated dependency checkout selected by `override_path`; never edit
`managed_components/` in place. The prefix hook checks naming;
code review and behavior tests establish architectural and API correctness.

Git, editor and hook entry files stay at the root; format rules, project policy
and hook setup instructions live in `tools/quality/`.

Host state exposes `phase`, `tick`, `score`, `fish_eaten`, `food_eaten`,
`player_x`, `player_y`, `fish`, `food`, `tilt_x`, `tilt_y`, `feed_flash`,
`pointer_down` and `state_hash` for automation. Touch/pointer input records
coordinates without drawing a cursor. Pause/resume/reset and the feed action are
wired for Host controls and replay. Add each new input behavior to the shared
model and map it from the device and Host adapters.

Host needs a C compiler and Pillow, and uses the same C renderer as firmware.
Firmware needs the pinned workspace ESP-IDF and initialized BSP and utils.
The CLI downloads the pinned Engine tools and Registry runtime on demand, and
prepares missing Board Manager code before compiling; no manual `idf.py bmgr`
step is needed. Existing product Board configurations are checked and preserved.
Before using any other Raylib API, check the engine's supported public headers.
