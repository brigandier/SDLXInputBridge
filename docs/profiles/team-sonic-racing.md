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

## DirectInput selection

The optional `dinput8.dll` companion filters a DirectInput controller only when
the bridge confirms an SDL player slot with matching vendor and product IDs.
Keyboard, mouse and unconfirmed controllers retain their DirectInput route.
One enumeration claims at most one instance per matching slot, up to four slots.

Vendor/product IDs do not uniquely identify two identical physical controllers.
Missing IDs or unusual adapters can leave duplicate input. Keep this companion
specific to the supported game and verify mixed-controller setups separately.
A loaded DirectInput module alone does not identify the route used by a player.

## Build and setup

Release 1.0.5 includes this beta in standard x64 XInput 1.3. The optional filter is in
`optional/team-sonic-racing/x64/`. To build from source, use the following commands.

```powershell
cmake -S . -B build/tsr -G "Visual Studio 17 2022" -A x64 -DXINPUT_BRIDGE_PROFILE=team-sonic-racing -DXINPUT_BRIDGE_TSR_DINPUT=ON
cmake --build build/tsr --config Release --target xinput1_3 tsr_dinput8
```

With the game closed, back up existing input proxies before placing the matching
`xinput1_3.dll` and optional `dinput8.dll` beside the game executable. The filter
and bridge must be compatible builds. For direct SDL input, disable Steam Input
for this game. Confirm navigation and input before relying on vibration.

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
