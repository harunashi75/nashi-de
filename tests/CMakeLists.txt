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

add_executable(tst_windowbridge
    tst_windowbridge.cpp
)

target_link_libraries(tst_windowbridge
    PRIVATE
        nashi-logic
        Qt6::Test
)

add_test(NAME windowbridge COMMAND tst_windowbridge)

add_executable(tst_taskmanager
    tst_taskmanager.cpp
)

target_link_libraries(tst_taskmanager
    PRIVATE
        nashi-logic
        Qt6::Test
)

add_test(NAME taskmanager COMMAND tst_taskmanager)

# Messages en anglais et pas d'affichage nécessaire
set_tests_properties(controllogic windowbridge taskmanager PROPERTIES
    ENVIRONMENT "LC_ALL=C;QT_QPA_PLATFORM=offscreen"
)
