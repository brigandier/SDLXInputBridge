<p align="center">
  <img src="docs/assets/logo.png" width="200" alt="SDL Bridge logo: a gamepad connected to three circuit traces">
</p>

# SDL XInput Bridge

**A Windows DLL that connects XInput games to the SDL3 gamepad API.**

[Brazilian Portuguese](docs/README.pt-BR.md) · [Game compatibility](docs/game-compatibility.md) · [Controller compatibility](docs/controllers.md) · [INI settings](docs/configuration.md) · [Build guide](docs/build.md)

## What it does

SDL XInput Bridge lets Windows games with XInput use a wider range of SDL3
gamepads, from classic to current controllers. The game calls the bridge as its XInput
DLL. SDL3 reads the controller, and the bridge returns the input in the format
the game expects.

The project considers controllers from all generations of PlayStation,
Nintendo, and Xbox, including compatible adapters and modern reissues.
Support depends on the specific device, adapter, Windows driver, connection,
and SDL gamepad mapping; inclusion in this scope is not a compatibility guarantee.
Older layouts can work in games whose controls fit the available inputs.

```text
Windows game  →  XInput DLL  →  SDL3  →  Controller
```

The project aims to let compatible games use these controllers directly from
the game folder, without requiring a separate remapper or Steam Input. Some
games with limited DirectInput support can also benefit from a profile when
they have a usable XInput path. Profiles keep game-specific behavior, such as
controller icons or contextual lighting, in the game that needs it.

Games not listed in the compatibility table may also work with the base bridge,
without a profile. Users must test those games themselves: the executable must
load the local DLL and match its architecture, XInput version, and supported
functions. An unlisted game is not a verified compatibility entry.

The bridge stays focused on controller support. Game audio, graphics, and
translation fixes belong in separate components. Existing integrations are
preserved while any separation is validated. A translation package may use a
separately maintained variant, outside standard bridge releases. See the
[architecture and scope policy](docs/architecture.md).

## Features

- **Input and local multiplayer** — buttons, D-pad, sticks, triggers, up to four controller slots, and reconnection.
- **Controller feedback** — two-motor vibration, optional DualSense rumble boost, and RGB controls where SDL exposes them.
- **Optional INI** — remap buttons and triggers, adjust shortcuts, and configure settings by controller model or game profile.
- **In-game shortcuts** — take screenshots through Steam or save them as local PNG files, and toggle the Steam overlay with Guide.

For additions specific to a game, follow the feature links in the
[compatibility table](docs/game-compatibility.md). Complex profiles have their
own feature and setup pages.

[Team Sonic Racing](docs/profiles/team-sonic-racing.md) uses **standard XInput 1.3 x64**. The beta profile filters duplicate input in the same DLL. When upgrading, remove only the old bridge companion from the game folder.

## Controller compatibility

See the [controller compatibility guide](docs/controllers.md) for common console
families, drivers, adapters, third-party models, and available input layouts.
It distinguishes device recognition from suitability for a game and links to
SDL sources for model-specific requirements.

## Get started

1. Find the XInput version and architecture used by your game in the [game compatibility list](docs/game-compatibility.md) or the [technical reference](docs/compatibility.md).
2. **Use `standard` by default.** Open **Releases** and download the `standard` ZIP under **Assets**. Choose `ordinal-only` only when the [game compatibility list](docs/game-compatibility.md) specifies it. The standard DLL already supports both named and ordinal imports.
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
