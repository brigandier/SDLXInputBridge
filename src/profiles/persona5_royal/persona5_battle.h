#pragma once

#include <stdbool.h>

bool Persona5BattleObserverAttempted(void);
void EnablePersona5BattleObserver(void);
enum Persona5BattleOpening {
    PERSONA5_NORMAL_OPENING,
    PERSONA5_PARTY_AMBUSH,
    PERSONA5_PARTY_SURPRISED
};

struct Persona5BattleFeedback {
    enum Persona5BattleOpening opening;
    unsigned int character;
    unsigned int showtime_pair;
    unsigned int baton_pair;
    unsigned int baton_percent;
    bool showtime_ending;
    bool all_out_impact;
    bool victory;
    bool hold_up_wait;
    unsigned int weakness_color;
    bool futaba_flash;
    bool active;
};

struct Persona5BattleFeedback Persona5ReadBattleFeedback(void);
