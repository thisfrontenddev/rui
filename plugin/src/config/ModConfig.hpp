#pragma once
#include <string>
#include <vector>

namespace NightUI {

struct ModConfig {
    std::string mod;
    std::string entryPage;
    std::string pagesDir;
    std::string componentsDir;
    std::string stylesDir;
    std::string injectType;      // "hotkey", "inventory-button", etc.
    std::string injectLabel;
    std::string injectIcon;
    std::vector<std::string> dependencies;

    // Minimal YAML parser -- handles flat key: "value" and one level of nesting
    static ModConfig Parse(const std::string& yaml);
};

} // namespace NightUI
