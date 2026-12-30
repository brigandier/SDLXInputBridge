# Experimental controller haptics

[Brazilian Portuguese](controller-haptics.pt-BR.md) · [INI settings](../configuration.md)

This source option converts XInput motor requests into procedural actuator
signals on supported direct DualSense and Edge connections. Build with
`-DXINPUT_BRIDGE_HAPTICS=ON`; the default is OFF. Release 1.0.3 includes this option in both archives.

Starting with 1.0.5, Team Sonic Racing enables haptics by default on supported direct DualSense and Edge connections. Set `HapticFeedback=off` in `[team-sonic-racing]` to disable it.

To enable it generally, use the optional INI:

```ini
[general]
HapticFeedback=on
HapticLowPercent=100
```

A game profile section can override those two settings. `HapticFeedback`
accepts `on|off` or `1|0`. `HapticLowPercent` ranges from 0 to 120 and adjusts
the lower-frequency component. `RumblePercent` still scales the game's motor
request first; zero disables that player's output.

The USB route requires a four-channel controller render endpoint in the same
device container as the controller. Its two speaker channels stay silent.
The Bluetooth route writes controller haptic reports to the matching HID path.
Both paths require an identified direct Sony device. Adapters and virtual
controllers need their own validation.

The bridge falls back to SDL rumble when a qualified haptic route is unavailable.
Each slot owns its worker; disconnection releases that generation. Output
requires the game to be focused, active ownership and recent polling. The
Bluetooth worker has bounded retries for transient failures. Workers and hooks
retain their provider for the process lifetime; hot unloading is unsupported.

Signals come from the game's requested motor strengths. A game-specific profile
can add contextual cues. This base conversion cannot infer a race, pause,
collision or item event from the XInput strengths alone. See the
[All-Stars 2010 profile](sonic-all-stars-racing.md) for contextual beta effects.

USB, dongle and Bluetooth behavior depends on the available HID and audio
interfaces. Connection recovery, multiplayer and the feel of simultaneous
effects remain beta validation areas.
