# Third-party notices

| Component | Use | License |
| --- | --- | --- |
| [SDL 3.4.16](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.16) | Statically linked for gamepad discovery, mapping, and vibration | [zlib license](licenses/SDL3.txt) |
| HIDAPI, as bundled by SDL | Windows HID support | [BSD 3-Clause](licenses/HIDAPI.txt) |
| [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB/tree/e0e7f132d331019eea12ca1a9c4172f15de2fc22) | Embedded controller mappings from commit `e0e7f132d331019eea12ca1a9c4172f15de2fc22` | [zlib license](licenses/SDL_GameControllerDB.txt) |
| yuv2rgb, as bundled by SDL | SDL video conversion code | [BSD 3-Clause](licenses/yuv2rgb.txt) |
| [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) | Statically linked into builds with Persona 5 Royal, A Way Out or experimental All-Stars 2010 hooks | [MinHook and HDE licenses](licenses/MinHook.txt) |

The production DLL embeds these notices as resources 101 through 103.
Resource 104 contains the [bridge's MIT license](LICENSE).
The experimental controller build generates a modified SDL PS5 HIDAPI driver
to combine adaptive trigger, LED and rumble output. The generated source retains
the SDL notice and marks the alteration.

Builds that include MinHook also embed its notice in resource 105.
Resource 106 contains the SDL_GameControllerDB license. Its upstream database is
kept verbatim in the source tree and embedded as resource 200.
The XInput 1.4 build adapts SDL's Windows XInput loader to resolve the
operating system's copies of the XInput libraries. SDL's original source
and license are retained.

CMake, Visual Studio Build Tools, and the Windows SDK are external build tools.
Game executables and assets come from the user's own installation.
