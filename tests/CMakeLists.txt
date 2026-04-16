add_executable(NightUITests
    test_main.cpp
)

target_include_directories(NightUITests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../plugin/src
)

target_link_libraries(NightUITests PRIVATE
    Catch2::Catch2WithMain
)
