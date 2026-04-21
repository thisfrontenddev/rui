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

# Register each Catch2 TEST_CASE as an individual ctest entry so
# `ctest --test-dir build` can discover, filter, and parallelize them.
# DISCOVERY_MODE PRE_TEST defers enumeration to ctest-run time, which is
# more reliable than the default POST_BUILD mode on Windows multi-config
# generators (Visual Studio).
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(RuiTests
    DISCOVERY_MODE PRE_TEST
)
