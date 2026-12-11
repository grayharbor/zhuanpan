idf_component_register(
    SRCS "decision_device_input.c"
    INCLUDE_DIRS "include"
    REQUIRES
        app_decision
        esp-mosaico-bsp
        button
)
