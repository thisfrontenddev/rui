add_library(Rui SHARED
    src/Main.cpp
    src/Rui.cpp
    src/parser/Lexer.cpp
    src/parser/Parser.cpp
    src/config/ModConfig.cpp
    src/renderer/Renderer.cpp
    src/renderer/ThemeManager.cpp
    src/runtime/InputManager.cpp
    src/runtime/Binder.cpp
)

target_include_directories(Rui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(Rui PRIVATE
    RED4ext.SDK
)

set_target_properties(Rui PROPERTIES
    OUTPUT_NAME "Rui"
    SUFFIX ".dll"
)

add_subdirectory(tests)
