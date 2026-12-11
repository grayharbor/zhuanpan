cmake_minimum_required(VERSION 3.20)
project(biexiangliao_backend LANGUAGES C)

if(NOT ESP_GSP_COMPONENT_DIR AND DEFINED ENV{ESP_GSP_COMPONENT_DIR})
    set(ESP_GSP_COMPONENT_DIR "$ENV{ESP_GSP_COMPONENT_DIR}")
endif()
if(NOT ESP_GSP_COMPONENT_DIR)
    foreach(candidate IN ITEMS
            "${CMAKE_CURRENT_LIST_DIR}/../../../managed_components/espressif__esp-gsp")
        get_filename_component(candidate "${candidate}" ABSOLUTE)
        if(EXISTS "${candidate}/tools/sim_bridge/CMakeLists.txt")
            set(ESP_GSP_COMPONENT_DIR "${candidate}")
            break()
        endif()
    endforeach()
endif()
if(NOT EXISTS "${ESP_GSP_COMPONENT_DIR}/tools/sim_bridge/CMakeLists.txt")
    message(FATAL_ERROR
        "Install espressif/esp-gsp first, or set ESP_GSP_COMPONENT_DIR")
endif()

add_subdirectory("${ESP_GSP_COMPONENT_DIR}/tools/sim_bridge" sim_bridge)
gsp_add_backend(biexangle_backend
    SOURCES
        ../decision_ui.c
        ../decision_data.c
        ../decision_locale.c
        ../decision_art.c
        ../../app_feedback/decision_feedback_stub.c
        platform_pc.c
    INCLUDE_DIRECTORIES
        ../include
        ../../app_feedback/include
    SCENES
        ../../../ui/scenes/00_splash.json
        ../../../ui/scenes/01_home.json
        ../../../ui/scenes/02_draw.json
        ../../../ui/scenes/03_result.json
        ../../../ui/scenes/04_language.json)

# sim_bridge 1.4 does not expose static-component position animation.  Keep a
# widget-based preview fallback while the firmware uses the native compositor.
target_compile_definitions(biexangle_backend PRIVATE DECISION_UI_PC_SIM=1)
