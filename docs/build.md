# Build

Use Visual Studio 2022 or Build Tools with the Desktop development with C++
workload, a Windows SDK, and CMake 3.21 or later. Add CMake to PATH or install
the Visual Studio CMake component.

```powershell
.\Build.ps1 -Architecture x86
.\Build.ps1 -Architecture x64
.\Build.ps1 -Architecture x64 -XInputVersion 1.4
.\Build.ps1 -Architecture x86 -XInputVersion 9.1.0
.\Build.ps1 -Architecture x64 -XInputVersion 9.1.0
```

The default target is x86 XInput 1.3. XInput 1.3 builds go to
`build/<architecture>/Release/xinput1_3.dll`. XInput 1.4 builds use
`build/<architecture>-1.4/Release/xinput1_4.dll`. XInput 9.1.0 builds use
`build/<architecture>-9.1.0/Release/xinput9_1_0.dll`. Pass `-BuildDirectory`
to override the path. Keep one build directory per architecture and version.

CMake downloads the SDL 3.4.16 archive and checks its pinned SHA-256. For
an offline build, pass the official extracted SDL source directory:

```powershell
.\Build.ps1 -Architecture x64 -SdlSource 'C:\source\SDL-release-3.4.16'
```

## Profiles by architecture and XInput version

Each build produces one DLL for its architecture and XInput version. It
includes all profiles that match that pair. Profiles activate in their own
game processes, so two games using the same pair can share the same DLL.

Use `-Profile generic` for a core-only build at any supported pair.
`-Profile <name>` selects the target pair from the profile definition and
includes every profile that matches that pair. See the
[game compatibility list](game-compatibility.md) for profile features.
Direct CMake builds use the same [profile definitions](../src/profiles/profiles.json).
Set `XINPUT_BRIDGE_PROFILE=generic` for a core-only CMake build.

## Sonic 4 launcher interface

XInput 1.3 x86 builds with compatible profiles expose `Sonic4ReadController`
at ordinal 101 and `Sonic4PadStreamW` at ordinal 102. These names remain
available in the ordinal-only variant. The game's XInput ordinals 2–5 retain
their existing behavior. Use `-Profile sonic4-episode1` or
`-Profile sonic4-episode2` to select this architecture and API pair.

The direct call returns the controller family in the high word and held
XInput buttons in the low word. Families are 0 for disconnected, 1 for Xbox,
2 for PlayStation, 3 for Nintendo and 4 for unknown. The first connected slot
provides the sample. Stick navigation uses a threshold of 18000.

The streaming callback runs in the 32-bit `rundll32.exe` host with redirected
stdin and stdout. It emits ASCII lines containing a family token, held buttons
and newly pressed buttons. Family tokens are `none`, `original`, `ps3`,
`nintendo` and `unknown`. Directional repeat starts after 325 ms and repeats
every 145 ms. Closing the input pipe terminates the callback. Each helper
process owns its controller handles, independently of the game process.

## Release packages

GitHub Releases has one release per bridge version, with two ZIP archives.

- `SDLXInputBridge-1.0.5-standard.zip` includes XInput 1.3, 1.4, and 9.1.0
  for both x86 and x64. It exports functions by name and ordinal.
- `SDLXInputBridge-1.0.5-ordinal-only.zip` includes XInput 1.3 for x86 and
  x64 and XInput 1.4 for x64. It exports XInput functions by ordinal.

Inside each ZIP, the folders identify the XInput DLL and architecture. For
example, use `xinput1_3/x64/xinput1_3.dll` for a 64-bit game that loads
`xinput1_3.dll`. Use the DLL name unchanged. Each archive also includes the
optional INI example, the MIT license, and the third-party notices.
`SHA256SUMS.txt` contains the archive checksums.

## DLL version information

Windows file properties show SDL XInput Bridge as the product, MANAWALUA (MWL)
as the company, and Brigandier in the credits. The default product version is
`1.0.5`. Use `-ProductVersion` to stamp another version.

```powershell
.\Build.ps1 -ProductVersion 1.0.5
```

`-XInputVersion` selects the Windows API and the DLL filename.

## PlayStation touchpad and screenshots

On DualShock 4 and DualSense controllers with a mapped touchpad, the touchpad
click sends XInput Back/Select. Share/Create requests one capture per press.
On supported Switch Pro and Joy-Con setups, the dedicated Capture button also
requests a capture. Microsoft Xbox controllers with a Share button mapped by
SDL use the same shortcut. These extra buttons use the bridge shortcut when
SDL reads the controller directly.
The bridge uses the game's Steam screenshot interface when available. If the
Steam overlay is active and the game exposes no screenshot interface, the bridge
uses Steam's default F12 screenshot shortcut. Keep that shortcut set to F12 for
this route. Other captures are saved as PNG in the Windows Pictures folder under
`SDL XInput Bridge`, using window capture on Windows 10 1903 or later.
The capture only targets the foreground window belonging to the game process.
The CMake option `XINPUT_BRIDGE_STEAM_F12_FIRST` makes the build try the
overlay shortcut first. A profile can select that order for its game.

## Steam overlay

Home/Guide toggles the Steam overlay by default on any controller with a Guide
button mapped by SDL. The game must be in the foreground with its overlay
enabled. The bridge leaves Steam Input's virtual controllers to Steam. Keep
Steam's Shift+Tab shortcut to close the overlay and to open it in games with
older Steamworks libraries.

Steam Input behavior varies by game and controller.

## XInput by ordinal

Use this option for games that require the ordinal-only package in the
[compatibility list](game-compatibility.md). The Steam overlay
can intercept named XInput exports even with Steam Input disabled. The
ordinal-only build exposes entries
2–5 for XInput 1.3 x86/x64 and XInput 1.4 x64. The x86 example writes
`build/x86-ordinal-only/Release/xinput1_3.dll`.

```powershell
.\Build.ps1 -Architecture x86 -OrdinalOnly
```

## Launcher integration

Launchers can check the optional [controller API](launcher-api.md) instead of
requiring a particular bridge hash. The API guide describes version negotiation,
legacy compatibility and module lifetime. The x86 XInput 1.3 binaries expose this separate launcher interface.

## DualSense vibration

Add `-DualSenseRumble` to boost weak impulses on DualSense gamepads. The
same multiplier applies to both motors and tapers to the original value at
full strength. This option can also be used with `-OrdinalOnly` and with
profile builds. The stronger curve takes precedence over a profile's weaker
gain when both are active.

## Experimental controller feedback

`XINPUT_BRIDGE_HAPTICS=ON` compiles the optional
[motor-to-haptic transport](profiles/controller-haptics.md) on x86 or x64.
It requires explicit INI activation. The default is OFF.

`XINPUT_BRIDGE_ALLSTARS2010=ON` adds the
[All-Stars 2010 contextual beta](profiles/sonic-all-stars-racing.md) on x86
XInput 1.3, including the shared transport and trigger components.
It requires compatible game profiles and MinHook. The default is OFF.

`XINPUT_BRIDGE_TSR_DINPUT=ON` builds the separate selective DirectInput
companion for [Team Sonic Racing](profiles/team-sonic-racing.md).
The default is OFF.

Release 1.0.5 includes the haptic transport in both archives and the All-Stars
beta in both x86 XInput 1.3 variants. Both require INI activation. The standard
archive includes the optional Team Sonic Racing filter under
`optional/team-sonic-racing/x64/`.
