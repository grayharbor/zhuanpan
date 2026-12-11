idf_component_register(
    SRCS
        "board_display.c"
        "ui_bundle.c"
        "iris_screen_mirror.c"
    INCLUDE_DIRS "include"
    REQUIRES
        esp-gsp
        esp-mosaico-bsp
        esp_iris
        esp_display_present
        esp_lcd
        esp_partition
        mbedtls
        freertos
)

# Observe the renderer's little-endian RGB565 regions before the display
# presenter converts them to the panel's wire byte order.
target_link_options(${COMPONENT_LIB} INTERFACE
    "-Wl,--wrap=esp_display_presenter_submit_buffer")
