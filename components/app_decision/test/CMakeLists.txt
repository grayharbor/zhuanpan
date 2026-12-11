cmake_minimum_required(VERSION 3.16)
project(app_decision_test LANGUAGES C)

add_executable(decision_data_test
    test_decision_data.c
    ../decision_data.c
    ../decision_locale.c)
target_include_directories(decision_data_test PRIVATE ../include)
target_compile_definitions(decision_data_test PRIVATE DECISION_UI_PC_SIM=1)
if(MSVC)
    target_compile_options(decision_data_test PRIVATE /utf-8)
endif()
