# Controller compatibility

[Brazilian Portuguese](controllers.pt-BR.md) · [README](../README.md) · [Game compatibility](game-compatibility.md)

The project considers every generation of PlayStation, Nintendo, and Xbox,
along with classic controllers, adapters, reissues, and third-party models.
This guide covers common families, not every supported device. The bridge
includes SDL **3.4.16** and community mappings, but does not install device drivers.

## Recognition and suitability for a game

A controller must be accessible to Windows and recognized through SDL's
gamepad interface. Recognition does not mean that its layout supplies every
command needed by a particular game. See [SDL gamepad detection](https://wiki.libsdl.org/SDL3/SDL_IsGamepad)
and [mapping support](https://wiki.libsdl.org/SDL3/SDL_AddGamepadMapping).

Use available inputs rather than console age to describe a layout:

| Layout | Examples | Game requirements to check |
| --- | --- | --- |
| Digital | Original PlayStation pad, NES, SNES, Mega Drive/Genesis | Whether D-pad and available buttons cover the commands. |
| One analog stick | Original Nintendo 64 pad | Whether the game also needs a separate camera stick or additional buttons. |
| Two analog sticks | PlayStation DualShock models, Xbox pads, GameCube, Switch Pro | Whether required buttons and trigger inputs are also available. |
| Specialized | Motion controllers, wheels, arcade sticks | Whether SDL exposes inputs appropriate for the game's control scheme. |

For example, a digital pad may suit a 2D platformer but lack movement and camera
inputs for a game designed around two sticks. The original PlayStation pad and
the PlayStation DualShock therefore belong to different layout categories.

These categories are guidance, not controller allowlists in game profiles.
Base input remains available to compatible SDL gamepads. Profiles adapt icons,
input routing, or feedback; RGB and vibration depend on the controller's exposed
capabilities. Remapping uses the [available INI options](configuration.md), not
an automatic conversion of every layout or motion sensor into two analog sticks.

## Drivers and connections on Windows

All devices need a working Windows driver. **No extra driver** below means the
normal Windows device driver is sufficient for the selected route; it does not
mean that the bridge replaces it. USB HID adapters often use Windows' built-in
driver. Requirements belong to the exact device, adapter, mode, and connection.

| Controller family | Connection or requirement |
| --- | --- |
| Original PlayStation / PS2 | Needs a compatible controller-to-USB adapter. A standard HID adapter may need no extra driver; other adapters require their own supported driver. SDL needs a usable gamepad mapping. |
| PS3 Sixaxis / DualShock 3 | Needs a compatible Windows driver and SDL setup. SDL cites DsHidMini as an alternative and implements a separate opt-in Sony `sixaxis.sys` path. Installing a driver alone does not select that SDL path. |
| PS4 DualShock 4 | Uses SDL's supported USB or Bluetooth HID route with working Windows USB/Bluetooth drivers. A separate Xbox-emulation application is not inherently required. |
| PS5 DualSense / Edge | Uses SDL's supported USB or Bluetooth HID route. Exposed RGB, vibration, and extra inputs depend on connection, firmware, and input route. |
| NES / SNES and similar original digital pads | Needs an appropriate USB adapter. Driver and mapping requirements depend on the adapter; USB reissues are separate devices and may already expose standard HID or XInput. |
| Original Nintendo 64 pad | Needs an N64-to-USB adapter. Standard HID adapters may work without an extra driver; other models need their own setup. One analog stick does not provide two-stick controls. |
| Original GameCube pad | Needs a compatible GameCube adapter. A generic PC/HID mode and a console-adapter mode can use different backends; verify the exact adapter and SDL route rather than assuming every adapter works in this build. |
| Wii Remote / Wii U Pro Controller | Depends on a supported Bluetooth device and the model-specific SDL route. The Wii U tablet GamePad is a different device and is not covered by this entry. |
| Switch Pro / Joy-Con | Uses the corresponding supported SDL USB/Bluetooth route. Available inputs vary by model and whether Joy-Con are separate or paired. |
| Switch 2 controllers | Direct support is unavailable in the current standard build: SDL 3.4.16 requires libusb for USB and has no Bluetooth support for this driver. Installing a driver alone cannot add the missing build backend. |
| Original Xbox pads | Needs an appropriate PC connection/adapter and compatible Windows driver. Verify SDL mapping for that exact setup; the original connector alone does not establish PC compatibility. |
| Xbox 360 | Wired devices or the matching wireless receiver must already be recognized by Windows. The receiver is part of the required connection for wireless models. |
| Xbox One / Series / Elite | Uses the supported Windows controller route, commonly XInput. Base input does not inherently need a separate remapper. Share and independent paddles require a backend that exposes those inputs. |

This is a connection guide, not a physical-validation matrix or a promise that
every clone, adapter, and firmware revision works. The bridge's standard build
keeps [libusb disabled](../CMakeLists.txt).

## Third-party manufacturers and licensed variants

Treat models from **8BitDo, HORI, PowerA, Razer**, and other manufacturers by
their actual protocol and Windows mode. SDL's [device list](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/controller_list.h)
contains many such devices; that list and gamepad mappings are complementary.

A model presenting a working Windows XInput interface normally uses the Xbox
input path without a brand-specific bridge driver or remapper. A multi-mode
device may instead identify as Switch, DirectInput, or another HID gamepad in
a different mode. Licensing and appearance alone do not determine that protocol.

For a concrete example, SDL identifies **8BitDo Ultimate Wired Controller for
Xbox** (`2dc8:2002`) within the Xbox One family. The
[manufacturer's product page](https://www.8bitdo.com/ultimate-wired-controller-for-xbox/)
specifies wired USB and Windows 10 or later. This does not establish the same
requirements for every other 8BitDo product. Manufacturer software for custom
profiles or firmware is separate from basic XInput operation; independent rear
buttons and other extras still depend on what SDL receives.

## SDL sources and feature limits

- [PS3 backend and driver notes](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps3.c) and [Sony driver opt-in](https://wiki.libsdl.org/SDL3/SDL_HINT_JOYSTICK_HIDAPI_PS3_SIXAXIS_DRIVER).
- [PS4 backend](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps4.c) and [PS5/Edge backend](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps5.c).
- [Windows XInput backend](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/windows/SDL_xinputjoystick.c) and [Switch 2 backend](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_switch2.c).

Input recognition, conventional vibration, RGB, player indicators, and extra
buttons are separate capabilities. The bridge currently provides conventional
two-motor vibration, not adaptive-trigger or trigger-motor effects. A model's
manufacturer features are not automatically bridge features. See the
[technical reference](compatibility.md) and [per-game additions](game-compatibility.md).
