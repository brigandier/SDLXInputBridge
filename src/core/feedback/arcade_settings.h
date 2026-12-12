#pragma once

#include "arcade_triggers.h"
#include <wchar.h>

struct ArcadeTriggerConfig ReadArcadeTriggerConfig(const wchar_t *path,
    const wchar_t *profile, const wchar_t *family, unsigned int vendor,
    unsigned int product, bool profile_default);
