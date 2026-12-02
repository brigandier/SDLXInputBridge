#include "persona5_runtime.h"
#include "persona5_world.h"
#include <string.h>

enum {
    FIELD_TASK_RVA = 0x2900bf8,
    FIELD_TASK_KEY_RVA = 0x2900bf0,
    FIELD_LIST_RVA = 0x2530fa0,
    LINKED_FIELD_LIST_RVA = 0x2530fb0,
    FIELD_LIST_NEXT = 0x70,
    LINKED_FIELD_LIST_NEXT = 0x80,
    FIELD_TASK_LINK_LIMIT = 32,
    MAIN_TASK_LINK_LIMIT = 128,
    TASK_NAME_POINTER = 0x18,
    TASK_UPDATE_CALLBACK = 0x30,
    VELVET_ROOM_CALLBACK_RVA = 0xec5c90,
    FUSION_WARNING_CALLBACK_RVA = 0x10afcb0,
    FIELD_TASK_KEY = 0xb8,
    FIELD_TASK_DATA = 0x48,
    FIELD_MAJOR = 0x1f0,
    FIELD_MEMENTOS = 0x1fe,
    FIELD_PLAYER_POSITION = 0x2a30,
    FIELD_SHADOW_SLOTS = 0x69c0,
    FIELD_SHADOW_SLOT_SIZE = 0x700,
    FIELD_SHADOW_SLOT_COUNT = 20,
    SHADOW_POSITION = 0x3c0,
    SHADOW_DATA_POINTER = 0x698,
    SHADOW_TYPE_OFFSET = 0x08,
    REAPER_SHADOW_TYPE = 5,
    REAPER_WARNING_RADIUS = 2500,
    CALENDAR_RVA = 0x286c188,
    FIELD_FLAGS_RVA = 0x2511360,
    ALTERNATE_PALACE_FLAG = 22,
    FUSION_ALARM_WORD = 2,
    FUSION_ALARM_BIT = 11,
    PALACE_SECURITY_RVA = 0x2855840 + 4 * 0x83,
    ALTERNATE_PALACE_SECURITY_RVA = 0x2855840 + 4 * 0x87
};

static uintptr_t world_image;
static bool inspected_image;
static bool fusion_tasks_supported;
static bool reaper_reader_supported;

static uintptr_t FindWorldImage(void)
{
    const BYTE *image = Persona5SteamImage();
    if (!image) {
        return 0;
    }

    static const BYTE calendar[] = {0x48, 0x8b, 0x05, 0xd1, 0x40, 0x2f, 0x01};
    static const BYTE mementos[] = {0x0f, 0xb7, 0x81, 0xfe, 0x01, 0x00, 0x00};
    static const BYTE palace[] = {0x0f, 0xb7, 0x81, 0xf0, 0x01, 0x00, 0x00};
    static const BYTE security[] = {0x8b, 0x84, 0x82, 0x40, 0x58, 0x85, 0x02};
    static const BYTE task[] = {0x48, 0x8b, 0x1d, 0x8b, 0x37, 0x53, 0xf3};
    static const BYTE alarm[] = {0xb9, 0x4b, 0x00, 0x00, 0x50};
    if (memcmp(image + 0x15780b0, calendar, sizeof(calendar)) ||
        memcmp(image + 0x1189167, mementos, sizeof(mementos)) ||
        memcmp(image + 0x11891d7, palace, sizeof(palace)) ||
        memcmp(image + 0x1171618, security, sizeof(security)) ||
        memcmp(image + 0xf3cd466, task, sizeof(task)) ||
        memcmp(image + 0x157e5f4, alarm, sizeof(alarm))) {
        return 0;
    }
    // The native scheduler registers these two named tasks with distinct update callbacks.
    static const BYTE velvet_callback[] = {0x48, 0x8d, 0x05, 0x93, 0x09, 0x00, 0x00};
    static const BYTE warning_callback[] = {0x48, 0x8d, 0x05, 0xb3, 0x05, 0xff, 0xff};
    static const BYTE task_layout[] = {0x48, 0x89, 0x43, 0x30};
    fusion_tasks_supported =
        !memcmp(image + 0xec52f6, velvet_callback, sizeof(velvet_callback)) &&
        !memcmp(image + 0x10bf6f6, warning_callback, sizeof(warning_callback)) &&
        !memcmp(image + 0x19444a, task_layout, sizeof(task_layout)) &&
        !memcmp(image + 0x1898120, "fclCmbRoot", sizeof("fclCmbRoot")) &&
        !memcmp(image + 0x18a7778, "fld_cmb_warning", sizeof("fld_cmb_warning"));
    // The Mementos spawn loop indexes these slots and checks the special Shadow type.
    static const BYTE slots[] = {0x48, 0x8d, 0x8b, 0xc0, 0x69, 0x00, 0x00};
    static const BYTE type[] = {0x48, 0x8b, 0x81, 0x98, 0x06, 0x00, 0x00, 0x66, 0x83, 0x78, 0x08, 0x05};
    static const BYTE stride[] = {0x48, 0x81, 0xc1, 0x00, 0x07, 0x00, 0x00, 0x49, 0x83, 0xf8, 0x14};
    static const BYTE spawn[] = {0xe8, 0x85, 0xd3, 0xff, 0xff, 0x66, 0x83, 0x8f, 0xc8, 0x27, 0x01, 0x00, 0x02};
    static const BYTE player[] = {0xf3, 0x0f, 0x10, 0x9b, 0x30, 0x2a, 0x00, 0x00};
    static const BYTE position[] = {
        0x89, 0x83, 0xc0, 0x03, 0x00, 0x00, 0x8b, 0x42, 0x04, 0x89, 0x83, 0xc4, 0x03, 0x00, 0x00
    };
    reaper_reader_supported =
        !memcmp(image + 0x108cc86, slots, sizeof(slots)) &&
        !memcmp(image + 0x108cc96, type, sizeof(type)) &&
        !memcmp(image + 0x108ccab, stride, sizeof(stride)) &&
        !memcmp(image + 0x108f8d6, spawn, sizeof(spawn)) &&
        !memcmp(image + 0x108cd8f, player, sizeof(player)) &&
        !memcmp(image + 0x119c953, position, sizeof(position));
    return (uintptr_t)image;
}

static bool TaskHasName(uintptr_t task, const char *expected)
{
    const uintptr_t name = Persona5ReadPointer(task, TASK_NAME_POINTER);
    char observed[sizeof("fld_cmb_warning")];
    const size_t size = strlen(expected) + 1;
    return Persona5Read(name, 0, observed, size) && memcmp(observed, expected, size) == 0;
}

static void ReadFusionTasks(struct Persona5WorldFeedback *state)
{
    if (!fusion_tasks_supported)
        return;

    uintptr_t task = Persona5ReadPointer(world_image, FIELD_LIST_RVA);
    for (unsigned int i = 0; task && i < MAIN_TASK_LINK_LIMIT; ++i) {
        const uintptr_t update = Persona5ReadPointer(task, TASK_UPDATE_CALLBACK);
        if (update == world_image + VELVET_ROOM_CALLBACK_RVA && TaskHasName(task, "fclCmbRoot")) {
            state->velvet_room = true;
            state->fusion_warning = false;
            return;
        }
        if (update == world_image + FUSION_WARNING_CALLBACK_RVA && TaskHasName(task, "fld_cmb_warning"))
            state->fusion_warning = true;
        task = Persona5ReadPointer(task, FIELD_LIST_NEXT);
    }
}

static bool FieldTaskIsRegistered(uintptr_t task, uint32_t type)
{
    const unsigned int list = type == 1 ? FIELD_LIST_RVA : LINKED_FIELD_LIST_RVA;
    const unsigned int next = type == 1 ? FIELD_LIST_NEXT : LINKED_FIELD_LIST_NEXT;
    uintptr_t node = Persona5ReadPointer(world_image, list);
    for (unsigned int i = 0; node && i < FIELD_TASK_LINK_LIMIT; ++i) {
        if (node == task)
            return true;
        node = Persona5ReadPointer(node, next);
    }
    return false;
}

static uintptr_t ReadField(uint16_t *major, uint16_t *mementos)
{
    // During a field transition the cached task can outlive its registration.
    const uintptr_t task = Persona5ReadPointer(world_image, FIELD_TASK_RVA);
    const uintptr_t key = Persona5ReadPointer(world_image, FIELD_TASK_KEY_RVA);
    uint32_t type;
    if (!task || !key || !Persona5Read(task, 0, &type, sizeof(type)) ||
        (type != 1 && type != 2) || Persona5ReadPointer(task, FIELD_TASK_KEY) != key ||
        !FieldTaskIsRegistered(task, type))
        return 0;

    const uintptr_t field = Persona5ReadPointer(task, FIELD_TASK_DATA);
    if (!Persona5Read(field, FIELD_MAJOR, major, sizeof(*major)) || *major > 999 ||
        !Persona5Read(field, FIELD_MEMENTOS, mementos, sizeof(*mementos)) ||
        Persona5ReadPointer(world_image, FIELD_TASK_RVA) != task ||
        Persona5ReadPointer(world_image, FIELD_TASK_KEY_RVA) != key ||
        Persona5ReadPointer(task, FIELD_TASK_DATA) != field)
        return 0;
    return field;
}

static bool ReaperNearby(uintptr_t field)
{
    float player[3];
    if (!reaper_reader_supported || !Persona5Read(field, FIELD_PLAYER_POSITION, player, sizeof(player)))
        return false;

    for (unsigned int index = 0; index < FIELD_SHADOW_SLOT_COUNT; ++index) {
        const uintptr_t slot = field + FIELD_SHADOW_SLOTS + index * FIELD_SHADOW_SLOT_SIZE;
        const uintptr_t actor = Persona5ReadPointer(slot, 0);
        if (!actor)
            continue;

        const uintptr_t data = Persona5ReadPointer(slot, SHADOW_DATA_POINTER);
        uint16_t type;
        float shadow[3];
        if (!Persona5Read(data, SHADOW_TYPE_OFFSET, &type, sizeof(type)) || type != REAPER_SHADOW_TYPE ||
            !Persona5Read(slot, SHADOW_POSITION, shadow, sizeof(shadow)) ||
            Persona5ReadPointer(slot, 0) != actor || Persona5ReadPointer(slot, SHADOW_DATA_POINTER) != data)
            continue;

        const float x = player[0] - shadow[0];
        const float z = player[2] - shadow[2];
        if (x * x + z * z <= (float)REAPER_WARNING_RADIUS * REAPER_WARNING_RADIUS)
            return true;
    }
    return false;
}

static bool ReadFieldFlags(unsigned int word, uint32_t *flags)
{
    const uintptr_t field_flags = Persona5ReadPointer(world_image, FIELD_FLAGS_RVA);
    return Persona5Read(field_flags, word * sizeof(*flags), flags, sizeof(*flags));
}

static uint32_t PalaceColor(bool *palace_alert)
{
    uint32_t flags;
    if (!ReadFieldFlags(0, &flags))
        return PERSONA5_DEFAULT_RGB;
    const unsigned int address = flags & (1u << ALTERNATE_PALACE_FLAG) ?
        ALTERNATE_PALACE_SECURITY_RVA : PALACE_SECURITY_RVA;
    uint32_t security;
    if (!Persona5Read(world_image, address, &security, sizeof(security)) || security > 100)
        return PERSONA5_DEFAULT_RGB;
    *palace_alert = security >= 70;
    if (*palace_alert)
        return PERSONA5_DEFAULT_RGB;
    return security >= 40 ? 0xff6500 : 0xffc522;
}

static uint32_t VelvetRoomColor(void)
{
    uint32_t flags;
    if (!ReadFieldFlags(FUSION_ALARM_WORD, &flags))
        return PERSONA5_DEFAULT_RGB;
    return flags & (1u << FUSION_ALARM_BIT) ? 0xd3131e : 0x284bd6;
}

static uint32_t SeasonColor(void)
{
    const uintptr_t calendar = Persona5ReadPointer(world_image, CALENDAR_RVA);
    int16_t date;
    if (!Persona5Read(calendar, 0, &date, sizeof(date)) || date < 0)
        return PERSONA5_DEFAULT_RGB;

    // Game dates count from April 1 and repeat every 365 days.
    const unsigned int day = (unsigned int)date % 365;
    if (day < 61 || day >= 334)   // March to May
        return 0xff91b7;
    if (day < 153)               // June to August
        return 0xffde43;
    if (day < 244)               // September to November
        return 0xff7900;
    return 0x568eff;
}

struct Persona5WorldFeedback Persona5ReadWorldFeedback(void)
{
    struct Persona5WorldFeedback state = {.rgb = PERSONA5_DEFAULT_RGB};
    if (!inspected_image) {
        world_image = FindWorldImage();
        inspected_image = true;
    }
    if (!world_image)
        return state;

    ReadFusionTasks(&state);
    uint16_t major, mementos;
    if (state.velvet_room) {
        state.rgb = VelvetRoomColor();
    } else {
        const uintptr_t field = ReadField(&major, &mementos);
        if (field && mementos) {
            state.mementos = true;
            state.rgb = 0x9428d8;
            state.reaper_nearby = ReaperNearby(field);
        } else if (field && major >= 100 && major < 200) {
            state.rgb = PalaceColor(&state.palace_alert);
        } else if (field) {
            state.rgb = SeasonColor();
        }
    }
    return state;
}
