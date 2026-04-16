#include "ThemeManager.hpp"
#include <RED4ext/RTTISystem.hpp>
#include <RED4ext/Scripting/Stack.hpp>
#include <RED4ext/Scripting/Utils.hpp>

namespace NightUI {

ThemeManager& ThemeManager::Get() {
    static ThemeManager instance;
    return instance;
}

void ThemeManager::BindPaletteRole(RED4ext::IScriptable* widget,
                                    const std::string& propertyName,
                                    const std::string& role) {
    // TODO: Map role names to game style property paths
    // Then call inkWidget::BindProperty(propertyName, stylePath)
    // This requires investigating the game's actual style resource paths
    // for each palette role (accent, primary, danger, muted, etc.)
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* widgetClass = rtti->GetClass("inkWidget");
    if (!widgetClass) return;

    auto* bindFunc = widgetClass->GetFunction("BindProperty");
    if (!bindFunc) return;

    RED4ext::CName prop(propertyName.c_str());
    RED4ext::CName style(role.c_str()); // TODO: map role to actual style path

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("CName"), &prop);
    args.emplace_back(rtti->GetType("CName"), &style);

    bool result = false;
    RED4ext::ExecuteFunction(widget, bindFunc, &result, args);
}

void ThemeManager::SetHardColor(RED4ext::IScriptable* widget,
                                 const std::string& hexColor) {
    // TODO: Parse hex color, call SetTintColor
    // Log warning: "hard-coded color won't follow theme changes"
}

} // namespace NightUI
