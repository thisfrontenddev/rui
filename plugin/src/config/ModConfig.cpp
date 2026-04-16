#include "ModConfig.hpp"
#include <sstream>
#include <algorithm>

namespace NightUI {

static std::string Trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n\"");
    auto end = s.find_last_not_of(" \t\r\n\"");
    if (start == std::string::npos) return "";
    return s.substr(start, end - start + 1);
}

ModConfig ModConfig::Parse(const std::string& yaml) {
    ModConfig config;
    std::istringstream stream(yaml);
    std::string line;
    std::string currentSection;

    while (std::getline(stream, line)) {
        // Skip empty lines and comments
        auto trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        // Check indentation for nesting
        size_t indent = line.find_first_not_of(" \t");
        bool isNested = indent >= 2;

        auto colonPos = trimmed.find(':');
        if (colonPos == std::string::npos) continue;

        std::string key = Trim(trimmed.substr(0, colonPos));
        std::string value = Trim(trimmed.substr(colonPos + 1));

        if (isNested && !currentSection.empty()) {
            // Nested under a section
            if (currentSection == "inject") {
                if (key == "type") config.injectType = value;
                else if (key == "label") config.injectLabel = value;
                else if (key == "icon") config.injectIcon = value;
            }
        } else {
            // Top-level key
            currentSection = "";
            if (key == "mod") config.mod = value;
            else if (key == "entryPage") config.entryPage = value;
            else if (key == "pages") config.pagesDir = value;
            else if (key == "components") config.componentsDir = value;
            else if (key == "styles") config.stylesDir = value;
            else if (key == "inject") currentSection = "inject";
        }
    }

    return config;
}

} // namespace NightUI
