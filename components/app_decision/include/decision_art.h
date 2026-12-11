// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "decision_data.h"
#include "esp_gsp.h"

/* Static GSP image objects are selected only while a draw/result scene is
 * prepared.  The 16 ms animation tick never changes an art object's state. */
esp_gsp_err_t decision_art_reset_draw(esp_gsp_handle_t ui);
esp_gsp_err_t decision_art_reset_result(esp_gsp_handle_t ui);
esp_gsp_err_t decision_art_set_draw_card(esp_gsp_handle_t ui, unsigned slot,
                                         decision_category_t category,
                                         bool cuisine_stage,
                                         size_t cuisine_index,
                                         size_t item_index);
esp_gsp_err_t decision_art_set_result(esp_gsp_handle_t ui,
                                      decision_category_t category,
                                      bool cuisine_stage,
                                      size_t cuisine_index,
                                      size_t item_index);
