<img src="resources/pack_icon.png" alt="Do a Barrel Roll icon" width="96" align="right">

# Do a Barrel Roll (Bedrock)

A port of [Do a Barrel Roll](https://codeberg.org/enjarai/do-a-barrel-roll) by enjarai to Minecraft Bedrock Edition. It adds full pitch, yaw and roll to elytra flight. On Windows it is a [LeviLamina](https://github.com/LiteLDev/LeviLamina) client mod, on Android a native mod for [LeviLauncher](https://github.com/LiteLDev/LeviLaunchroid).

## Compatibility

| Platform | Component                     | Version                                      |
| -------- | ----------------------------- | -------------------------------------------- |
| Windows  | Minecraft Bedrock for Windows | 1.26.60.5                                    |
| Windows  | LeviLamina                    | 26.60.12 (client)                            |
| Android  | Minecraft Bedrock for Android | 1.26.60 to 1.26.6x, 64-bit ARM (`arm64-v8a`) |
| Android  | LeviLauncher                  | a version with the mod menu                  |
| Android  | Android                       | 9 or newer                                   |

The Android build is tied to those game versions: the launcher only offers it for 1.26.6x. It was checked against 1.26.60.29 and 1.26.63.1. On any build the mod first looks for the game functions it uses by signature, and for game code that shows most of the data it reads is where it expects it (everything that has moved between game versions so far). If anything is missing it hooks nothing and stays off, and the reason is written to logcat under the tag `DoABarrelRoll`. Minecraft 1.26.70 is refused that way.

## Installation

### Windows

With [lip](https://github.com/LiteLDev/lip), from the game directory:

```
lip install github.com/theaddonn/Do-A-Barrel-Roll-Bedrock
```

Or download `Do-A-Barrel-Roll-Bedrock-client-windows-x64.zip` from the [releases](https://github.com/theaddonn/Do-A-Barrel-Roll-Bedrock/releases) and extract the `DoABarrelRoll` folder into `mods/`.

### Android

1. Install [LeviLauncher](https://github.com/LiteLDev/LeviLaunchroid).
2. Download `DoABarrelRoll.levipack` from the [releases](https://github.com/theaddonn/Do-A-Barrel-Roll-Bedrock/releases), import it in the launcher's mod manager and enable it.
3. Start Minecraft through LeviLauncher.

## Features

- Full pitch, yaw and roll while gliding, with smoothing, banking, automatic righting and momentum-based mouse.
- Camera roll and player model roll.
- Momentum widget HUD.
- Keyboard, mouse and controller support.
- Windows only: optional artificial horizon, optional thrust with smoke particles, and the [server mod](#server-mod) features.
- Android only: movable on-screen flight buttons, touch look sensitivity, and a settings page in the launcher's mod menu.

## Controls

### Windows

Keys are listed in the controls screen under the mod's name.

| Action                                                     | Default |
| ---------------------------------------------------------- | ------- |
| Toggle mod                                                 | I       |
| Yaw left / right                                           | A / D   |
| Thrust forward                                             | W       |
| Toggle thrust, pitch up/down, roll left/right, thrust back | unbound |

Controller (XInput):

| Input      | Action                |
| ---------- | --------------------- |
| Right stick | Roll and pitch       |
| LB / RB    | Yaw left / right      |
| RT / LT    | Thrust forward / back |

### Android

Look around on the touch screen to steer. While you fly, the mod shows its on-screen buttons; they can be moved, resized or hidden one by one in the launcher's HUD editor. Yaw left and yaw right are visible by default, the buttons for toggling the mod, pitch up/down and roll left/right are hidden.

With a keyboard, `I` toggles the mod and `A` / `D` yaw; the other actions are unbound. With a controller, the right stick rolls and pitches and the bumpers yaw. Keys are rebound in the mod's page of the launcher's mod menu, which also has every other setting.

## Configuration

The config is written on first start to `mods/DoABarrelRoll/config/config.json` on Windows and to `config/config.json` in the mod's own folder on Android. It uses the same layout as the Java mod. Main options:

| Option                                  | Default |
| --------------------------------------- | ------- |
| `general.mod_enabled`                   | `true`  |
| `general.controls.activation_behaviour` | `VANILLA` (or `TRIPLE_JUMP`, `HYBRID`, `HYBRID_TOGGLE`) |
| `general.controls.switch_roll_and_yaw`  | `false` |
| `general.controls.invert_pitch`         | `false` |
| `general.controls.momentum_based_mouse` | `false` |
| `general.controls.disable_when_submerged` | `true` |
| `general.hud.show_horizon`              | `false` |
| `general.banking.enable_banking`        | `true`  |
| `general.banking.banking_strength`      | `20.0`  |
| `general.banking.automatic_righting`    | `false` |
| `general.thrust.enable_thrust`          | `false` |
| `general.thrust.max_thrust`             | `2.0`   |
| `general.thrust.thrust_acceleration`    | `0.1`   |
| `general.thrust.thrust_particles`       | `true`  |
| `general.misc.enable_gamepad`           | `true`  |
| `general.misc.gamepad_deadzone`         | `0.15`  |
| `general.misc.thrust_allow_remote`      | `false` |
| `sensitivity.desktop` / `.controller`   | pitch 1.0, yaw 0.4, roll 1.0 |
| `sensitivity.camera_smoothing`          | pitch 1.0, yaw 2.5, roll 1.0 |

`general.hud`, `general.thrust`, `general.misc.thrust_allow_remote` and `general.misc.enable_easter_eggs` only exist on Windows. Android has these instead, all of them also in the launcher's mod menu:

| Option                    | Default | Meaning |
| ------------------------- | ------- | ------- |
| `sensitivity.touch`       | pitch 1.0, yaw 0.4, roll 1.0 | Sensitivity of touch look gestures |
| `android.touch_buttons`   | `true`  | Show the on-screen flight buttons while flying |
| `android.button_opacity`  | `70.0`  | Opacity of those buttons in percent, 10 to 100 |
| `android.keybinds.toggle_enabled` | `37` (I) | Android key code, `0` for unbound |
| `android.keybinds.yaw_left` / `.yaw_right` | `29` (A) / `32` (D) | |
| `android.keybinds.pitch_up` / `.pitch_down` / `.roll_left` / `.roll_right` | `0` | |

A config can be copied from one platform to the other. Each platform ignores the other's keys and leaves them in the file, so nothing is lost when it saves. On Android a config that cannot be parsed is set aside as `config.json.invalid` and the defaults are used.

## Thrust limitation

Bedrock movement is server-authoritative. Thrust only works in singleplayer, in worlds you host, or on servers running the server mod with `allowThrusting`, where the server accepts the client's position. On other remote servers thrust is disabled. Setting `general.misc.thrust_allow_remote` forces it on, which causes rubber-banding.

## Server mod

A second build of the same project runs on Bedrock Dedicated Server 1.26.60.6 with LeviLamina 26.60.12 (server). It is optional; clients without it are unaffected, and the client mod works on vanilla servers as before.

With the server mod and the client mod, players get:

- Thrust on remote servers, if the server allows it. The server accepts the thrusting client's position instead of rubber-banding it.
- Other players see your roll.
- Server-controlled config: thrust can be allowed, the mod can be forced on, and players can be kicked if they lack the mod.

Install with lip, from the server directory: `lip install github.com/theaddonn/Do-A-Barrel-Roll-Bedrock`, or extract `Do-A-Barrel-Roll-Bedrock-server-windows-x64.zip` into the server directory so that `mods/DoABarrelRoll` exists. The config is `mods/DoABarrelRoll/config/config.json`:

| Option             | Default | Meaning                                                              |
| ------------------ | ------- | -------------------------------------------------------------------- |
| `allowThrusting`   | `false` | Allow clients to use thrust                                          |
| `forceEnabled`     | `false` | Force the mod on for clients                                         |
| `forceInstalled`   | `false` | Kick players that do not complete the handshake                      |
| `installedTimeout` | `400`   | Ticks after joining to wait for the handshake before kicking (`forceInstalled`) |
| `maxThrustSpeed`   | `8.0`   | Largest velocity in blocks per tick accepted from a thrusting client, `0` for unlimited |

Operators ignore `forceEnabled` and may always thrust. Clients detect the server mod through its `/doabarrelroll` command and then talk over LeviLamina runtime packets, so vanilla servers never receive a custom packet.

## Not ported

- In-game config screen on Windows (edit the JSON file). On Android the launcher's mod menu has one.
- In-game editing of the server config.
- On Android: thrust and its particles, the artificial horizon, and everything that needs the server mod (your roll is not sent to other players, and a server cannot configure or require the mod).

## Building

Requires [xmake](https://xmake.io). On Windows:

```
xmake f -y -p windows -a x64 -m release
xmake
```

Pass `--target_type=client` (default) or `--target_type=server` to `xmake f` to pick the variant. The built mod is in `bin/DoABarrelRoll`.

For Android, with the Android NDK (CI uses r28c) and Python 3, on any host:

```
xmake f -y -p android -a arm64-v8a -m release --toolchain=ndk --runtimes=c++_shared --ndk=/path/to/android-ndk --ndk_sdkver=28
xmake
```

This builds `bin/android/DoABarrelRoll.so` and packs it into `bin/android/DoABarrelRoll.levipack`.

The sources are split by platform: `src/common` is the engine-independent flight logic and config shared by both, `src/levilamina` the Windows client and server, `src/android` the Android client. The Android signatures and offsets are in `include/android/dabr`, with notes on what to redo after a game update.

## License

GPL-3.0, like the original mod. Credit for Do a Barrel Roll goes to [enjarai](https://codeberg.org/enjarai); the icon is by Mizeno, from the original mod. The Android port is by [Light](https://github.com/RadiantByte).
