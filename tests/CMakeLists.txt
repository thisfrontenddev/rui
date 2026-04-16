add_executable(NightUITests
    test_main.cpp
    test_lexer.cpp
    test_parser.cpp
    test_observable.cpp
    test_config.cpp
    ../plugin/src/parser/Lexer.cpp
    ../plugin/src/parser/Parser.cpp
    ../plugin/src/config/ModConfig.cpp
)

target_include_directories(NightUITests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../plugin/src
)

target_link_libraries(NightUITests PRIVATE
    Catch2::Catch2WithMain
)
