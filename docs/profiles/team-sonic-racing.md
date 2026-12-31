# Team Sonic Racing

[Brazilian Portuguese](team-sonic-racing.pt-BR.md) · [Compatibility list](../game-compatibility.md)

## Status and requirements

Beta controller integration for Steam AppID 785260, Windows x64, XInput 1.3
standard, with `GameApp_PcDx11_x64Final.exe`. The profile verifies the supported
executable layout before attaching its controller API integration. Other layouts
require separate validation.

The profile preserves a working upstream XInput provider. When that provider
reports a disconnected slot without entering the bridge, it can recover the
matching SDL slot for input, capabilities and vibration. The game's separately
resolved XInput 9.1.0 vibration function uses the same recovery path. When
input has confirmed a direct SDL owner, vibration stays with that slot even
if the native provider reports another controller at the same index. A stop
request follows the same owner; a disconnected owner receives no output.

When a direct Xbox and another controller family share the game, the bridge uses SDL player order for input, capabilities and vibration. Steam-managed devices retain provider routing. The remaining players keep their slots after one disconnects. Local multiplayer with mixed hardware remains experimental.

## Installation and upgrades

Close the game and copy only `xinput1_3/x64/xinput1_3.dll` from the **standard**
archive beside `GameApp_PcDx11_x64Final.exe`. Keep your existing INI. For
direct SDL input, disable Steam Input for this game.

If you installed the bridge's optional `dinput8.dll` from an earlier release,
move it outside the game folder. Leave other mods and Windows files in place.
If another component already handles DirectInput, the bridge leaves that route
alone and duplicate input may remain.

## How the filter works

Starting in 1.0.6, the bridge filters the DirectInput list in the same DLL.
Each enumeration filters at most one matching device per confirmed SDL player
slot, up to four slots. Keyboards, mice and unmatched controllers remain
available. Identical models can share vendor and product IDs, and some adapters
omit them.

Menu input and race vibration were confirmed with one DualSense Edge on the
single-DLL candidate. **Local multiplayer still needs physical testing**,
including independent vibration for each player.

## Build from source

```powershell
cmake -S . -B build/tsr -G "Visual Studio 17 2022" -A x64 -DXINPUT_BRIDGE_PROFILE=team-sonic-racing
cmake --build build/tsr --config Release --target xinput1_3
```

## Vibration and settings

The supported profile defaults to 125% rumble for the SDL PS5 family, including
DualSense and Edge, and 100% for other families. Every explicit INI
`RumblePercent` value takes priority, including `[general] RumblePercent=100`.
Family, model and player precedence remains as described in the
[INI guide](../configuration.md). This is a rumble gain setting, not a physical
force measurement.

Starting in 1.0.5, experimental haptics default to on for supported direct
DualSense and Edge connections in this profile. Other controllers use SDL
rumble. The optional INI can restore conventional vibration on the next launch:

```ini
[team-sonic-racing]
HapticFeedback=off
```

Source builds need `-DXINPUT_BRIDGE_HAPTICS=ON` for this feature. See the
[haptic guide](controller-haptics.md) for transport requirements.
