#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "away_out_icons.h"
#include "away_out_layout.h"

enum {
    NAME_FROM_STRING_RVA = 0xdf2b30,
    PROCESS_EVENT_RVA = 0xf6c220,
    SET_IMAGE_BRUSH_RVA = 0x180e3c0,
    GET_WEAK_OBJECT_RVA = 0xf7d820,
    OBJECT_ARRAY_RVA = 0x4307d00,
    LAYOUT_WIDGET_VTABLE_RVA = 0x32e23b0,
    MODAL_WIDGET_VTABLE_RVA = 0x32e52e0,
    LOBBY_WIDGET_VTABLE_RVA = 0x37ecda8,
    PROCESS_EVENT_VTABLE_OFFSET = 0x210,
    LAYOUT_DEVICE_OFFSET = 0x400,
    LOBBY_DEVICE_OFFSET = 0x330,
    LOBBY_IMAGE_OFFSET = 0x2a0,
    CHARACTER_DEVICE_OFFSET = 0x410,
    FUNCTION_PARAMS_SIZE_OFFSET = 0x90,
    FUNCTION_RETURN_OFFSET = 0x92,
    BRUSH_SIZE = 0x90
};

struct UnrealObject {
    const void *vtable;
    uint32_t flags;
    int32_t index;
    const struct UnrealObject *class_object;
    uint64_t name;
    const struct UnrealObject *outer;
};

struct LayoutInputDevice {
    uint32_t connection_flags;
    int32_t controller_id;
    uint64_t controller_type;
};

struct UnrealObjectItem {
    const struct UnrealObject *object;
    uint32_t flags;
    int32_t cluster;
    int32_t serial;
    uint32_t padding;
};

struct UnrealObjectArray {
    const struct UnrealObjectItem *items;
    int32_t capacity;
    int32_t count;
};

static const wchar_t *const shared_classes[] = {
    L"WBP_MainMenu_C", L"WBP_OptionsMenu_C", L"WBP_ControllerLayout_C",
    L"WBP_ModalBox_C", L"WBP_Lobby_C", L"WBP_CharacterSelect_C",
    L"WBP_MenuCategoryBar_C", L"WBP_MenuCategoryBar_Options_C", L"WBP_MenuCategoryBar_Button_C",
    L"WBP_MenuToolbar_C", L"WBP_MenuToolbar_Button_C"
};

struct LayoutNames {
    uint32_t shared[ARRAYSIZE(shared_classes)];
    uint32_t layout_class, layout_getter;
    uint32_t lobby_card, character_card, character_getter;
    uint32_t texture_class, xbox_card, playstation_card, xbox_package, playstation_package;
};

_Static_assert(offsetof(struct UnrealObject, name) == 0x18, "Unexpected name offset");
_Static_assert(offsetof(struct UnrealObject, outer) == 0x20, "Unexpected outer offset");
_Static_assert(sizeof(struct LayoutInputDevice) == 16, "Unexpected HazeInputDevice layout");
_Static_assert(sizeof(struct UnrealObjectItem) == 24, "Unexpected object item size");

typedef uint64_t *(*MakeName)(uint64_t *out_name, const wchar_t *text, int mode);
typedef void (*ProcessEvent)(struct UnrealObject *widget, const struct UnrealObject *function,
                             void *parameters, void *frame);
typedef void (*SetImageBrush)(struct UnrealObject *widget, const void *brush);

static INIT_ONCE names_once = INIT_ONCE_STATIC_INIT;
static struct LayoutNames names;
static const BYTE *image;
static ProcessEvent original_process_event;
static SetImageBrush original_set_image_brush;
static __declspec(thread) bool in_shared_menu;

static uint32_t NameIndex(const wchar_t *text)
{
    const MakeName make_name = (MakeName)(const void *)(image + NAME_FROM_STRING_RVA);
    uint64_t name = 0;
    make_name(&name, text, 1);
    return (uint32_t)name;
}

static BOOL CALLBACK ResolveLayoutNames(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;
    for (unsigned i = 0; i < ARRAYSIZE(shared_classes); ++i)
        names.shared[i] = NameIndex(shared_classes[i]);
    names.layout_class = NameIndex(L"WBP_ControllerLayout_C");
    // This is the reflected function, distinct from the generated brush-binding name.
    names.layout_getter = NameIndex(L"Get Contoller Image");
    names.lobby_card = NameIndex(L"WBP_Lobby_PlayerSlot_C");
    names.character_card = NameIndex(L"WBP_CharacterSelect_Indicator_C");
    names.character_getter = NameIndex(L"Get_Indicator_Brush");
    names.texture_class = NameIndex(L"Texture2D");
    names.xbox_card = NameIndex(L"ControllerIcon_XBOX");
    names.playstation_card = NameIndex(L"ControllerIcon_PS4");
    names.xbox_package = NameIndex(L"/Game/GUI/ControllerIcon/Windows/ControllerIcon_XBOX");
    names.playstation_package = NameIndex(L"/Game/GUI/ControllerIcon/Windows/ControllerIcon_PS4");
    return TRUE;
}

static uint32_t ClassName(const struct UnrealObject *object)
{
    return object && object->class_object ? (uint32_t)object->class_object->name : 0;
}

static bool IsSharedMenu(uint32_t class_name)
{
    if (!class_name)
        return false;
    for (unsigned i = 0; i < ARRAYSIZE(names.shared); ++i) {
        if (class_name == names.shared[i])
            return true;
    }
    return false;
}

static const struct LayoutInputDevice *CardDevice(const struct UnrealObject *widget, uint32_t class_name)
{
    if (class_name == names.lobby_card)
        return (const void *)((const BYTE *)widget + LOBBY_DEVICE_OFFSET);
    if (class_name == names.character_card)
        return (const void *)((const BYTE *)widget + CHARACTER_DEVICE_OFFSET);
    return NULL;
}

uint64_t AwayOutMenuIconFamily(const void *widget, uint64_t family)
{
    if (!image)
        return AwayOutDisplayFamily(-1, family, true);
    InitOnceExecuteOnce(&names_once, ResolveLayoutNames, NULL, NULL);
    bool shared = in_shared_menu;
    const struct UnrealObject *object = widget;
    for (unsigned depth = 0; object && depth < 12; ++depth, object = object->outer) {
        const uint32_t class_name = ClassName(object);
        const struct LayoutInputDevice *device = class_name ? CardDevice(object, class_name) : NULL;
        if (device && (device->connection_flags & 0xff))
            return AwayOutDisplayFamily(device->controller_id, family, false);
        shared |= IsSharedMenu(class_name);
    }
    return shared ? AwayOutSharedMenuFamily(family) : AwayOutDisplayFamily(-1, family, true);
}

static void DrawControllerLayout(struct UnrealObject *widget, const struct UnrealObject *function,
                                 void *parameters, void *frame)
{
    InitOnceExecuteOnce(&names_once, ResolveLayoutNames, NULL, NULL);
    const uint32_t class_name = ClassName(widget);
    const bool layout = class_name && class_name == names.layout_class;
    const bool character = class_name && class_name == names.character_card;
    struct LayoutInputDevice *device = NULL;
    uint64_t original_type = 0, display_type = 0;
    if ((layout || character) && function && parameters && function->outer == widget->class_object &&
        (uint32_t)function->name == (layout ? names.layout_getter : names.character_getter)) {
        uint16_t size, return_offset;
        memcpy(&size, (const BYTE *)function + FUNCTION_PARAMS_SIZE_OFFSET, sizeof(size));
        memcpy(&return_offset, (const BYTE *)function + FUNCTION_RETURN_OFFSET, sizeof(return_offset));
        if (size == BRUSH_SIZE && return_offset == 0) {
            device = (void *)((BYTE *)widget + (layout ? LAYOUT_DEVICE_OFFSET : CHARACTER_DEVICE_OFFSET));
            original_type = device->controller_type;
            display_type = layout ? AwayOutSharedMenuFamily(original_type) :
                AwayOutDisplayFamily(device->controller_id, original_type, false);
            device->controller_type = display_type;
        }
    }

    const bool saved_context = in_shared_menu;
    in_shared_menu |= IsSharedMenu(class_name);
    original_process_event(widget, function, parameters, frame);
    in_shared_menu = saved_context;
    if (device && device->controller_type == display_type)
        device->controller_type = original_type;
}

static const struct UnrealObject *ReadCardTexture(const struct UnrealObjectArray *array, int32_t index,
                                                  uint32_t name, uint32_t package)
{
    if (index < 0 || index >= array->count)
        return NULL;
    const struct UnrealObjectItem *item = &array->items[index];
    const struct UnrealObject *object = item->object;
    if (!object || (item->flags & 0x30000000u) || object->index != index ||
        (uint32_t)object->name != name || !object->outer ||
        (uint32_t)object->outer->name != package || ClassName(object) != names.texture_class)
        return NULL;
    return object;
}

static bool FindCardTextures(const struct UnrealObject **xbox, const struct UnrealObject **playstation)
{
    static __declspec(thread) int32_t xbox_index = -1, playstation_index = -1;
    static __declspec(thread) ULONGLONG last_lookup;
    const struct UnrealObjectArray *array = (const void *)(image + OBJECT_ARRAY_RVA);
    if (!array->items || array->count < 1 || array->count > array->capacity || array->capacity > 0x200000)
        return false;

    *xbox = ReadCardTexture(array, xbox_index, names.xbox_card, names.xbox_package);
    *playstation = ReadCardTexture(array, playstation_index, names.playstation_card, names.playstation_package);
    if (*xbox && *playstation)
        return true;
    const ULONGLONG now = GetTickCount64();
    if (last_lookup && now - last_lookup < 500)
        return false;
    last_lookup = now;

    for (int32_t i = 0; i < array->count && (!*xbox || !*playstation); ++i) {
        if (!*xbox && (*xbox = ReadCardTexture(array, i, names.xbox_card, names.xbox_package)))
            xbox_index = i;
        if (!*playstation && (*playstation = ReadCardTexture(array, i, names.playstation_card, names.playstation_package)))
            playstation_index = i;
    }
    return *xbox && *playstation;
}

static void DrawLobbyImage(struct UnrealObject *widget, const void *brush)
{
    InitOnceExecuteOnce(&names_once, ResolveLayoutNames, NULL, NULL);
    const struct UnrealObject *owner = widget ? widget->outer : NULL;
    for (unsigned depth = 0; owner && depth < 8 && ClassName(owner) != names.lobby_card; ++depth)
        owner = owner->outer;

    if (brush && owner && names.lobby_card && ClassName(owner) == names.lobby_card) {
        const struct UnrealObject *card_image;
        memcpy(&card_image, (const BYTE *)owner + LOBBY_IMAGE_OFFSET, sizeof(card_image));
        const struct LayoutInputDevice *device = CardDevice(owner, names.lobby_card);
        if (card_image == widget && (device->connection_flags & 0xff) &&
            AwayOutDisplayFamily(device->controller_id, device->controller_type, false) != device->controller_type) {
            const struct UnrealObject *xbox, *playstation;
            if (FindCardTextures(&xbox, &playstation)) {
                for (size_t i = 0; i < BRUSH_SIZE; i += sizeof(xbox)) {
                    const struct UnrealObject *texture;
                    memcpy(&texture, (const BYTE *)brush + i, sizeof(texture));
                    if (texture != xbox)
                        continue;
                    __declspec(align(16)) BYTE local[BRUSH_SIZE];
                    memcpy(local, brush, sizeof(local));
                    memcpy(local + i, &playstation, sizeof(playstation));
                    original_set_image_brush(widget, local);
                    return;
                }
            }
        }
    }
    original_set_image_brush(widget, brush);
}

static void PatchWidgetVtable(unsigned int rva, const BYTE *event)
{
    PVOID volatile *slot = (PVOID volatile *)(image + rva + PROCESS_EVENT_VTABLE_OFFSET);
    DWORD previous;
    if (*slot != (const void *)event || !VirtualProtect((PVOID)slot, sizeof(*slot), PAGE_READWRITE, &previous))
        return;

    InterlockedCompareExchangePointer(slot, (PVOID)DrawControllerLayout, (PVOID)event);
    DWORD ignored;
    VirtualProtect((PVOID)slot, sizeof(*slot), previous, &ignored);
}

void AwayOutInstallLayout(const BYTE *verified_image)
{
    static const BYTE make_name[] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8b, 0xd9};
    static const BYTE process_event[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55};
    const BYTE *event = verified_image + PROCESS_EVENT_RVA;
    if (memcmp(verified_image + NAME_FROM_STRING_RVA, make_name, sizeof(make_name)) ||
        memcmp(event, process_event, sizeof(process_event)))
        return;

    image = verified_image;
    original_process_event = (ProcessEvent)(const void *)event;
    PatchWidgetVtable(LAYOUT_WIDGET_VTABLE_RVA, event);
    PatchWidgetVtable(MODAL_WIDGET_VTABLE_RVA, event);
    PatchWidgetVtable(LOBBY_WIDGET_VTABLE_RVA, event);
}

void AwayOutInstallLobbyImage(void)
{
    if (!image)
        return;
    static const BYTE image_setter[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x70};
    static const BYTE get_object[] = {0x44, 0x8b, 0x41, 0x04, 0x45, 0x85, 0xc0, 0x74, 0x60};
    LPVOID target = (LPVOID)(image + SET_IMAGE_BRUSH_RVA);
    if (memcmp(target, image_setter, sizeof(image_setter)) ||
        memcmp(image + GET_WEAK_OBJECT_RVA, get_object, sizeof(get_object)))
        return;

    if (MH_CreateHook(target, (LPVOID)DrawLobbyImage, (LPVOID *)&original_set_image_brush) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
}
