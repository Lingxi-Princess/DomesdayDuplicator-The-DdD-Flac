find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(audiosync_tests
    audiosync_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../DomesdayDuplicator/audiosynchronizer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../DomesdayDuplicator/configuration.cpp
)
target_include_directories(audiosync_tests PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../DomesdayDuplicator)
target_link_libraries(audiosync_tests PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
add_test(NAME audio_sync_tests COMMAND audiosync_tests)
