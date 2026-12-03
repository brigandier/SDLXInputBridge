# Game compatibility

[Brazilian Portuguese](game-compatibility.pt-BR.md)

Choose the XInput version and executable architecture listed for the game.
The notes describe profile features and built-in lighting presets. See the
[build guide](build.md) for build options and the [INI guide](configuration.md)
for controller settings.

| Game | XInput | Architecture | Profile | Notes |
| --- | --- | --- | --- | --- |
| A Way Out | 1.3 | x64 | Yes | PlayStation diagrams and button icons. Shared menus follow player one. Local co-op shows icons by controller family. Requires the ordinal-only build and Steam build 13095794. |
| Disney/Pixar Toy Story 3 Complete Edition | 1.4 | x64 | No | |
| Middle-earth: Shadow of Mordor | 9.1.0 | x64 | No | |
| Onimusha: Warlords | 9.1.0 | x64 | Beta | The first controller's RGB light follows health on Steam build 17777991. |
| Persona 5 Royal | 1.4 | x64 | Beta | Auto Find selects icons by controller family, including the Gamepad settings. On Steam build 15515071, the first controller's RGB light reacts to battle and exploration events. |
| Resident Evil 0 | 1.3 | x86 | Yes | The first controller's RGB light follows health and poison status on Steam build 17178773, including DualShock 4 and DualSense when SDL exposes RGB. |
| Sonic & All-Stars Racing Transformed | 1.3 | x86 | Yes | Routes supported Sony and Nintendo controllers through the bridge and uses the Sonic cyan default. Requires the ordinal-only build. |
| Sonic & SEGA All-Stars Racing | 1.3 | x86 | No | Sonic cyan default. |
| Sonic the Hedgehog 4 Episode I | 1.3 | x86 | No | Sonic cyan default. |
| Sonic the Hedgehog 4 Episode II | 1.3 | x86 | No | Sonic cyan default. |

## Sonic lighting

Cyan is the default RGB color for the first controller. DualSense uses cyan in
every slot and shows the player number with its separate indicators. DualShock 4
uses the standard player colors from slot two onward. The INI can override the
RGB color for any slot where SDL exposes color control.

## Profile setup

- **A Way Out.** Use `.\Build.ps1 -Profile a-way-out`.
- **Onimusha: Warlords.** Use `.\Build.ps1 -Profile onimusha-warlords`. The health light requires a controller with RGB support in SDL.
- **Persona 5 Royal.** Use `.\Build.ps1 -Profile persona5-royal`. Set Button Display to Auto Find in the game.
- **Resident Evil 0.** Use `.\Build.ps1 -Profile resident-evil-0`. The light bar indicates health with green, yellow, orange and red. Purple indicates poison.
- **Sonic & All-Stars Racing Transformed.** Use `.\Build.ps1 -Profile transformed`.
