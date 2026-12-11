idf_component_register(
    SRCS "decision_feedback.c"
    INCLUDE_DIRS "include"
    REQUIRES
        esp-mosaico-bsp
        esp_codec_dev
        nvs_flash
        freertos
)

# The confirmation clip is converted at authoring time to 16 kHz mono PCM
# and embedded in the application. Playback never depends on a filesystem
# or a runtime media decoder.
target_add_binary_data(${COMPONENT_LIB}
    "../../ui/assets/gogogo_departure.pcm" BINARY
    RENAME_TO gogogo_departure_pcm)
