add_library(NightUI SHARED
    src/Main.cpp
    src/NightUI.cpp
    src/parser/Lexer.cpp
    src/parser/Parser.cpp
    src/config/ModConfig.cpp
    src/renderer/Renderer.cpp
    src/renderer/ThemeManager.cpp
    src/runtime/InputManager.cpp
    src/runtime/Binder.cpp
)

target_include_directories(NightUI PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(NightUI PRIVATE
    RED4ext.SDK
)

set_target_properties(NightUI PROPERTIES
    OUTPUT_NAME "NightUI"
    SUFFIX ".dll"
)
