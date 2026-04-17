#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>
#include "config/ModConfig.hpp"
#include "parser/ASTNode.hpp"

namespace NightUI {

// Global SDK context -- set once during Load, used by renderer and logging
void SetSdkContext(RED4ext::v1::PluginHandle handle, const RED4ext::v1::Sdk* sdk);
RED4ext::v1::PluginHandle GetPluginHandle();
const RED4ext::v1::Sdk* GetSdk();

// High-level render entry point callable from redscript bridge
bool RenderPageIntoWidget(RED4ext::IScriptable* parentWidget,
                          const std::string& modName,
                          const std::string& pageName);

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

    // Get sorted list of registered mod names (stable ordering for index-based access)
    std::vector<std::string> GetModNames() const;

    // Parse and cache a page from a mod
    PageNode* GetOrParsePage(const std::string& modName, const std::string& pageName);

private:
    NightUISystem() = default;
    std::unordered_map<std::string, RegisteredMod> mods_;
    bool initialized_ = false;
};

} // namespace NightUI
