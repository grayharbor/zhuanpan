// SPDX-License-Identifier: Apache-2.0

#include "decision_ui.h"

#include "bsp/esp_mosaico.h"
#include "iot_button.h"

static button_handle_t s_buttons[BSP_BUTTON_NUM];

static void ai_button_cb(void *button, void *ctx)
{
    (void)button;
    (void)ctx;
    decision_ui_request_home();
}

void decision_device_input_init(void)
{
    int count = 0;
    if (bsp_iot_button_create(s_buttons, &count, BSP_BUTTON_NUM) != ESP_OK ||
        count <= BSP_BUTTON_AI || !s_buttons[BSP_BUTTON_AI]) return;
    (void)iot_button_register_cb(s_buttons[BSP_BUTTON_AI], BUTTON_SINGLE_CLICK,
                                 NULL, ai_button_cb, NULL);
}
