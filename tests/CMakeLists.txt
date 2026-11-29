find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(tst_controllogic
    tst_controllogic.cpp
)

target_link_libraries(tst_controllogic
    PRIVATE
        nashi-logic
        Qt6::Test
)

target_compile_definitions(tst_controllogic
    PRIVATE
        NASHI_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/pactl"
)

add_test(NAME controllogic COMMAND tst_controllogic)

# Messages en anglais et pas d'affichage nécessaire
set_tests_properties(controllogic PROPERTIES
    ENVIRONMENT "LC_ALL=C;QT_QPA_PLATFORM=offscreen"
)
