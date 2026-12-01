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

For XInput 1.3 x86/x64 and XInput 1.4 x64 games that import by ordinal only,
an optional build keeps ordinals 2–5 and omits their export names. See the
[build instructions](build.md#xinput-by-ordinal).

## Controller routing

SDL's gamepad mapping determines which devices the bridge can use.
Face buttons follow physical position. The build uses Windows HIDAPI and
XInput backends. Steam Input can expose a virtual controller alongside the
physical controller.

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
