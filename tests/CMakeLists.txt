add_executable(RuiTests
    test_main.cpp
    test_lexer.cpp
    test_parser.cpp
    test_observable.cpp
    test_config.cpp
    ../plugin/src/parser/Lexer.cpp
    ../plugin/src/parser/Parser.cpp
    ../plugin/src/config/ModConfig.cpp
)

target_include_directories(RuiTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../plugin/src
)

target_link_libraries(RuiTests PRIVATE
    Catch2::Catch2WithMain
)
