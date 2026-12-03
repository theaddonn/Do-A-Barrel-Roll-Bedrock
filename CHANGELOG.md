# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Android client for [LeviLauncher](https://github.com/LiteLDev/LeviLaunchroid) (`arm64-v8a`, Minecraft 1.26.60 to 1.26.6x), by Light ([#1](https://github.com/theaddonn/Do-A-Barrel-Roll-Bedrock/pull/1)). It is released as `DoABarrelRoll.levipack` and has on-screen flight buttons, touch look sensitivity and a settings page in the launcher's mod menu. Thrust, the horizon and the server mod features are Windows only.
- Pack icon (by Mizeno, from the Java mod), used as the package logo.

### Changed

- Updated to Minecraft 1.26.60: the Windows client needs 1.26.60.5 and LeviLamina 26.60.12, the server mod Bedrock Dedicated Server 1.26.60.6 and LeviLamina 26.60.12.
- The server mod is installed to `mods/DoABarrelRoll` instead of `plugins/DoABarrelRoll`, like LeviLamina itself since 26.60. Move `config/config.json` over when updating by hand.
- The lip package manifest is now `lip.toml`, with one variant for both sides like LeviLamina: `lip install github.com/theaddonn/Do-A-Barrel-Roll-Bedrock` installs the client build on a client and the server build on a server, without `#client` or `#server`.
- The mod's own packets between client and server are marked optional, so LeviLamina 26.60 does not disconnect players when only one side has the mod.
- The config keeps keys it does not know when it is saved, so it can be shared between Windows and Android. It is also no longer rewritten when nothing changed, and is written through a temporary file.
- The flight logic and the config moved to `src/common` and are shared by both platforms; the Windows sources moved from `src/mod` to `src/levilamina`.

## [0.2.0-mc26.51] - 2026-10-19

### Added

- Server variant for Bedrock Dedicated Server (LeviLamina server) with client/server networking: thrust on remote servers, other players see your roll, server-controlled config (`allowThrusting`, `forceEnabled`, `forceInstalled`, `maxThrustSpeed`).
- Activation modes (vanilla, triple jump, hybrid, hybrid toggle). Triple jump is untested against the server-side glide start.

### Fixed

- Third-person model orientation through loops.
- Thrust particles now also spawn at cruise speed.

## [0.1.0-mc26.51] - 2026-10-18

### Added

- First public Windows x64 client release for Minecraft Bedrock 1.26.51.01 and LeviLamina 26.51.6.
- Full pitch, yaw and roll elytra flight, with smoothing, banking and optional automatic righting.
- Camera roll in first and third person, and player model roll in third person.
- Horizon line and momentum-based mouse mode with a moving crosshair.
- Thrust with campfire smoke particles, in singleplayer and worlds you host.
- Keyboard keys (bindable in the controls screen) and Xbox controller support.
- On-screen messages when toggling the mod or thrust.
- A lip v3 client package manifest that keeps `config.json` across updates.
