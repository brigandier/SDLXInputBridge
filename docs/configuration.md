# Optional INI settings

[Brazilian Portuguese](configuracao.md)

Copy the [example INI](SDLXInputBridge.example.ini) beside the XInput DLL and
rename it to `SDLXInputBridge.ini`. Enable the lines you want by removing the
leading `;`. Restart the game after editing. The bridge runs without the file.
Use UTF-16 LE with a BOM for paths with characters outside your Windows code page.

## General settings

| Setting | Values and behavior |
| --- | --- |
| `RumblePercent` | `0` to `200`. Default `100`. Scales both main vibration motors for every player. `0` mutes them. |
| `Player1RumblePercent` to `Player4RumblePercent` | Same range. Overrides `RumblePercent` for that bridge slot within the section. |
| `DualSenseRumbleBoost` | `auto` preserves the DLL or profile default. `off` disables the boost. `mild` or `strong` boosts weak impulses on DualSense controllers. |
| `Player1LED` to `Player4LED` | `auto` uses the bridge or profile default, `#RRGGBB` sets an RGB color and `off` turns off RGB. Requires an RGB control exposed by SDL. A fixed color takes precedence over a profile's contextual RGB effects. |
| `Screenshot` | `on` or `off`. Enables the bridge's capture shortcut. Default `on`. |
| `SteamOverlay` | `on` or `off`. Enables the bridge's Guide shortcut for Steam. Default `on`. |
| `ScreenshotDirectory` | `auto` uses Windows Pictures → SDL XInput Bridge. Enter a full path such as `D:\Screenshots\Games` for files saved by the bridge. Steam captures still use the Steam library. |

A DualSense with separate player indicators defaults to a blue RGB lightbar for
every slot. The small LEDs follow the bridge's player number. The DualShock 4
uses SDL's blue, red, green and pink player colors. A game profile can supply
its own color for either controller.

## Remap buttons and triggers

In `[buttons]`, the key is the output given to the game and the value is the SDL
input. Supported outputs are `A`, `B`, `X`, `Y`, `Back`, `Start`, `LS`, `RS`,
`LB`, `RB`, `DpadUp`, `DpadDown`, `DpadLeft` and `DpadRight`.
`Guide` and `Screenshot` remap the bridge shortcuts. `LT` and `RT` accept
`lefttrigger`, `righttrigger`, `auto` or `off`.

Use `auto` for the built-in assignment and `off` to disable an output. SDL button
names include `a`, `b`, `x`, `y` (bottom, right, left, top), `back`, `guide`,
`start`, `leftstick`, `rightstick`, `leftshoulder`, `rightshoulder`, `dpup`,
`dpdown`, `dpleft`, `dpright`, `touchpad`, `misc1` to `misc6` and
`paddle1` to `paddle4`. Hardware determines which inputs SDL exposes.
Unrecognized settings keep the preceding value. A gameplay button unavailable
on the attached pad falls back to its built-in input. In a conflict, gameplay
takes precedence over shortcuts, and Guide takes precedence over capture.

```ini
[buttons.ps5]
Back=back
Screenshot=touchpad

[buttons.045e-0b12]
Y=misc1
Screenshot=y
```

The first block uses Share/Create as Back on DualSense. The second sends Xbox
Series Share as Y and puts capture on the top face button for that model.
Extra buttons act as sources for XInput or bridge shortcuts.

## Controller and game sections

For a fixed color in one game, set `Player1LED=#RRGGBB` in `[general]` in that game's INI. A game profile is used for behavior that needs game-specific logic.

Apply LED and rumble per controller using `[general.ps5]` or
`[general.054c-0ce6]`. Apply mappings using `[buttons.ps5]` or
`[buttons.054c-0ce6]`. The two four-digit hexadecimal numbers are USB vendor and
product IDs as reported by SDL. Families include `ps3`, `ps4`, `ps5`, `xbox360`,
`xboxone`, `switchpro`, `joyconleft`, `joyconright`, `joyconpair` and `gamecube`.

For a supported game use its profile ID, for example `[persona5-royal]` or
`[persona5-royal.buttons]`. They also accept family and model suffixes, such as
`[persona5-royal.ps5]` and `[persona5-royal.buttons.054c-0ce6]`. Options are
applied from general to family to model, then the same order within the game
profile. Capture destination, shortcut switches and DualSense boost are
process-wide settings read from the general and game sections without suffixes.
See [profile IDs and build targets](../src/profiles/profiles.json).
