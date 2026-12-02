#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    PERSONA5_DEFAULT_RGB = 0xff0000,
    PERSONA5_FUSION_WARNING_RGB = 0xffa519
};

struct Persona5WorldFeedback {
    uint32_t rgb;
    bool palace_alert;
    bool mementos;
    bool reaper_nearby;
    bool fusion_warning;
    bool velvet_room;
};

struct Persona5WorldFeedback Persona5ReadWorldFeedback(void);
