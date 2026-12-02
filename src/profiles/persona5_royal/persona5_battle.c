#include "persona5_runtime.h"
#include <MinHook.h>
#include <intrin.h>
#include <string.h>
#include "persona5_battle.h"

// Steam build 15515071.
enum {
    PERSONA_BATTLE_GUI_CALLBACK_RVA = 0x7c8370,
    PERSONA_APPLY_DAMAGE_RVA = 0xd70e20,
    PERSONA_DAMAGE_HP_WRITE_RVA = 0xd71036,
    PERSONA_ALL_OUT_DAMAGE_CALL_RVA = 0x6e7823,
    PERSONA_ALL_OUT_DAMAGE_RETURN_RVA = 0x6e782b,
    PERSONA_DAMAGE_POPUP_RVA = 0xa46620,
    PERSONA_WEAK_POPUP_CALL_RVA = 0xa467de,
    PERSONA_WEAK_POPUP_TYPE_CHECK_RVA = 0xa40c65,
    PERSONA_ATTACK_SKILL_CALLBACK_RVA = 0x720fe0,
    PERSONA_ATTACK_SKILL_DISPATCH_RVA = 0x74e8f9,
    PERSONA_PARTICIPANT_SKILL_READ_RVA = 0x721cdb,
    PERSONA_HIT_POPUP_FIRST_CALL_RVA = 0x7284b1,
    PERSONA_HIT_POPUP_SECOND_CALL_RVA = 0x7286c0,
    PERSONA_SKILL_ELEMENT_READ_RVA = 0xd556c1,
    PERSONA_SKILL_ELEMENT_TABLE_RVA = 0x234ab90,
    PERSONA_BATON_CALLBACK_RVA = 0x6d2000,
    PERSONA_BATON_DISPATCH_RVA = 0x6d8115,
    PERSONA_BATON_MEMBER_CONTEXT_RVA = 0x6d21d4,
    PERSONA_BATTLE_EFFECT_RVA = 0xa3a550,
    PERSONA_ADVANTAGE_EFFECT_CALL_RVA = 0x95781e,
    PERSONA_SURPRISE_EFFECT_CALL_RVA = 0x9578aa,
    PERSONA_SKILL_POPUP_RVA = 0xa46ab0,
    PERSONA_FINAL_GUARD_POPUP_RVA = 0x726c39,
    PERSONA_HOLD_UP_READY_RVA = 0x93f603,
    PERSONA_HOLD_UP_DISMISS_RVA = 0x6cbc8f,
    PERSONA_HOLD_UP_NEGOTIATION_RVA = 0x93c802,
    PERSONA_ALL_OUT_START_RVA = 0x6e3d43,
    PERSONA_RESULT_TASK_RVA = 0xb0fde0,
    PERSONA_RESULT_TASK_REGISTRATION_RVA = 0xb10438,
    PERSONA_RESULT_TASK_CREATION_RVA = 0x927b5e,
    PERSONA_RESULT_SHOW_RVA = 0xb0ff0a,
    PERSONA_RESULT_STAGE_OFFSET = 0xa8,
    PERSONA_RESULT_WAITING = 2,
    PERSONA_RESULT_SHOWING = 3,
    PERSONA_VICTORY_FLASH_MS = 450,
    PERSONA_BATTLE_GUI_VTABLE_RVA = 0x19872a8,
    PERSONA_COMMAND_FLAGS_RVA = 0x91377a,
    PERSONA_COMMAND_PORTRAIT_RVA = 0x915993,
    PERSONA_CURRENT_CHARACTER_RVA = 0xb297f2,
    PERSONA_TURN_LIST_VTABLE_RVA = 0x1987358,
    PERSONA_PLAYER_UNIT_VTABLE_RVA = 0x1987a78,
    PERSONA_TASK_GUI_OFFSET = 0x48,
    PERSONA_GUI_HOLD_UP_FLAGS_OFFSET = 0x268,
    PERSONA_GUI_FLAGS_OFFSET = 0x26c,
    PERSONA_GUI_ACTION_FLAGS_OFFSET = 0x270,
    PERSONA_GUI_SKILL_OFFSET = 0x278,
    PERSONA_SHOWTIME_WIPE_IN_EFFECT = 0x658,
    PERSONA_SHOWTIME_WIPE_IN_STATE = 0x660,
    PERSONA_SHOWTIME_WIPE_OUT_EFFECT = 0x680,
    PERSONA_SHOWTIME_WIPE_OUT_STATE = 0x688,
    PERSONA_COMMAND_SWITCHED_OFFSET = 0x590,
    PERSONA_COMMAND_CHARACTER_OFFSET = 0x592,
    PERSONA_GUI_TURN_LIST_OFFSET = 0x80,
    PERSONA_TURN_LIST_HEAD_OFFSET = 0x10,
    PERSONA_TURN_LIST_PRIORITY_HEAD_OFFSET = 0x50,
    PERSONA_TURN_LIST_PRIORITY_COUNT_OFFSET = 0x60,
    PERSONA_TURN_NODE_VALUE_OFFSET = 0x28,
    PERSONA_TURN_ENTRY_UNIT_OFFSET = 0x30,
    PERSONA_UNIT_TYPE_OFFSET = 0x04,
    PERSONA_UNIT_HP_OFFSET = 0x0c,
    PERSONA_ENEMY_UNIT_TYPE = 2,
    PERSONA_TARGET_ACTOR_OFFSET = 0x18,
    PERSONA_ACTOR_UNIT_OFFSET = 0x10,
    PERSONA_DAMAGE_ENTRY_SIZE = 0x1c,
    PERSONA_DAMAGE_AFFINITY_OFFSET = 0x2a4,
    PERSONA_DAMAGE_HIT_COUNT_OFFSET = 0x2a8,
    PERSONA_WEAK_AFFINITY = 4,
    PERSONA_UNIT_DEFINITION_OFFSET = 0x10,
    PERSONA_UNIT_DEFINITION_ID_OFFSET = 0x08,
    PERSONA_PARTICIPANT_ACTOR_OFFSET = 0x30,
    PERSONA_PARTICIPANT_SKILL_OFFSET = 0x79c8,
    PERSONA_SKILL_ELEMENT_COUNT = 1056,
    PERSONA_SKILL_ELEMENT_SIZE = 8,
    PERSONA_WEAK_COLOR_BITS = 24,
    PERSONA_WEAK_DEFAULT_RGB = 0xffbf00,
    PERSONA_BATON_SENDER_OFFSET = 0x58,
    PERSONA_BATON_CONTEXT_OFFSET = 0x78,
    PERSONA_PARTICIPANT_FIGHTER_OFFSET = 0x40,
    PERSONA_FIGHTER_ACTOR_OFFSET = 0x28,
    PERSONA_MORAL_SUPPORT = 0x280,
    PERSONA_POSITION_HACK = 0x285,
    PERSONA_COMMAND_BUSY = 0x40,
    PERSONA_HOLD_UP_READY = 0x08000000,
    PERSONA_HOLD_UP_NEGOTIATION = 0x40000000,
    PERSONA_ALL_OUT_STARTED = 0x00020000,
    PERSONA_HOLD_UP_WAIT = 0x10,
    PERSONA_SHOWTIME_ENDING = 0x40,
    PERSONA_BATTLE_ACTIVE = 0x80,
    PERSONA_CHARACTER_MASK = 0x0f,
    PERSONA_SHOWTIME_PAIR_SHIFT = 8,
    PERSONA_BATTLE_TIME_SHIFT = 16,
    PERSONA_COMMAND_MAX_AGE_MS = 200,
    PERSONA_ALL_OUT_FLASH_MS = 280,
    PERSONA_ALL_OUT_GROUP_MS = 1000,
    PERSONA_WEAK_FLASH_MS = 250,
    PERSONA_WEAK_GROUP_MS = 750,
    PERSONA_BATON_FLASH_MS = 450,
    PERSONA_BATON_PAYLOAD_BITS = 8,
    PERSONA_FUTABA_FLASH_MS = 140,
    PERSONA_FUTABA_SECOND_FLASH_MS = 260,
    PERSONA_FUTABA_GROUP_MS = 750,
    PERSONA_OPENING_FLASH_MS = 160,
    PERSONA_SURPRISE_SECOND_FLASH_MS = 260
};

typedef int (*BattleGuiCallback)(const BYTE *task);
typedef int (*ResultTaskCallback)(const BYTE *task, float elapsed);
typedef bool (*ApplyDamageCallback)(BYTE *unit, const void *result, int entry);
typedef bool (*DamagePopupCallback)(void *gui, const void *result, void *target,
                                    uint16_t hit, int display_flags, void *source);

typedef int (*ParticipantCallback)(const void *participant, const void *context);
typedef void *(*BattleEffectCallback)(const char *resource, unsigned int flags);
typedef bool (*SkillPopupCallback)(void *gui, int kind, uint32_t skill, int flags,
                                   float duration, int style);

static BattleGuiCallback original_battle_gui;
static ResultTaskCallback original_result_task;
static ParticipantCallback original_baton;
static ParticipantCallback original_attack_skill;
static DWORD attack_skill_fiber = FLS_OUT_OF_INDEXES;
static SkillPopupCallback original_skill_popup;
static BattleEffectCallback original_battle_effect;
static ApplyDamageCallback original_apply_damage;
static DamagePopupCallback original_damage_popup;
static uintptr_t battle_image;
static bool showtime_reader_supported;
static bool hold_up_reader_supported;
static INIT_ONCE battle_once = INIT_ONCE_STATIC_INIT;
static volatile LONG battle_attempted;
static volatile LONG64 battle_sample;
static volatile LONG64 all_out_impact_at;
static volatile LONG64 victory_at;
static volatile LONG64 weakness_sample;
static volatile LONG64 baton_sample;
static volatile LONG64 futaba_at;
static volatile LONG64 opening_sample;

static unsigned int ReadPartyMember(uintptr_t unit)
{
    if (Persona5ReadPointer(unit, 0) != battle_image + PERSONA_PLAYER_UNIT_VTABLE_RVA)
        return 0;

    const uintptr_t definition = Persona5ReadPointer(unit, PERSONA_UNIT_DEFINITION_OFFSET);
    uint32_t character;
    if (definition < battle_image ||
        definition - battle_image > PERSONA_IMAGE_SIZE - PERSONA_UNIT_DEFINITION_ID_OFFSET - sizeof(character) ||
        !Persona5Read(definition, PERSONA_UNIT_DEFINITION_ID_OFFSET, &character, sizeof(character)))
        return 0;
    return character <= 10 ? character : 0;
}

static unsigned int ReadInitialCharacter(const BYTE *gui)
{
    // The current-character script command takes the first unit in the turn list.
    const uintptr_t list = Persona5ReadPointer((uintptr_t)gui, PERSONA_GUI_TURN_LIST_OFFSET);
    uint32_t priority_turns;
    if (Persona5ReadPointer(list, 0) != battle_image + PERSONA_TURN_LIST_VTABLE_RVA ||
        !Persona5Read(list, PERSONA_TURN_LIST_PRIORITY_COUNT_OFFSET, &priority_turns, sizeof(priority_turns)))
        return 0;

    const uintptr_t node = Persona5ReadPointer(list, priority_turns ?
        PERSONA_TURN_LIST_PRIORITY_HEAD_OFFSET : PERSONA_TURN_LIST_HEAD_OFFSET);
    const uintptr_t turn = Persona5ReadPointer(node, PERSONA_TURN_NODE_VALUE_OFFSET);
    return ReadPartyMember(Persona5ReadPointer(turn, PERSONA_TURN_ENTRY_UNIT_OFFSET));
}

static const BYTE *ReadBattleGui(const BYTE *task)
{
    const BYTE *gui;
    memcpy(&gui, task + PERSONA_TASK_GUI_OFFSET, sizeof(gui));
    if (!gui)
        return NULL;

    uintptr_t vtable;
    memcpy(&vtable, gui, sizeof(vtable));
    return vtable == battle_image + PERSONA_BATTLE_GUI_VTABLE_RVA ? gui : NULL;
}

static unsigned int ReadCommandCharacter(const BYTE *gui)
{
    uint32_t flags;
    memcpy(&flags, gui + PERSONA_GUI_FLAGS_OFFSET, sizeof(flags));
    if (flags & PERSONA_COMMAND_BUSY)
        return 0;

    // The portrait is initialized to Joker even when another ally starts.
    if (gui[PERSONA_COMMAND_SWITCHED_OFFSET] == 0)
        return ReadInitialCharacter(gui);

    uint16_t character;
    memcpy(&character, gui + PERSONA_COMMAND_CHARACTER_OFFSET, sizeof(character));
    return character <= 10 ? character : 0;
}

static bool ShowtimeWipeActive(const BYTE *gui, unsigned int effect_offset, unsigned int state_offset)
{
    uintptr_t effect;
    uint32_t state;
    memcpy(&effect, gui + effect_offset, sizeof(effect));
    memcpy(&state, gui + state_offset, sizeof(state));
    return effect != 0 && state >= 1 && state <= 3;
}

static unsigned int ShowtimePair(uint32_t skill)
{
    // Each supported Showtime has two skill IDs for the same pair.
    static const BYTE pairs[] = {
        0x32, // Morgana and Ryuji
        0x43, // Ann and Morgana
        0x37, // Morgana and Haru
        0x54, // Yusuke and Ann
        0x25, // Ryuji and Yusuke
        0x26, // Ryuji and Makoto
        0x19, // Joker and Akechi
        0x67, // Makoto and Haru
        0,    // Unused
        0x1a  // Joker and Violet
    };
    if (skill < 0x30c || skill > 0x31f)
        return 0;
    return pairs[(skill - 0x30c) % ARRAYSIZE(pairs)];
}

static unsigned int ReadShowtime(const BYTE *gui)
{
    if (!showtime_reader_supported)
        return 0;
    if (ShowtimeWipeActive(gui, PERSONA_SHOWTIME_WIPE_OUT_EFFECT, PERSONA_SHOWTIME_WIPE_OUT_STATE))
        return PERSONA_SHOWTIME_ENDING;
    if (!ShowtimeWipeActive(gui, PERSONA_SHOWTIME_WIPE_IN_EFFECT, PERSONA_SHOWTIME_WIPE_IN_STATE))
        return 0;
    uint32_t skill;
    memcpy(&skill, gui + PERSONA_GUI_SKILL_OFFSET, sizeof(skill));
    return ShowtimePair(skill) << PERSONA_SHOWTIME_PAIR_SHIFT;
}

static unsigned int ReadHoldUp(const BYTE *gui)
{
    if (!hold_up_reader_supported)
        return 0;

    uint32_t hold_up, action;
    memcpy(&hold_up, gui + PERSONA_GUI_HOLD_UP_FLAGS_OFFSET, sizeof(hold_up));
    memcpy(&action, gui + PERSONA_GUI_ACTION_FLAGS_OFFSET, sizeof(action));
    return (hold_up & (PERSONA_HOLD_UP_READY | PERSONA_HOLD_UP_NEGOTIATION)) == PERSONA_HOLD_UP_READY &&
        !(action & PERSONA_ALL_OUT_STARTED) ? PERSONA_HOLD_UP_WAIT : 0;
}

static int ObserveBattleGui(const BYTE *task)
{
    const BYTE *gui = ReadBattleGui(task);
    ULONGLONG sample = 0;
    if (gui) {
        const ULONGLONG observed = GetTickCount64();
        sample = (observed << PERSONA_BATTLE_TIME_SHIFT) | PERSONA_BATTLE_ACTIVE |
            ReadCommandCharacter(gui) | ReadShowtime(gui) | ReadHoldUp(gui);
    }
    InterlockedExchange64(&battle_sample, (LONG64)sample);
    return original_battle_gui(task);
}

static void RecordImpact(volatile LONG64 *last_impact, ULONGLONG interval)
{
    const ULONGLONG now = GetTickCount64();
    const LONG64 last = InterlockedCompareExchange64(last_impact, 0, 0);
    if (!last || now - (ULONGLONG)last >= interval)
        InterlockedCompareExchange64(last_impact, (LONG64)now, last);
}

static bool ApplyDamageAndObserve(BYTE *unit, const void *result, int entry, uintptr_t caller)
{
    uint32_t before;
    const bool all_out = caller == battle_image + PERSONA_ALL_OUT_DAMAGE_RETURN_RVA &&
        Persona5Read((uintptr_t)unit, PERSONA_UNIT_HP_OFFSET, &before, sizeof(before));
    const bool applied = original_apply_damage(unit, result, entry);
    uint32_t after;
    if (all_out && Persona5Read((uintptr_t)unit, PERSONA_UNIT_HP_OFFSET, &after, sizeof(after)) &&
        after < before)
        RecordImpact(&all_out_impact_at, PERSONA_ALL_OUT_GROUP_MS);
    return applied;
}

static bool ObserveDamage(BYTE *unit, const void *result, int entry)
{
    return ApplyDamageAndObserve(unit, result, entry, (uintptr_t)_ReturnAddress());
}

static void EnableAllOutImpactObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x40, 0x56, 0x57, 0x48, 0x83, 0xec, 0x58};
    static const BYTE hp_write[] = {0x89, 0x5f, 0x0c, 0x41, 0xf7, 0x85};
    static const BYTE all_out_call[] = {0x49, 0x8b, 0xd5, 0xe8, 0xf5, 0x95, 0x68, 0x00};
    LPVOID target = (LPVOID)(image + PERSONA_APPLY_DAMAGE_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_DAMAGE_HP_WRITE_RVA, hp_write, sizeof(hp_write)) ||
        memcmp(image + PERSONA_ALL_OUT_DAMAGE_CALL_RVA, all_out_call, sizeof(all_out_call)))
        return;
    if (MH_CreateHook(target, (LPVOID)ObserveDamage, (LPVOID *)&original_apply_damage) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}

static bool IsWeakDamage(const void *result, const void *target, uint16_t hit)
{
    const uintptr_t packet = (uintptr_t)result;
    uint16_t affinity;
    uint16_t count;
    int32_t hp_delta;
    if (!Persona5Read(packet, PERSONA_DAMAGE_AFFINITY_OFFSET, &affinity, sizeof(affinity)) ||
        affinity != PERSONA_WEAK_AFFINITY ||
        !Persona5Read(packet, PERSONA_DAMAGE_HIT_COUNT_OFFSET, &count, sizeof(count)) ||
        hit >= count || hit >= PERSONA_DAMAGE_AFFINITY_OFFSET / PERSONA_DAMAGE_ENTRY_SIZE ||
        !Persona5Read(packet, hit * PERSONA_DAMAGE_ENTRY_SIZE, &hp_delta, sizeof(hp_delta)) ||
        hp_delta >= 0)
        return false;

    const uintptr_t actor = Persona5ReadPointer((uintptr_t)target, PERSONA_TARGET_ACTOR_OFFSET);
    const uintptr_t unit = Persona5ReadPointer(actor, PERSONA_ACTOR_UNIT_OFFSET);
    uint16_t type;
    return Persona5Read(unit, PERSONA_UNIT_TYPE_OFFSET, &type, sizeof(type)) &&
        type == PERSONA_ENEMY_UNIT_TYPE;
}

struct Persona5AttackSkill {
    uintptr_t actor;
    uint16_t skill;
};

static int ObserveAttackSkill(const void *participant, const void *context)
{
    struct Persona5AttackSkill action = {
        .actor = Persona5ReadPointer((uintptr_t)participant, PERSONA_PARTICIPANT_ACTOR_OFFSET),
        .skill = PERSONA_SKILL_ELEMENT_COUNT
    };
    uint16_t skill;
    if (Persona5Read((uintptr_t)participant, PERSONA_PARTICIPANT_SKILL_OFFSET, &skill, sizeof(skill)))
        action.skill = skill;
    void *previous = FlsGetValue(attack_skill_fiber);
    // The battle scheduler can suspend an action on a fiber between impacts.
    if (!FlsSetValue(attack_skill_fiber, &action))
        return original_attack_skill(participant, context);
    const int status = original_attack_skill(participant, context);
    FlsSetValue(attack_skill_fiber, previous);
    return status;
}

static uint32_t WeakHitColor(uintptr_t caller, const void *source)
{
    static const uint32_t palette[] = {
        [2] = 0xff5c09, // Fire
        [3] = 0x50d8ff, // Ice
        [4] = 0xffe138, // Electricity
        [5] = 0x46fa89, // Wind
        [6] = 0xf071df, // Psy
        [7] = 0x367aff, // Nuclear
        [8] = 0xffffd0, // Bless
        [9] = 0x9c37e7  // Curse
    };
    if (attack_skill_fiber == FLS_OUT_OF_INDEXES ||
        (caller != battle_image + PERSONA_HIT_POPUP_FIRST_CALL_RVA + 5 &&
         caller != battle_image + PERSONA_HIT_POPUP_SECOND_CALL_RVA + 5))
        return PERSONA_WEAK_DEFAULT_RGB;

    const struct Persona5AttackSkill *action = FlsGetValue(attack_skill_fiber);
    if (!action || !action->actor || action->skill >= PERSONA_SKILL_ELEMENT_COUNT ||
        Persona5ReadPointer((uintptr_t)source, PERSONA_TARGET_ACTOR_OFFSET) != action->actor ||
        !ReadPartyMember(Persona5ReadPointer(action->actor, PERSONA_ACTOR_UNIT_OFFSET)))
        return PERSONA_WEAK_DEFAULT_RGB;

    uint8_t element;
    if (!Persona5Read(battle_image, PERSONA_SKILL_ELEMENT_TABLE_RVA + action->skill * PERSONA_SKILL_ELEMENT_SIZE,
                      &element, sizeof(element)) || element >= ARRAYSIZE(palette) || !palette[element])
        return PERSONA_WEAK_DEFAULT_RGB;
    return palette[element];
}

static void RecordWeakHit(uint32_t color)
{
    const ULONGLONG now = GetTickCount64();
    const LONG64 last = InterlockedCompareExchange64(&weakness_sample, 0, 0);
    if (!last || now - ((ULONGLONG)last >> PERSONA_WEAK_COLOR_BITS) >= PERSONA_WEAK_GROUP_MS) {
        const ULONGLONG sample = (now << PERSONA_WEAK_COLOR_BITS) | color;
        InterlockedCompareExchange64(&weakness_sample, (LONG64)sample, last);
    }
}

static bool ObserveDamagePopup(void *gui, const void *result, void *target,
                               uint16_t hit, int display_flags, void *source)
{
    // Observe the hit being presented, after the game has resolved its affinity.
    const uint32_t color = IsWeakDamage(result, target, hit) ?
        WeakHitColor((uintptr_t)_ReturnAddress(), source) : 0;
    const bool shown = original_damage_popup(gui, result, target, hit, display_flags, source);
    if (color && shown)
        RecordWeakHit(color);
    return shown;
}

static void EnableWeaknessObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10};
    static const BYTE popup_call[] = {
        0x0f, 0xb7, 0x93, 0xa4, 0x02, 0x00, 0x00, 0x4c, 0x8d, 0x45, 0xe0,
        0x45, 0x8b, 0xcd, 0x48, 0x8b, 0xce, 0xe8, 0x5c, 0xa4, 0xff, 0xff
    };
    static const BYTE popup_type[] = {
        0x41, 0xbf, 0x04, 0x00, 0x00, 0x00, 0x45, 0x8b, 0xe9, 0x49, 0x8b, 0xf0,
        0x4c, 0x8b, 0xf1, 0x66, 0x44, 0x3b, 0xfa
    };
    LPVOID target = (LPVOID)(image + PERSONA_DAMAGE_POPUP_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_WEAK_POPUP_CALL_RVA, popup_call, sizeof(popup_call)) ||
        memcmp(image + PERSONA_WEAK_POPUP_TYPE_CHECK_RVA, popup_type, sizeof(popup_type)))
        return;
    if (MH_CreateHook(target, (LPVOID)ObserveDamagePopup, (LPVOID *)&original_damage_popup) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}

static void EnableWeaknessElements(const BYTE *image)
{
    static const BYTE entry[] = {0x40, 0x55, 0x53, 0x56, 0x41, 0x55, 0x41, 0x56};
    static const BYTE dispatch[] = {0x48, 0x8d, 0x05, 0xe0, 0x26, 0xfd, 0xff};
    static const BYTE skill[] = {0x41, 0x0f, 0xb7, 0x8f, 0xc8, 0x79, 0x00, 0x00};
    static const BYTE first_call[] = {0xe8, 0x6a, 0xe1, 0x31, 0x00};
    static const BYTE second_call[] = {0xe8, 0x5b, 0xdf, 0x31, 0x00};
    static const BYTE element[] = {0x43, 0x0f, 0xbe, 0x84, 0xca, 0x90, 0xab, 0x34, 0x02};
    LPVOID target = (LPVOID)(image + PERSONA_ATTACK_SKILL_CALLBACK_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_ATTACK_SKILL_DISPATCH_RVA, dispatch, sizeof(dispatch)) ||
        memcmp(image + PERSONA_PARTICIPANT_SKILL_READ_RVA, skill, sizeof(skill)) ||
        memcmp(image + PERSONA_HIT_POPUP_FIRST_CALL_RVA, first_call, sizeof(first_call)) ||
        memcmp(image + PERSONA_HIT_POPUP_SECOND_CALL_RVA, second_call, sizeof(second_call)) ||
        memcmp(image + PERSONA_SKILL_ELEMENT_READ_RVA, element, sizeof(element)) ||
        MH_CreateHook(target, (LPVOID)ObserveAttackSkill, (LPVOID *)&original_attack_skill) != MH_OK)
        return;

    attack_skill_fiber = FlsAlloc(NULL);
    if (attack_skill_fiber != FLS_OUT_OF_INDEXES && MH_EnableHook(target) == MH_OK)
        return;
    if (attack_skill_fiber != FLS_OUT_OF_INDEXES)
        FlsFree(attack_skill_fiber);
    attack_skill_fiber = FLS_OUT_OF_INDEXES;
    MH_RemoveHook(target);
}

static unsigned int ReadBatonPair(uintptr_t recipient)
{
    const uintptr_t sender = Persona5ReadPointer(recipient, PERSONA_BATON_SENDER_OFFSET);
    if (!sender || !Persona5ReadPointer(recipient, PERSONA_BATON_CONTEXT_OFFSET))
        return 0;

    const uintptr_t recipient_actor = Persona5ReadPointer(recipient, PERSONA_PARTICIPANT_ACTOR_OFFSET);
    const uintptr_t sender_fighter = Persona5ReadPointer(sender, PERSONA_PARTICIPANT_FIGHTER_OFFSET);
    const uintptr_t sender_actor = Persona5ReadPointer(sender_fighter, PERSONA_FIGHTER_ACTOR_OFFSET);
    const unsigned int from = ReadPartyMember(Persona5ReadPointer(sender_actor, PERSONA_ACTOR_UNIT_OFFSET));
    const unsigned int to = ReadPartyMember(Persona5ReadPointer(recipient_actor, PERSONA_ACTOR_UNIT_OFFSET));
    return from && to && from != to && from != 8 && to != 8 ? (from << 4) | to : 0;
}

static int ObserveBaton(const void *recipient, const void *context)
{
    const unsigned int pair = ReadBatonPair((uintptr_t)recipient);
    if (pair) {
        const ULONGLONG sample = (GetTickCount64() << PERSONA_BATON_PAYLOAD_BITS) | pair;
        InterlockedExchange64(&baton_sample, (LONG64)sample);
    }
    return original_baton(recipient, context);
}

static bool ObserveSkillPopup(void *gui, int kind, uint32_t skill, int flags,
                              float duration, int style)
{
    const bool shown = original_skill_popup(gui, kind, skill, flags, duration, style);
    if (shown && skill >= PERSONA_MORAL_SUPPORT && skill <= PERSONA_POSITION_HACK)
        RecordImpact(&futaba_at, PERSONA_FUTABA_GROUP_MS);
    return shown;
}

static void EnableBatonObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4c, 0x24, 0x08};
    static const BYTE dispatch[] = {
        0x48, 0x8d, 0x05, 0xe4, 0x9e, 0xff, 0xff, 0x4c, 0x8d, 0x05, 0x55, 0xe1, 0x18, 0x01
    };
    static const BYTE sender_layout[] = {
        0x48, 0x8b, 0x85, 0x88, 0x01, 0x00, 0x00, 0x48, 0x8b, 0x48, 0x40, 0x48, 0x83, 0xc1, 0x10
    };
    LPVOID target = (LPVOID)(image + PERSONA_BATON_CALLBACK_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_BATON_DISPATCH_RVA, dispatch, sizeof(dispatch)) ||
        memcmp(image + PERSONA_BATON_MEMBER_CONTEXT_RVA, sender_layout, sizeof(sender_layout)))
        return;
    if (MH_CreateHook(target, (LPVOID)ObserveBaton, (LPVOID *)&original_baton) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}

static void EnableFutabaObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10};
    static const BYTE guard_popup[] = {
        0x41, 0xb8, 0x84, 0x02, 0x00, 0x00, 0x41, 0x8b, 0xd4, 0xe8, 0x69, 0xfe, 0x31, 0x00
    };
    LPVOID target = (LPVOID)(image + PERSONA_SKILL_POPUP_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_FINAL_GUARD_POPUP_RVA, guard_popup, sizeof(guard_popup)))
        return;
    if (MH_CreateHook(target, (LPVOID)ObserveSkillPopup, (LPVOID *)&original_skill_popup) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}

static void *ObserveBattleEffect(const char *resource, unsigned int flags)
{
    const uintptr_t caller = (uintptr_t)_ReturnAddress();
    void *effect = original_battle_effect(resource, flags);
    if (effect && (caller == battle_image + PERSONA_ADVANTAGE_EFFECT_CALL_RVA + 12 ||
                   caller == battle_image + PERSONA_SURPRISE_EFFECT_CALL_RVA + 12)) {
        const bool surprise = caller == battle_image + PERSONA_SURPRISE_EFFECT_CALL_RVA + 12;
        const ULONGLONG sample = (GetTickCount64() << 1) | surprise;
        InterlockedExchange64(&opening_sample, (LONG64)sample);
    }
    return effect;
}

static void EnableOpeningObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20};
    static const BYTE advantage[] = {
        0x48, 0x8d, 0x0d, 0x73, 0x82, 0xf1, 0x00, 0xe8, 0x26, 0x2d, 0x0e, 0x00
    };
    static const BYTE surprise[] = {
        0x48, 0x8d, 0x0d, 0xc7, 0x81, 0xf1, 0x00, 0xe8, 0x9a, 0x2c, 0x0e, 0x00
    };
    LPVOID target = (LPVOID)(image + PERSONA_BATTLE_EFFECT_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_ADVANTAGE_EFFECT_CALL_RVA, advantage, sizeof(advantage)) ||
        memcmp(image + PERSONA_SURPRISE_EFFECT_CALL_RVA, surprise, sizeof(surprise)))
        return;
    if (MH_CreateHook(target, (LPVOID)ObserveBattleEffect, (LPVOID *)&original_battle_effect) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}

static int ObserveResultTask(const BYTE *task, float elapsed)
{
    const uintptr_t result = Persona5ReadPointer((uintptr_t)task, PERSONA_TASK_GUI_OFFSET);
    uint32_t before, after;
    const bool waiting = Persona5Read(result, PERSONA_RESULT_STAGE_OFFSET, &before, sizeof(before)) &&
        before == PERSONA_RESULT_WAITING;
    const int status = original_result_task(task, elapsed);
    if (waiting && Persona5ReadPointer((uintptr_t)task, PERSONA_TASK_GUI_OFFSET) == result &&
        Persona5Read(result, PERSONA_RESULT_STAGE_OFFSET, &after, sizeof(after)) && after == PERSONA_RESULT_SHOWING)
        InterlockedExchange64(&victory_at, (LONG64)GetTickCount64());
    return status;
}

static bool SupportsResultObserver(const BYTE *image)
{
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x30};
    static const BYTE registration[] = {0x48, 0x8d, 0x05, 0xa1, 0xf9, 0xff, 0xff};
    static const BYTE creation[] = {0xe8, 0x3d, 0x88, 0x1e, 0x00};
    static const BYTE showing[] = {0xc7, 0x83, 0xa8, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00};
    return !memcmp(image + PERSONA_RESULT_TASK_RVA, entry, sizeof(entry)) &&
        !memcmp(image + PERSONA_RESULT_TASK_REGISTRATION_RVA, registration, sizeof(registration)) &&
        !memcmp(image + PERSONA_RESULT_TASK_CREATION_RVA, creation, sizeof(creation)) &&
        !memcmp(image + PERSONA_RESULT_SHOW_RVA, showing, sizeof(showing));
}

static void EnableResultObserver(const BYTE *image)
{
    if (!SupportsResultObserver(image)) {
        return;
    }

    LPVOID target = (LPVOID)(image + PERSONA_RESULT_TASK_RVA);
    if (MH_CreateHook(target, (LPVOID)ObserveResultTask, (LPVOID *)&original_result_task) != MH_OK) {
        return;
    }
    if (MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        return;
    }
}

static bool SupportsHoldUpReader(const BYTE *image)
{
    // Hold Up becomes interactive after its intro. Negotiation and All-Out Attack
    // start before the game necessarily clears the original menu flag.
    static const BYTE ready[] = {0x41, 0x81, 0x8e, 0x68, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08};
    static const BYTE dismiss[] = {0x41, 0x81, 0xa6, 0x68, 0x02, 0x00, 0x00, 0xff, 0xff, 0xff, 0xf7};
    static const BYTE negotiation[] = {0x41, 0x81, 0x8d, 0x68, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40};
    static const BYTE all_out[] = {0x41, 0x81, 0x8e, 0x70, 0x02, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00};
    return !memcmp(image + PERSONA_HOLD_UP_READY_RVA, ready, sizeof(ready)) &&
        !memcmp(image + PERSONA_HOLD_UP_DISMISS_RVA, dismiss, sizeof(dismiss)) &&
        !memcmp(image + PERSONA_HOLD_UP_NEGOTIATION_RVA, negotiation, sizeof(negotiation)) &&
        !memcmp(image + PERSONA_ALL_OUT_START_RVA, all_out, sizeof(all_out));
}

static BOOL CALLBACK InstallBattleObserver(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;

    const BYTE *image = Persona5SteamImage();
    if (!image) {
        return TRUE;
    }

    static const BYTE entry[] = {
        0x48, 0x83, 0xec, 0x28, 0x48, 0x8b, 0x49, 0x48, 0xe8, 0x13, 0xcc, 0x14, 0x00,
        0x33, 0xc0, 0x48, 0x83, 0xc4, 0x28, 0xc3
    };
    static const BYTE flags[] = {0x8b, 0x86, 0x6c, 0x02, 0x00, 0x00, 0xa8, 0x40};
    static const BYTE portrait[] = {0x0f, 0xb7, 0x86, 0x92, 0x05, 0x00, 0x00};
    static const BYTE current_character[] = {0x49, 0x8b, 0x40, 0x10, 0x8b, 0x70, 0x08};
    LPVOID target = (LPVOID)(image + PERSONA_BATTLE_GUI_CALLBACK_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_COMMAND_FLAGS_RVA, flags, sizeof(flags)) ||
        memcmp(image + PERSONA_COMMAND_PORTRAIT_RVA, portrait, sizeof(portrait)) ||
        memcmp(image + PERSONA_CURRENT_CHARACTER_RVA, current_character, sizeof(current_character))) {
        return TRUE;
    }

    // The menu's offer is separate from the native transitions that play the attack.
    static const BYTE skill[] = {0x8b, 0x42, 0x04, 0x89, 0x81, 0x78, 0x02, 0x00, 0x00};
    static const BYTE wipe_in[] = {0xc7, 0x81, 0x60, 0x06, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
    static const BYTE wipe_out[] = {0xc7, 0x81, 0x88, 0x06, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
    showtime_reader_supported = !memcmp(image + 0x90c7ca, skill, sizeof(skill)) &&
        !memcmp(image + 0x91f480, wipe_in, sizeof(wipe_in)) &&
        !memcmp(image + 0x91f900, wipe_out, sizeof(wipe_out));
    hold_up_reader_supported = SupportsHoldUpReader(image);
    const MH_STATUS initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
        return TRUE;
    }
    if (MH_CreateHook(target, (LPVOID)ObserveBattleGui, (LPVOID *)&original_battle_gui) != MH_OK) {
        return TRUE;
    }

    HMODULE self;
    battle_image = (uintptr_t)image;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(const void *)ObserveBattleGui, &self) ||
        MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        return TRUE;
    }
    EnableAllOutImpactObserver(image);
    EnableWeaknessObserver(image);
    if (original_damage_popup)
        EnableWeaknessElements(image);
    EnableBatonObserver(image);
    EnableFutabaObserver(image);
    EnableOpeningObserver(image);
    EnableResultObserver(image);
    return TRUE;
}

bool Persona5BattleObserverAttempted(void)
{
    return InterlockedCompareExchange(&battle_attempted, 0, 0) != 0;
}

void EnablePersona5BattleObserver(void)
{
    InitOnceExecuteOnce(&battle_once, InstallBattleObserver, NULL, NULL);
    InterlockedExchange(&battle_attempted, 1);
}

struct Persona5BattleFeedback Persona5ReadBattleFeedback(void)
{
    const ULONGLONG sample = (ULONGLONG)InterlockedCompareExchange64(&battle_sample, 0, 0);
    const ULONGLONG impact = (ULONGLONG)InterlockedCompareExchange64(&all_out_impact_at, 0, 0);
    const ULONGLONG victory = (ULONGLONG)InterlockedCompareExchange64(&victory_at, 0, 0);
    const ULONGLONG weakness = (ULONGLONG)InterlockedCompareExchange64(&weakness_sample, 0, 0);
    const ULONGLONG baton = (ULONGLONG)InterlockedCompareExchange64(&baton_sample, 0, 0);
    const ULONGLONG futaba = (ULONGLONG)InterlockedCompareExchange64(&futaba_at, 0, 0);
    const ULONGLONG opening = (ULONGLONG)InterlockedCompareExchange64(&opening_sample, 0, 0);
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG opening_age = now - (opening >> 1);
    const ULONGLONG baton_age = now - (baton >> PERSONA_BATON_PAYLOAD_BITS);
    const ULONGLONG futaba_age = now - futaba;
    struct Persona5BattleFeedback feedback = {
        .all_out_impact = impact && now - impact < PERSONA_ALL_OUT_FLASH_MS,
        .victory = victory && now - victory < PERSONA_VICTORY_FLASH_MS,
        .weakness_color = now - (weakness >> PERSONA_WEAK_COLOR_BITS) < PERSONA_WEAK_FLASH_MS ?
            (uint32_t)(weakness & 0xffffff) : 0
    };
    if ((sample & PERSONA_BATTLE_ACTIVE) &&
        now - (sample >> PERSONA_BATTLE_TIME_SHIFT) <= PERSONA_COMMAND_MAX_AGE_MS) {
        feedback.character = (unsigned int)(sample & PERSONA_CHARACTER_MASK);
        feedback.showtime_pair = (unsigned int)((sample >> PERSONA_SHOWTIME_PAIR_SHIFT) & 0xff);
        feedback.showtime_ending = (sample & PERSONA_SHOWTIME_ENDING) != 0;
        feedback.hold_up_wait = (sample & PERSONA_HOLD_UP_WAIT) != 0;
        feedback.active = true;
        if (baton && baton_age < PERSONA_BATON_FLASH_MS) {
            feedback.baton_pair = (unsigned int)(baton & 0xff);
            feedback.baton_percent = (unsigned int)(100 * baton_age / PERSONA_BATON_FLASH_MS);
        }
        feedback.futaba_flash = futaba && (futaba_age < PERSONA_FUTABA_FLASH_MS ||
            (futaba_age >= PERSONA_FUTABA_SECOND_FLASH_MS &&
             futaba_age < PERSONA_FUTABA_SECOND_FLASH_MS + PERSONA_FUTABA_FLASH_MS));
    }
    if (feedback.character && opening)
        InterlockedCompareExchange64(&opening_sample, 0, (LONG64)opening);
    else if (opening) {
        const bool surprise = (opening & 1) != 0;
        if (opening_age < PERSONA_OPENING_FLASH_MS ||
            (surprise && opening_age >= PERSONA_SURPRISE_SECOND_FLASH_MS &&
             opening_age < PERSONA_SURPRISE_SECOND_FLASH_MS + PERSONA_OPENING_FLASH_MS))
            feedback.opening = surprise ? PERSONA5_PARTY_SURPRISED : PERSONA5_PARTY_AMBUSH;
    }
    return feedback;
}
