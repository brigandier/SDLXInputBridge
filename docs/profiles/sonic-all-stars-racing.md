# Sonic & SEGA All-Stars Racing — contextual feedback

[Brazilian Portuguese](sonic-all-stars-racing.pt-BR.md) · [Compatibility](../game-compatibility.md)

## Status and build

Beta source integration for the supported Windows x86 XInput 1.3 executable
`Sonic & SEGA All-Stars Racing.exe`. Executable layout, code signatures and
the supported Metal Hangar R7 image fingerprint are checked before installing
event observers. Other builds keep base controller support.

`XINPUT_BRIDGE_ALLSTARS2010=ON` enables this beta at build time and includes
the shared haptic and trigger components. It requires matching game profiles
and MinHook 1.3.4. The option defaults to OFF. Use a separate development build;
the public 1.0.2 archives contain base input, vibration and RGB presets.

```powershell
cmake -S . -B build/allstars -G "Visual Studio 17 2022" -A Win32 -DXINPUT_BRIDGE_PROFILE=allstars2010 -DXINPUT_BRIDGE_ALLSTARS2010=ON
cmake --build build/allstars --config Release --target xinput1_3
```

Select the export mode required by the target package. Base game compatibility
uses standard; packages that require ordinal-only retain that ABI choice.

## INI activation

```ini
[allstars2010]
HapticPilot=on
HapticEvents=on
HapticLowPercent=100
TurboTriggerKick=off
TriggerFeedback=off
```

All activation switches default to off. With `HapticEvents=off`, `HapticPilot`
converts ordinary motor requests through the shared haptic transport. With events
enabled, the profile adds procedural cues for recognized game events:

| Event | Controller cue |
| --- | --- |
| Narration and Press Start events | Brief cue on player one. |
| Menu and individual selection changes | Short cue on the identified player's slot. |
| Accepted item pickup | Light impact when the local recipient is identified. |
| Local drifting | Continuous discrete texture while the recognized drift is active. |
| Turbo | Short impact, with an optional adaptive-trigger kick. |

Unresolved recipients receive no guessed effect. Ambiguous player IDs, P2–P4
selection, pickup feel and drift coverage still need gameplay validation.
The cues use native event identifiers and procedural signals.

## Trigger options

`TurboTriggerKick=on` enables a bounded kick of up to approximately 60 ms for
recognized turbo events. Continuous feedback requires `TriggerFeedback=on`.
`TriggerEffect=pulse|resistance|ramp` chooses the continuous effect.
`LeftTriggerPercent` and `RightTriggerPercent` range from 0 to 25; zero mutes
that side. These percentages are signal settings, not calibrated physical force.
`TriggerPowerReduction` is limited to 0–7 for the ramp mode.

Continuous trigger feedback starts during the recognized countdown and race.
Unknown race state, pause, lost focus and stale polling release the effects.
The independent timer retries releases while the process is alive.
Abrupt process termination cannot guarantee a final acknowledgement from hardware.

The [shared haptic transport](controller-haptics.md) handles direct DualSense
and Edge output. This beta targets direct DualSense and Edge for contextual
adaptive-trigger effects. Other controllers retain their supported SDL rumble.
Ordinary controls and rumble remain per slot.
Real Bluetooth recovery and mixed-controller multiplayer remain beta.
