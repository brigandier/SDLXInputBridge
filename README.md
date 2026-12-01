<p align="center">
  <img src="docs/assets/logo.png" width="200" alt="SDL Bridge logo: a gamepad connected to three circuit traces">
</p>

# SDL XInput Bridge

**A Windows DLL that connects XInput games to the SDL3 gamepad API.**

[Brazilian Portuguese](docs/README.pt-BR.md) · [Game compatibility](docs/game-compatibility.md) · [INI settings](docs/configuration.md) · [Build guide](docs/build.md)

## What it does

SDL XInput Bridge lets Windows games with XInput use a wider range of SDL3
gamepads, including modern controllers. The game calls the bridge as its XInput
DLL. SDL3 reads the controller, and the bridge returns the input in the format
the game expects.

```text
Windows game  →  XInput DLL  →  SDL3  →  Controller
```

The project aims to let compatible games use these controllers directly from
the game folder, without requiring a separate remapper or Steam Input. Some
games with limited DirectInput support can also benefit from a profile when
they have a usable XInput path. Profiles keep game-specific behavior, such as
controller icons or contextual lighting, in the game that needs it.

## Features

- **Input and local multiplayer** — buttons, D-pad, sticks, triggers, up to four controller slots, and reconnection.
- **Controller feedback** — two-motor vibration, optional DualSense rumble boost, and RGB controls where SDL exposes them.
- **Optional INI** — remap buttons and triggers, adjust shortcuts, and configure settings by controller model or game profile.
- **In-game shortcuts** — take screenshots through Steam or save them as local PNG files, and toggle the Steam overlay with Guide.

## Get started

1. Find the XInput version and architecture used by your game in the [game compatibility list](docs/game-compatibility.md) or the [technical reference](docs/compatibility.md).
2. Open **Releases** and download the `standard` ZIP under **Assets**. Use `ordinal-only` when the compatibility list calls for it.
3. Inside the ZIP, find the folder matching the game's XInput DLL and architecture. Close the game and place that DLL beside the executable that loads XInput. Keep a copy of any existing DLL with the same name.
4. Start the game. To customize the bridge, copy the included INI example beside the DLL as `SDLXInputBridge.ini`.

Each ZIP contains the DLL variants for its export mode, the optional INI example,
and the license notices. SDL3 is linked statically into each DLL. For source
builds, see the [build guide](docs/build.md).

## Source and license

The [core](src/core) owns shared controller behavior. [Profiles](src/profiles)
provide game-specific support. The [contribution guide](CONTRIBUTING.md)
describes the fork and pull request workflow.

[MIT License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Credits](CREDITS.md)
