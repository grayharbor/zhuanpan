// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdbool.h>

/* sysmeta / vibe_prefs / lang. 1 is English, 2 is Simplified Chinese.
 * 0 means the key is absent or unreadable. Never erases NVS. */
int decision_locale_current(void);
void decision_locale_load(void);
/* False leaves the previous language unchanged. */
bool decision_locale_save(int lang);
bool decision_locale_is_english(void);
