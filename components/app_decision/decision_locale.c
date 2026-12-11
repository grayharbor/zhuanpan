// SPDX-License-Identifier: Apache-2.0

#include "decision_locale.h"

#if defined(DECISION_UI_PC_SIM)

static int s_lang;

int decision_locale_current(void) { return s_lang; }

void decision_locale_load(void) {}

bool decision_locale_save(int lang)
{
    if (lang != 1 && lang != 2) return false;
    s_lang = lang;
    return true;
}

#else

#include "nvs.h"

static int s_lang;

static bool lang_ok(int lang) { return lang == 1 || lang == 2; }

int decision_locale_current(void) { return s_lang; }

void decision_locale_load(void)
{
    nvs_handle_t handle;
    uint32_t value = 0;
    s_lang = 0;
    if (nvs_open_from_partition("sysmeta", "vibe_prefs", NVS_READONLY, &handle) != ESP_OK) {
        return;
    }
    if (nvs_get_u32(handle, "lang", &value) == ESP_OK && lang_ok((int)value)) {
        s_lang = (int)value;
    }
    nvs_close(handle);
}

bool decision_locale_save(int lang)
{
    nvs_handle_t handle;
    if (!lang_ok(lang)) return false;
    if (nvs_open_from_partition("sysmeta", "vibe_prefs", NVS_READWRITE, &handle) != ESP_OK) {
        return false;
    }
    if (nvs_set_u32(handle, "lang", (uint32_t)lang) != ESP_OK || nvs_commit(handle) != ESP_OK) {
        nvs_close(handle);
        return false;
    }
    nvs_close(handle);
    s_lang = lang;
    return true;
}

#endif

bool decision_locale_is_english(void) { return s_lang == 1; }
