# Compatibility

## XInput coverage

The bridge supports Windows games that load `xinput1_3.dll`, `xinput1_4.dll`,
or `xinput9_1_0.dll` from their application directory. Choose the DLL name
and architecture used by the executable. The 1.3 and 1.4 builds export this subset:

| Ordinal | Function |
| --- | --- |
| 2 | `XInputGetState` |
| 3 | `XInputSetState` |
| 4 | `XInputGetCapabilities` |
| 5 | `XInputEnable` |

The 9.1.0 build uses its own Windows ABI:

| Ordinal | Function |
| --- | --- |
| 2 | `XInputGetCapabilities` |
| 3 | `XInputGetDSoundAudioDeviceGuids` |
| 4 | `XInputGetState` |
| 5 | `XInputSetState` |

On the SDL route the legacy audio query reports empty GUIDs for connected
controllers. The native route delegates the query to Windows.

Games that import additional functions require matching exports and a
separate compatibility check. The XInput 1.4 build resolves SDL's own
XInput provider from the Windows system directory, independently of the
copy that the game loads.

## Untested games

Base controller support does not require a game-specific profile. An untested
game can work when it loads the local DLL, matches its architecture and XInput
version, and uses the implemented API. This is a compatibility target, not a
guarantee for every game. Imports outside the supported subset, other loaders,
or a different input path need their own compatibility check. A profile only
adds the controller integration needed by that game.

## Standard and ordinal-only exports

Start with the standard variant unless a verified compatibility entry requires
otherwise. It exports the supported XInput functions by both name and ordinal;
importing by ordinal alone does not require the ordinal-only variant.

For XInput 1.3 x86/x64 and XInput 1.4 x64, the ordinal-only variant keeps
ordinals 2–5 and removes their export names. It is an alternative for verified
loading or interception conflicts. First inspect imports and any dynamic
function lookups: callers that require the removed names cannot use it. Import
inspection establishes API requirements but does not by itself prove a loading
conflict or gameplay compatibility. See the
[build instructions](build.md#xinput-by-ordinal).

These export modes are selected at build time. An INI is read after the DLL
has loaded and cannot provide a reliable switch for the export table that the
Windows loader and other modules inspect during loading. Runtime forwarding
options do not replace the ordinal-only build. Keep the two artifacts separate.

## Controller routing

For family-specific drivers, adapters, layout suitability, and third-party
models, see the [controller compatibility guide](controllers.md).

Controllers from all PlayStation, Nintendo, and Xbox generations are within
the project's scope. Original classic controllers may need compatible USB
adapters or Windows drivers; reissues are evaluated as their actual USB or
Bluetooth devices. The bridge consumes SDL gamepads, so the device or adapter
must have a usable gamepad mapping. See
[SDL gamepad detection](https://wiki.libsdl.org/SDL3/SDL_IsGamepad) and
[mapping support](https://wiki.libsdl.org/SDL3/SDL_AddGamepadMapping).

Scope, SDL support, and physical validation are distinct. A controller with
fewer buttons or no analog sticks can still suit a compatible game, but missing
inputs, RGB, or vibration do not appear solely because it passes through the
bridge. Profiles and icon selection depend on the family actually reported by
SDL, including any identity retained by an adapter.

SDL's gamepad mapping determines which devices the bridge can use.
Face buttons follow physical position. The build uses Windows HIDAPI and
XInput backends. Steam Input can expose a virtual controller alongside the
physical controller.

### Xbox Series controllers

The bundled SDL 3.4.16 recognizes Xbox Series controllers, including Microsoft
USB ID `045e:0b12` and Bluetooth LE ID `045e:0b13`, within its Xbox One family.
They use the bridge's existing Xbox input, player-slot, and two-motor vibration
path without a Series-specific game profile. See the
[pinned SDL device list](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/controller_list.h#L348-L349).

SDL maps the Series Share button to `misc1` when its backend exposes it.
The bridge supports that capture input, but standard XInput does not carry
Share. Windows backend, connection, firmware, and Steam management can affect
its availability. This support does not imply trigger-motor effects or RGB
lighting on a standard Xbox Series controller. See the
[configuration guide](configuration.md#controller-and-game-sections) and
[SDL button definitions](https://github.com/libsdl-org/SDL/blob/release-3.4.16/include/SDL3/SDL_gamepad.h).

### DualSense Edge and Xbox Elite

DualSense Edge is recognized within SDL's PS5 family; Xbox Elite and Elite
Series 2 are recognized within its Xbox One family. They use the existing
controller paths and applicable family-specific profile features. Independent
rear-button access remains backend, firmware, and onboard-profile dependent;
see [remapping settings](configuration.md#controller-and-game-sections).

## Native input fallback

Set `SDL_XINPUT_BRIDGE_MODE=native` in the game process environment to forward
input and vibration to the system XInput provider.

## Installation

With the game closed, keep a copy of any existing XInput DLL with the same
name. Place the bridge DLL next to the executable that loads XInput. To restore the
previous setup, close the game and restore the saved DLL. If there was no
DLL there previously, remove the bridge DLL.

## Game reports

See the [game compatibility list](game-compatibility.md) for architecture,
XInput version, and profile features.

## References

The [Microsoft XInput documentation](https://learn.microsoft.com/en-us/windows/win32/xinput/xinput-versions)
describes the differences between XInput releases.

## Controller mappings

The bridge embeds the Windows mappings from a pinned SDL_GameControllerDB
snapshot. At SDL startup it adds entries for devices without an existing SDL
mapping. The embedded data runs through SDL's mapping parser, including any
button, axis, and adapter-specific bindings supplied by the database.

The SDL HIDAPI backends cover supported Switch Pro, Joy-Con, Nintendo Classic,
GameCube adapters and Wii-family devices, where their Windows connection is
readable. Wii and Wii U HIDAPI is enabled by the bridge by default. A controller
with fewer inputs can still work in games whose controls fit its layout.
Unmapped buttons, sticks and triggers remain unavailable to the game.
If a mapping explicitly binds an axis to digital buttons, the bridge preserves
that binding.
The standard build has no libusb backend. SDL 3.4.16's Switch 2 HIDAPI driver
requires it for USB and does not have Bluetooth support.
