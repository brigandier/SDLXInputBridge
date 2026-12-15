#include "core/launcher_api.h"
#include <Xinput.h>
#include <stdio.h>

/* Historical name retained for existing native and pipe consumers. */
DWORD WINAPI Sonic4ReadController(void)
{
    return SDLXInputBridgeReadController();
}

/* The Episode I Java launcher may be 64-bit. The system's 32-bit Rundll32 hosts this
 * entry point in a separate process and keeps exactly the same pipe contract.
 */
void CALLBACK Sonic4PadStreamW(HWND window, HINSTANCE module, PWSTR arguments, int display)
{
    (void)window;
    (void)module;
    (void)arguments;
    (void)display;

    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetFileType(input) != FILE_TYPE_PIPE || GetFileType(output) != FILE_TYPE_PIPE)
        return;
    const char *const names[] = {"none", "original", "ps3", "nintendo", "unknown"};
    const WORD directions = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN |
                            XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT;
    DWORD previous = MAXDWORD;
    ULONGLONG repeat_at = 0;
    while (PeekNamedPipe(input, NULL, 0, NULL, NULL, NULL)) {
        const DWORD sample = Sonic4ReadController();
        const WORD held = LOWORD(sample);
        const WORD previous_buttons = previous == MAXDWORD ? held : LOWORD(previous);
        const ULONGLONG now = GetTickCount64();
        WORD pressed = held & ~previous_buttons;
        if ((held ^ previous_buttons) & directions)
            repeat_at = now + 325;
        else if ((held & directions) && repeat_at && now >= repeat_at) {
            pressed |= held & directions;
            repeat_at = now + 145;
        }
        if (sample != previous || pressed) {
            char line[64];
            DWORD written;
            int length = snprintf(line, sizeof(line), "%s %u %u\n", names[HIWORD(sample)],
                                  (unsigned)held, (unsigned)pressed);
            if (length <= 0 || !WriteFile(output, line, (DWORD)length, &written, NULL) || written != (DWORD)length)
                break;
            previous = sample;
        }
        Sleep(25);
    }
}
