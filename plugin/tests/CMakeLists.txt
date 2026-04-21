add_executable(RuiTests
    test_main.cpp
    test_lexer.cpp
    test_parser.cpp
    test_observable.cpp
    test_config.cpp
    ../src/parser/Lexer.cpp
    ../src/parser/Parser.cpp
    ../src/config/ModConfig.cpp
)

target_include_directories(RuiTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

target_link_libraries(RuiTests PRIVATE
    Catch2::Catch2WithMain
)
