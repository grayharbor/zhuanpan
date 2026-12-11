// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "esp_gsp.h"

esp_gsp_err_t decision_ui_init(esp_gsp_handle_t ui);
void decision_ui_deinit(esp_gsp_handle_t ui);
void decision_ui_seed(unsigned int seed);
/* Safe from the native button callback task. */
void decision_ui_request_home(void);
void decision_ui_request_language(void);
