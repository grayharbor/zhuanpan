// SPDX-License-Identifier: Apache-2.0

#include "decision_art.h"

#include <stdint.h>
#include <stdio.h>

#define SLOT_COUNT 11U
#define ART_COUNT 39U

/* GSP object keys are FNV-1a hashes of authored names.  Keeping the name
 * pattern here avoids a 429-entry generated-header table while still using
 * only static images embedded in the GSPB. */
static int s_draw_art[SLOT_COUNT] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
static int s_result_art = -1;

static uint32_t fnv1a(const char *name)
{
    uint32_t hash = 0x811C9DC5u;
    for (; *name; ++name) {
        hash ^= (uint8_t)*name;
        hash *= 0x01000193u;
    }
    return hash;
}

static uint32_t draw_art_key(unsigned slot, unsigned art)
{
    char name[32];
    (void)snprintf(name, sizeof(name), "slot_%u_art_%02u", slot, art);
    return fnv1a(name);
}

static uint32_t result_art_key(unsigned art)
{
    char name[24];
    (void)snprintf(name, sizeof(name), "result_art_%02u", art);
    return fnv1a(name);
}

esp_gsp_err_t decision_art_reset_draw(esp_gsp_handle_t ui)
{
    esp_gsp_err_t first_error = ESP_GSP_OK;
    for (unsigned slot = 0; slot < SLOT_COUNT; ++slot) {
        if (s_draw_art[slot] < 0) continue;
        const esp_gsp_err_t err = esp_gsp_component_set_visible(
            ui, draw_art_key(slot, (unsigned)s_draw_art[slot]), false);
        if (first_error == ESP_GSP_OK && err != ESP_GSP_OK) first_error = err;
        s_draw_art[slot] = -1;
    }
    return first_error;
}

esp_gsp_err_t decision_art_reset_result(esp_gsp_handle_t ui)
{
    if (s_result_art < 0) return ESP_GSP_OK;
    const esp_gsp_err_t err = esp_gsp_component_set_visible(
        ui, result_art_key((unsigned)s_result_art), false);
    s_result_art = -1;
    return err;
}

esp_gsp_err_t decision_art_set_draw_card(esp_gsp_handle_t ui, unsigned slot,
                                         decision_category_t category,
                                         bool cuisine_stage,
                                         size_t cuisine_index,
                                         size_t item_index)
{
    if (slot >= SLOT_COUNT) return ESP_GSP_ERR_INVALID_ARG;
    const size_t art = decision_item_art_index(category, cuisine_stage,
                                               cuisine_index, item_index);
    if (art == DECISION_ART_NONE || art >= ART_COUNT) return ESP_GSP_ERR_INVALID_ARG;
    if (s_draw_art[slot] == (int)art) return ESP_GSP_OK;
    if (s_draw_art[slot] >= 0) {
        const esp_gsp_err_t err = esp_gsp_component_set_visible(
            ui, draw_art_key(slot, (unsigned)s_draw_art[slot]), false);
        if (err != ESP_GSP_OK) return err;
    }
    const esp_gsp_err_t err = esp_gsp_component_set_visible(
        ui, draw_art_key(slot, (unsigned)art), true);
    if (err == ESP_GSP_OK) s_draw_art[slot] = (int)art;
    return err;
}

esp_gsp_err_t decision_art_set_result(esp_gsp_handle_t ui,
                                      decision_category_t category,
                                      bool cuisine_stage,
                                      size_t cuisine_index,
                                      size_t item_index)
{
    const size_t art = decision_item_art_index(category, cuisine_stage,
                                               cuisine_index, item_index);
    if (art == DECISION_ART_NONE || art >= ART_COUNT) return ESP_GSP_ERR_INVALID_ARG;
    if (s_result_art == (int)art) return ESP_GSP_OK;
    if (s_result_art >= 0) {
        const esp_gsp_err_t err = esp_gsp_component_set_visible(
            ui, result_art_key((unsigned)s_result_art), false);
        if (err != ESP_GSP_OK) return err;
    }
    const esp_gsp_err_t err = esp_gsp_component_set_visible(
        ui, result_art_key((unsigned)art), true);
    if (err == ESP_GSP_OK) s_result_art = (int)art;
    return err;
}
