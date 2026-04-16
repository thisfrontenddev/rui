#include "NightUI.hpp"
#include "parser/Lexer.hpp"
#include "parser/Parser.hpp"
#include <fstream>
#include <sstream>

namespace NightUI {

NightUISystem& NightUISystem::Get() {
    static NightUISystem instance;
    return instance;
}

void NightUISystem::Initialize() {
    if (initialized_) return;
    // TODO: Scan game mod directories for nightui.yml files
    initialized_ = true;
}

void NightUISystem::Shutdown() {
    mods_.clear();
    initialized_ = false;
}

bool NightUISystem::RegisterMod(const std::string& modName, const std::filesystem::path& basePath) {
    auto configPath = basePath / "nightui.yml";
    if (!std::filesystem::exists(configPath)) return false;

    std::ifstream file(configPath);
    std::stringstream buffer;
    buffer << file.rdbuf();

    auto config = ModConfig::Parse(buffer.str());
    if (config.mod.empty()) return false;

    RegisteredMod mod;
    mod.config = std::move(config);
    mod.basePath = basePath;
    mods_[modName] = std::move(mod);
    return true;
}

bool NightUISystem::Open(const std::string& modName) {
    auto it = mods_.find(modName);
    if (it == mods_.end()) return false;

    auto& mod = it->second;
    auto* page = GetOrParsePage(modName, mod.config.entryPage);
    if (!page) return false;

    // TODO: Pass page to Renderer to create ink widgets
    return true;
}

const RegisteredMod* NightUISystem::GetMod(const std::string& modName) const {
    auto it = mods_.find(modName);
    return it != mods_.end() ? &it->second : nullptr;
}

PageNode* NightUISystem::GetOrParsePage(const std::string& modName, const std::string& pageName) {
    auto modIt = mods_.find(modName);
    if (modIt == mods_.end()) return nullptr;

    auto& mod = modIt->second;

    // Check cache
    auto cacheIt = mod.pageCache.find(pageName);
    if (cacheIt != mod.pageCache.end()) {
        return cacheIt->second.get();
    }

    // Parse from file
    auto filePath = mod.basePath / mod.config.pagesDir / (pageName + ".inkx");
    if (!std::filesystem::exists(filePath)) return nullptr;

    std::ifstream file(filePath);
    std::stringstream buffer;
    buffer << file.rdbuf();

    auto lexResult = Lex(buffer.str(), filePath.string());
    if (!lexResult.errors.empty()) return nullptr;

    auto parseResult = Parse(lexResult.tokens);
    if (!parseResult.errors.empty() || !parseResult.page) return nullptr;

    auto* ptr = parseResult.page.get();
    mod.pageCache[pageName] = std::move(parseResult.page);
    return ptr;
}

} // namespace NightUI
