#pragma once
#include <string>
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>

namespace NightUI {

class ThemeManager {
public:
    static ThemeManager& Get();

    // Bind a widget's color property to a palette role (e.g., "accent", "primary")
    // Calls inkWidget::BindProperty() so theme changes propagate automatically
    void BindPaletteRole(RED4ext::IScriptable* widget,
                         const std::string& propertyName,
                         const std::string& role);

    // Apply a hard-coded color (logs warning in dev mode)
    void SetHardColor(RED4ext::IScriptable* widget,
                      const std::string& hexColor);

private:
    ThemeManager() = default;
};

} // namespace NightUI
