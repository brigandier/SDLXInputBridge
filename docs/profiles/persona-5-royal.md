# Persona 5 Royal (Steam)

[Brazilian Portuguese](persona-5-royal.pt-BR.md) · [Compatibility list](../game-compatibility.md)

## Requirements and status

**Beta profile** for Steam build **15515071**, `P5R.exe`, Windows x64,
XInput 1.4. Use **standard** with the `persona5-royal` profile included.
Executable-dependent integrations check the supported layout before activating.
Other builds and event sequences need separate validation.

## Controller icons

Set the game's button display option to **Auto Find**. The profile uses the
controller family reported through the bridge to select the game's existing
icons, including the Gamepad settings list and menu prompts.

| SDL controller family | Game icon set |
| --- | --- |
| PS3 or PS4 | DualShock 4 |
| PS5, including identified DualSense Edge devices | DualSense |
| Switch Pro or Joy-Con | Nintendo Switch |
| Xbox 360, Xbox One or Xbox Series X\|S | Xbox |

Identification depends on the active input route. Steam Input may expose a
virtual controller; its layout must still be configured correctly. The profile
does not supply missing physical inputs or guarantee identification when the
device's original family is unavailable.

## Dynamic RGB

The effects below are implemented in the beta profile for **player one** and
require RGB control exposed by SDL, including supported DualShock 4 and
DualSense connections. Event coverage remains beta; implemented effects do not
imply that every encounter or controller connection has been validated.

### Battle

| Event | Light effect |
| --- | --- |
| Character command turn | Slow pulse in the current character's color. |
| Between identified commands | Returns to the game's red baseline when no higher-priority cue is active. |
| Baton Pass | Blends the outgoing and incoming characters' colors. |
| Supported Showtime events | Alternates the two performers' colors briefly. |
| Hold Up | Dim white while waiting for a choice. |
| All-Out Attack impact | White cue at the observed impact. |
| Victory | Gold cue. |
| Futaba support | Green cue. |
| Weakness hit | Element-colored cue for recognized hits. |
| Battle opening | Red-orange for a party ambush; amber when the party is surprised. |

| Character | Turn color |
| --- | --- |
| Joker | Red |
| Ryuji | Yellow |
| Morgana | Blue |
| Ann | Pink |
| Yusuke | Cyan |
| Makoto | White |
| Haru | Purple |
| Akechi | Gray |
| Violet | Blue-violet |

### Exploration

| Situation | Light effect |
| --- | --- |
| Daily-life areas | Seasonal colors: spring pink, summer yellow, autumn orange, winter blue. |
| Palace security below 40% | Yellow. |
| Palace security from 40% to 69% | Orange. |
| Palace security at 70% or higher | Alternating red and blue flashes. |
| Mementos | Purple baseline. |
| Nearby detected Reaper in Mementos | Dark-red pulse. |
| Velvet Room | Blue, changing to red while the fusion alarm flag is active. |
| Detected fusion-alarm notification outside the Velvet Room | Brief orange cue; a purple pulse in Mementos while the notification is detected. |

Temporary cues take priority over turn or exploration colors. If a supported
state cannot be identified, the reader falls back to the red baseline rather
than inferring a game event.

## Vibration and configuration

The profile provides a two-motor gain adjustment for the primary DualSense,
including supported Steam identity information. Shared build and INI settings
can override that gain. This is conventional vibration; adaptive-trigger
effects are not implemented by this profile.

Keep `Player1LED=auto` to allow dynamic RGB. A fixed color or `off` in the
INI takes priority over the profile. See the [INI guide](../configuration.md)
for model-specific settings and `[persona5-royal]` sections.

For source builds, use `.\Build.ps1 -Architecture x64 -Profile persona5-royal`.
The public controller profile is separate from any translation package or
private combined translation build. See the [scope policy](../architecture.md).
