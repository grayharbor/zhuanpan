idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        app_board
        app_decision
        app_input
        esp_iris
        esp-mosaico-bsp
        esp_mosaico_app_recovery
        nvs_flash
        esp-gsp
)
