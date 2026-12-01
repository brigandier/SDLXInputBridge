#pragma once

#include <stdbool.h>
#include <stdint.h>

bool AwayOutShouldEnableIcons(void);
void EnableAwayOutIcons(void);


uint64_t AwayOutDisplayFamily(int32_t controller_id, uint64_t family, bool allow_family_fallback);
uint64_t AwayOutSharedMenuFamily(uint64_t family);
