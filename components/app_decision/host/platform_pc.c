// SPDX-License-Identifier: Apache-2.0

#include <stdio.h>

#include "gsp_sim_bridge.h"
#include "decision_ui.h"

esp_gsp_err_t gsp_bridge_app_init(esp_gsp_handle_t ui)
{
    decision_ui_seed(0x50434D53u);
    return decision_ui_init(ui);
}

void gsp_bridge_app_deinit(esp_gsp_handle_t ui)
{
    decision_ui_deinit(ui);
    fprintf(stderr, "biexiangliao_backend: stopped\n");
}
