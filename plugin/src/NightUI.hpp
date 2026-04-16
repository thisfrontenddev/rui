#pragma once
#include <string>
#include <unordered_map>
#include <filesystem>
#include "config/ModConfig.hpp"
#include "parser/ASTNode.hpp"

namespace NightUI {

struct RegisteredMod {
    ModConfig config;
    std::filesystem::path basePath;                          // mod root directory
    std::unordered_map<std::string, std::unique_ptr<PageNode>> pageCache; // parsed ASTs
};

class NightUISystem {
public:
    static NightUISystem& Get();

    // Scan for nightui.yml files in the game's mod directories
    void Initialize();
    void Shutdown();

    // Register a mod manually (for testing or redscript API)
    bool RegisterMod(const std::string& modName, const std::filesystem::path& basePath);

    // Open a mod's entry page
    bool Open(const std::string& modName);

    // Get a registered mod's config
    const RegisteredMod* GetMod(const std::string& modName) const;

    // Parse and cache a page from a mod
    PageNode* GetOrParsePage(const std::string& modName, const std::string& pageName);

private:
    NightUISystem() = default;
    std::unordered_map<std::string, RegisteredMod> mods_;
    bool initialized_ = false;
};

} // namespace NightUI
