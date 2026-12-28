# Game compatibility

[Brazilian Portuguese](game-compatibility.pt-BR.md)

Use **standard** by default. Choose **ordinal-only** where the table requires
it, together with the listed XInput version and executable architecture.
Standard supports both named and ordinal imports. See the
[technical reference](compatibility.md#standard-and-ordinal-only-exports).

Unlisted games may work with the base bridge without a profile, but require
testing by the user. A profile adds game-specific controller features; it is
not a prerequisite for base input and vibration. Beta integrations may have
limited event or build coverage.

Notes list game-specific controller additions. Shared shortcuts, ordinary
vibration, and fixed lighting defaults are documented in the
[INI guide](configuration.md). Detailed integrations have their own feature page.

| Game | XInput | Architecture | Export mode | Profile | Notes |
| --- | --- | --- | --- | --- | --- |
| A Way Out (Steam) | 1.3 | x64 | ordinal-only | Yes | PlayStation icons and diagrams, including mixed-controller local co-op. [Features and setup](profiles/a-way-out.md). |
| Disney/Pixar Toy Story 3 Complete Edition | 1.4 | x64 | standard | No | |
| Middle-earth: Shadow of Mordor | 9.1.0 | x64 | standard | No | |
| Onimusha: Warlords (Steam) | 9.1.0 | x64 | standard | Beta | Player-one RGB follows health on build 17777991; requires SDL RGB support. |
| Persona 5 Royal (Steam) | 1.4 | x64 | standard | Beta | Controller-family Auto Find and dynamic RGB for battle and exploration. [Features and setup](profiles/persona-5-royal.md). |
| Resident Evil 0 (Steam) | 1.3 | x86 | standard | Yes | Player-one RGB follows the active character's health and poison status on build 17178773. Requires SDL RGB support, including compatible DualShock 4 and DualSense connections. |
| Sonic & All-Stars Racing Transformed | 1.3 | x86 | ordinal-only | Yes | Routes supported Sony and Nintendo controllers through the XInput bridge. |
| Sonic & SEGA All-Stars Racing (2010) | 1.3 | x86 | standard | Beta (source) | The public build includes base controller support and per-player RGB presets. Contextual haptics and trigger cues are opt-in source beta features. [Features and setup](profiles/sonic-all-stars-racing.md). |
| Team Sonic Racing (Steam) | 1.3 | x64 | standard | Beta (source) | SDL slot recovery for input and vibration, with an optional selective DirectInput companion. [Features and setup](profiles/team-sonic-racing.md). |
| Sonic the Hedgehog 4 Episode I | 1.3 | x86 | standard | Yes | Controller input and family detection for the modified launcher. [Launcher API](launcher-api.md). |
| Sonic the Hedgehog 4 Episode II | 1.3 | x86 | standard | Yes | Controller input and family detection for the modified launcher. [Launcher API](launcher-api.md). |

## Release availability

The public release is **1.0.2**. Its x86 XInput 1.3 DLLs include the Sonic 4
modified-launcher readers. Follow the package's integration instructions when a
translation or launcher package pins a specific DLL.

## Building profiles

Compatible profiles are included by architecture and XInput version. To build
from source, see the [build guide](build.md#profiles-by-architecture-and-xinput-version).
The profile shortcut selects the corresponding target; for example,
`.\Build.ps1 -Profile resident-evil-0` or `-Profile onimusha-warlords`.
For Resident Evil 0, health colors are green, yellow, orange and red; poison is purple.
