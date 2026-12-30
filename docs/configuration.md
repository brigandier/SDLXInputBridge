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

## RGB recovery after reconnecting

The bridge remembers the latest requested RGB for each
connected bridge slot and periodically reapplies it while the game polls input.
This also covers a light reset without a reported disconnect. A fixed INI color
or `off` remains authoritative; recovery uses the latest profile color instead
of restarting the profile or restoring its initial color. Unsupported RGB
devices receive no RGB output.

Recovery respects SDL's five-second cache for identical LED requests, so it can
take several seconds after the device is ready. A fully disconnected device
gets fresh settings on reopening; its old RGB state is not inherited by a
replacement controller. Player indices and player-indicator assignments retain
their existing behavior. This does not provide runtime INI reloading.

## Built-in lighting defaults

All-Stars Racing and All-Stars Racing Transformed use cyan, magenta, yellow
and green for bridge slots one through four on SDL RGB-capable controllers.
DualSense player indicators remain separate from the RGB color.

Sonic 4 Episode I uses cyan for the first RGB controller and every DualSense
slot; additional DualShock 4 controllers retain their normal player colors.
Episode II uses cyan and orange for slots one and two, including Episode Metal;
other slots retain normal player lighting. These are fixed presets, not
character detection. The INI can override them.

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
Extra buttons act as sources for XInput or bridge shortcuts. Add `Extra` to
a digital XInput output key to add a second input while retaining the
primary binding. For example, `AExtra=paddle1` makes the right rear button on
a DualSense Edge also press A. `off` or `auto` clears the extra binding.

## Controller and game sections

For a fixed color in one game, set `Player1LED=#RRGGBB` in `[general]` in that game's INI. A game profile is used for behavior that needs game-specific logic.

Apply LED and rumble per controller using `[general.ps5]` or
`[general.054c-0ce6]`. Apply mappings using `[buttons.ps5]` or
`[buttons.054c-0ce6]`. The two four-digit hexadecimal numbers are USB vendor and
product IDs as reported by SDL. Families include `ps3`, `ps4`, `ps5`, `xbox360`,
`xboxone`, `switchpro`, `joyconleft`, `joyconright`, `joyconpair` and `gamecube`.

Xbox Series X|S devices identified by SDL as Xbox One use the `xboxone` family;
there is no separate `xboxseries` INI family. A generic Windows XInput route can
report a different Xbox family. The model-specific section is available when
SDL retains the device's vendor/product IDs.

The Series Share button uses the capture shortcut when SDL exposes it as
`misc1` and Steam is not managing that shortcut. XInput alone does not expose
Share, so its availability depends on the Windows backend and connection.

DualSense Edge uses the `ps5` family, while Xbox Elite and Elite Series 2 use
`xboxone` when identified in that family. SDL 3.4.16 has mappings for Edge rear
buttons and Fn buttons, and for the Elite's paddles. They can be remapped with
`paddle1` through `paddle4` when the active backend exposes them independently.
Onboard profiles or a generic XInput route may hide or duplicate those inputs.
Remapping assigns them to existing XInput outputs or bridge shortcuts; it does
not add extra buttons to the XInput API.

For a supported game use its profile ID, for example `[persona5-royal]` or
`[persona5-royal.buttons]`. They also accept family and model suffixes, such as
`[persona5-royal.ps5]` and `[persona5-royal.buttons.054c-0ce6]`. Options are
applied from general to family to model, then the same order within the game
profile. Capture destination, shortcut switches and DualSense boost are
process-wide settings read from the general and game sections without suffixes.
See [profile IDs and build targets](../src/profiles/profiles.json).

## Sonic 4 Episode II options

Controller slots one and two use fixed RGB colors: cyan (`#00CCEE`) and
orange (`#FFB252`). This also applies to Episode Metal. Slots three and four
retain their controller's normal player colors and indicators. The preset
requires RGB support reported by SDL and does not read character state.
Fixed/off `Player1LED` through `Player4LED` settings override it.

## Team Sonic Racing defaults

RGB-capable controllers use blue `#369CEF`, green `#66C440`, yellow `#F4C430`
and red `#E64545` in player slots one through four. DualSense player indicators
remain separate. An explicit INI LED value or `off` takes priority.

The beta Team Sonic Racing profile defaults PS5-family rumble to 125% when no
INI percentage is supplied. An explicit global, family, model or player
`RumblePercent` overrides it, including 100%. For example, the standard INI's
global `RumblePercent=100` keeps that value. Select 125 explicitly in a more
specific section if desired.

## Experimental haptic output

Source builds with `XINPUT_BRIDGE_HAPTICS=ON` support optional
`HapticFeedback=on|off` (`1|0` also accepted) and `HapticLowPercent=0..120`
in `[general]` and game profile sections. Defaults are off and 100.
Profile values override general values. See the
[haptic output guide](profiles/controller-haptics.md) and
[All-Stars 2010 settings](profiles/sonic-all-stars-racing.md) for contextual cues.

Starting with 1.0.5, Team Sonic Racing enables haptics by default on supported direct DualSense and Edge connections. Set `HapticFeedback=off` in `[team-sonic-racing]` to disable it.
