# Generate an altered SDL file in the build directory. Never edit the dependency.
set(ps5_driver "${sdl_source_root}/src/joystick/hidapi/SDL_hidapi_ps5.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ps5_driver}")
file(READ "${ps5_driver}" driver)
string(REPLACE "\r\n" "\n" driver "${driver}")
set(before [=[     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include "SDL_internal.h"

#ifdef SDL_JOYSTICK_HIDAPI
]=])
set(after [=[     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
/* Modified by SDLXInputBridge to merge trigger, LED and rumble reports. */
#include "SDL_internal.h"

#ifdef SDL_JOYSTICK_HIDAPI
]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

set(before [=[    Uint8 ucAudioMuteBits;            // 9
    Uint8 rgucRightTriggerEffect[11]; // 10
    Uint8 rgucLeftTriggerEffect[11];  // 21
    Uint8 rgucUnknown1[6];            // 32
    Uint8 ucEnableBits3;              // 38
    Uint8 rgucUnknown2[2];            // 39
    Uint8 ucLedAnim;                  // 41
]=])
set(after [=[    Uint8 ucAudioMuteBits;            // 9
    Uint8 rgucRightTriggerEffect[11]; // 10
    Uint8 rgucLeftTriggerEffect[11];  // 21
    Uint8 rgucUnknown1[4];            // 32
    Uint8 ucMotorPowerReduction;      // 36
    Uint8 ucUnknownPowerNeighbor;     // 37
    Uint8 ucEnableBits3;              // 38
    Uint8 rgucUnknown2[2];            // 39
    Uint8 ucLedAnim;                  // 41
]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

set(before [=[    int player_index;
    bool player_lights;
    bool enhanced_rumble;
    Uint8 rumble_left;
    Uint8 rumble_right;
    bool color_set;
]=])
set(after [=[    int player_index;
    bool player_lights;
    bool enhanced_rumble;
    bool bridge_triggers_pending, bridge_trigger_power_managed;
    Uint8 bridge_trigger_r[11], bridge_trigger_l[11];
    Uint8 bridge_trigger_reduction;
    Uint8 rumble_left;
    Uint8 rumble_right;
    bool color_set;
]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

set(before [=[        effects.ucMicLightMode = 0; // Bitmask, 0x00 = off, 0x01 = solid, 0x02 = pulse
    }

    return HIDAPI_DriverPS5_InternalSendJoystickEffect(ctx, &effects, sizeof(effects), application_usage);
}

static void HIDAPI_DriverPS5_CheckPendingLEDReset(SDL_DriverPS5_Context *ctx)
]=])
set(after [=[        effects.ucMicLightMode = 0; // Bitmask, 0x00 = off, 0x01 = solid, 0x02 = pulse
    }

    if (ctx->bridge_triggers_pending) {
        effects.ucEnableBits1 |= 0x0c; // Both adaptive trigger fields are valid.
        SDL_memcpy(effects.rgucRightTriggerEffect, ctx->bridge_trigger_r, sizeof(ctx->bridge_trigger_r));
        SDL_memcpy(effects.rgucLeftTriggerEffect, ctx->bridge_trigger_l, sizeof(ctx->bridge_trigger_l));
    }
    if (ctx->bridge_trigger_power_managed) {
        effects.ucEnableBits2 |= 0x40;
        // The upper nibble controls trigger power; use native grip power.
        effects.ucMotorPowerReduction = ctx->bridge_trigger_reduction;
    }
    const bool sent = HIDAPI_DriverPS5_InternalSendJoystickEffect(ctx, &effects, sizeof(effects), application_usage);
    if (sent && !ctx->bridge_trigger_reduction)
        ctx->bridge_trigger_power_managed = false;
    if (sent && ctx->bridge_triggers_pending &&
        ctx->bridge_trigger_r[0] == 0x05 && ctx->bridge_trigger_l[0] == 0x05) {
        ctx->bridge_triggers_pending = false;
    }
    return sent;
}

static void HIDAPI_DriverPS5_CheckPendingLEDReset(SDL_DriverPS5_Context *ctx)
]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

set(before [=[{
    SDL_DriverPS5_Context *ctx = (SDL_DriverPS5_Context *)device->context;

    return HIDAPI_DriverPS5_InternalSendJoystickEffect(ctx, effect, size, true);
}

]=])
set(after [=[{
    SDL_DriverPS5_Context *ctx = (SDL_DriverPS5_Context *)device->context;

    // Consume the bridge's private tag here. Only the composed report reaches HID.
    const DS5EffectsState_t *incoming = effect;
    if (size == (int)sizeof(*incoming) && incoming && incoming->ucEnableBits1 == 0x0c &&
        incoming->rgucUnknown2[0] == 0x53 && incoming->rgucUnknown2[1] == 0x42) {
        SDL_memcpy(ctx->bridge_trigger_r, incoming->rgucRightTriggerEffect, sizeof(ctx->bridge_trigger_r));
        SDL_memcpy(ctx->bridge_trigger_l, incoming->rgucLeftTriggerEffect, sizeof(ctx->bridge_trigger_l));
        ctx->bridge_trigger_reduction = incoming->ucMotorPowerReduction & 0x70;
        if (ctx->bridge_trigger_reduction)
            ctx->bridge_trigger_power_managed = true;
        ctx->bridge_triggers_pending = true;
        return HIDAPI_DriverPS5_UpdateEffects(ctx, 0, true);
    }
    return HIDAPI_DriverPS5_InternalSendJoystickEffect(ctx, effect, size, true);
}

]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

set(before [=[    SDL_RemoveHintCallback(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED,
                        SDL_PS5PlayerLEDHintChanged, ctx);

    ctx->joystick = NULL;

    ctx->report_sensors = false;
]=])
set(after [=[    SDL_RemoveHintCallback(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED,
                        SDL_PS5PlayerLEDHintChanged, ctx);

    if (ctx->bridge_triggers_pending) {
        SDL_zeroa(ctx->bridge_trigger_r);
        SDL_zeroa(ctx->bridge_trigger_l);
        ctx->bridge_trigger_r[0] = ctx->bridge_trigger_l[0] = 0x05;
        ctx->bridge_trigger_reduction = 0;
        HIDAPI_DriverPS5_UpdateEffects(ctx, 0, false);
        ctx->bridge_triggers_pending = false;
    }
    ctx->joystick = NULL;

    ctx->report_sensors = false;
]=])
string(FIND "${driver}" "${before}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Review the SDL 3.4.16 PS5 driver before enabling merged triggers.")
endif()
string(REPLACE "${before}" "${after}" driver "${driver}")

get_target_property(driver_sources SDL3-static SOURCES)
list(FIND driver_sources "${ps5_driver}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "SDL PS5 source missing from static target.")
endif()
list(REMOVE_ITEM driver_sources "${ps5_driver}")
set_property(TARGET SDL3-static PROPERTY SOURCES "${driver_sources}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bridge_ps5.c" CONTENT "${driver}" @ONLY)
target_sources(SDL3-static PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/bridge_ps5.c")
target_include_directories(SDL3-static PRIVATE "${sdl_source_root}/src/joystick/hidapi")
