// SPDX-License-Identifier: Apache-2.0

#include "decision_ui.h"

#include "bsp/esp_mosaico.h"
#include "button_gpio.h"
#include "iot_button.h"

static button_handle_t s_buttons[BSP_BUTTON_NUM];
static button_handle_t s_boot_button;

static void ai_button_cb(void *button, void *ctx)
{
    (void)button;
    (void)ctx;
    decision_ui_request_home();
}

static void boot_button_cb(void *button, void *ctx)
{
    (void)button;
    (void)ctx;
    decision_ui_request_language();
}

void decision_device_input_init(void)
{
    int count = 0;
    if (bsp_iot_button_create(s_buttons, &count, BSP_BUTTON_NUM) == ESP_OK &&
        count > BSP_BUTTON_AI && s_buttons[BSP_BUTTON_AI]) {
        (void)iot_button_register_cb(s_buttons[BSP_BUTTON_AI], BUTTON_SINGLE_CLICK,
                                     NULL, ai_button_cb, NULL);
    }

    const button_config_t common = {0};
    const button_gpio_config_t boot = {
        .gpio_num = BSP_BUTTON_BOOT_GPIO,
        .active_level = BSP_BUTTON_ACTIVE_LEVEL,
        .enable_power_save = true,
        .disable_pull = false,
    };
    if (iot_button_new_gpio_device(&common, &boot, &s_boot_button) == ESP_OK &&
        s_boot_button) {
        (void)iot_button_register_cb(s_boot_button, BUTTON_SINGLE_CLICK,
                                     NULL, boot_button_cb, NULL);
    }
}
