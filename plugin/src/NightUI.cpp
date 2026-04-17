#include "NightUI.hpp"
#include "renderer/Renderer.hpp"
#include "parser/Lexer.hpp"
#include "parser/Parser.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace NightUI {

// ---------------------------------------------------------------------------
// Global SDK context
// ---------------------------------------------------------------------------
static RED4ext::v1::PluginHandle s_pluginHandle = nullptr;
static const RED4ext::v1::Sdk* s_sdk = nullptr;

void SetSdkContext(RED4ext::v1::PluginHandle handle, const RED4ext::v1::Sdk* sdk) {
    s_pluginHandle = handle;
    s_sdk = sdk;
}

RED4ext::v1::PluginHandle GetPluginHandle() { return s_pluginHandle; }
const RED4ext::v1::Sdk* GetSdk()            { return s_sdk; }

// ---------------------------------------------------------------------------
// RenderPageIntoWidget -- bridge callable from redscript / CET
// ---------------------------------------------------------------------------
bool RenderPageIntoWidget(RED4ext::IScriptable* parentWidget,
                          const std::string& modName,
                          const std::string& pageName) {
    if (!parentWidget) return false;

    auto* page = NightUISystem::Get().GetOrParsePage(modName, pageName);
    if (!page) {
        if (s_sdk) s_sdk->logger->Warn(s_pluginHandle,
            ("NightUI: page not found: " + modName + "/" + pageName).c_str());
        return false;
    }

    // Clear stale subscriptions before re-rendering (zero per-frame cost)
    NightUISystem::Get().ClearBindings(modName);

    RenderContext ctx{s_pluginHandle, s_sdk, modName};
    auto result = RenderPage(*page, parentWidget, ctx);

    // Persist widget ID map for GetWidgetByID lookups
    NightUISystem::Get().StoreWidgetIdMap(modName, std::move(result.idMap));

    return !result.rootWidget.Expired();
}

// ---------------------------------------------------------------------------
// Resolve the game root directory from our DLL location
// DLL is at <game>/red4ext/plugins/NightUI/NightUI.dll  =>  game root is 4 levels up
// ---------------------------------------------------------------------------
static std::filesystem::path ResolveGameRoot() {
#ifdef _WIN32
    HMODULE hModule = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                       GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ResolveGameRoot),
                       &hModule);
    if (hModule) {
        wchar_t path[MAX_PATH];
        if (GetModuleFileNameW(hModule, path, MAX_PATH) > 0) {
            // .../red4ext/plugins/NightUI/NightUI.dll  -> go up 4 times
            auto dllDir = std::filesystem::path(path).parent_path();
            return dllDir.parent_path().parent_path().parent_path();
        }
    }
#endif
    // Fallback: assume current working directory is game root
    return std::filesystem::current_path();
}

// ---------------------------------------------------------------------------
// NightUISystem
// ---------------------------------------------------------------------------
NightUISystem& NightUISystem::Get() {
    static NightUISystem instance;
    return instance;
}

void NightUISystem::Initialize() {
    if (initialized_) return;

    auto gameRoot = ResolveGameRoot();
    auto modsDir = gameRoot / "r6" / "nightui";

    int count = 0;
    std::error_code ec;
    if (std::filesystem::exists(modsDir, ec)) {
        for (auto& entry : std::filesystem::directory_iterator(modsDir, ec)) {
            if (!entry.is_directory(ec)) continue;

            auto configPath = entry.path() / "nightui.yml";
            if (!std::filesystem::exists(configPath, ec)) continue;

            auto modDir = entry.path().filename().string();
            if (RegisterMod(modDir, entry.path())) {
                if (s_sdk) s_sdk->logger->Info(s_pluginHandle,
                    ("NightUI: registered mod '" + modDir + "'").c_str());
                ++count;
            }
        }
    }

    if (s_sdk) s_sdk->logger->Info(s_pluginHandle,
        ("NightUI: auto-scan complete, " + std::to_string(count) + " mod(s) found").c_str());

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

std::vector<std::string> NightUISystem::GetModNames() const {
    std::vector<std::string> names;
    names.reserve(mods_.size());
    for (const auto& [name, mod] : mods_) {
        names.push_back(name);
    }
    std::sort(names.begin(), names.end());
    return names;
}

Observable<std::string>* NightUISystem::GetOrCreateObservable(const std::string& modName, const std::string& name) {
    auto modIt = mods_.find(modName);
    if (modIt == mods_.end()) return nullptr;

    auto& obs = modIt->second.observables;
    auto it = obs.find(name);
    if (it != obs.end()) return it->second.get();

    auto ptr = std::make_unique<Observable<std::string>>("");
    auto* raw = ptr.get();
    obs[name] = std::move(ptr);
    return raw;
}

Binder* NightUISystem::GetBinder(const std::string& modName) {
    auto it = mods_.find(modName);
    return it != mods_.end() ? &it->second.binder : nullptr;
}

void NightUISystem::ClearBindings(const std::string& modName) {
    auto it = mods_.find(modName);
    if (it == mods_.end()) return;
    for (auto& [name, obs] : it->second.observables) {
        obs->ClearSubscribers();
    }
}

void NightUISystem::StoreWidgetIdMap(
    const std::string& modName,
    std::unordered_map<std::string, RED4ext::WeakHandle<RED4ext::IScriptable>>&& idMap)
{
    auto it = mods_.find(modName);
    if (it != mods_.end()) {
        it->second.widgetIdMap = std::move(idMap);
    }
}

RED4ext::WeakHandle<RED4ext::IScriptable> NightUISystem::GetWidgetByID(
    const std::string& modName, const std::string& widgetId)
{
    auto modIt = mods_.find(modName);
    if (modIt == mods_.end()) return {};

    auto& idMap = modIt->second.widgetIdMap;
    auto it = idMap.find(widgetId);
    if (it == idMap.end()) return {};

    return it->second;
}

int32_t NightUISystem::GetWidgetIDCount(const std::string& modName) {
    auto modIt = mods_.find(modName);
    if (modIt == mods_.end()) return 0;
    return static_cast<int32_t>(modIt->second.widgetIdMap.size());
}

std::string NightUISystem::GetWidgetIDByIndex(const std::string& modName, int32_t index) {
    auto modIt = mods_.find(modName);
    if (modIt == mods_.end()) return "";

    // Collect and sort keys for stable ordering
    std::vector<std::string> keys;
    keys.reserve(modIt->second.widgetIdMap.size());
    for (const auto& [k, v] : modIt->second.widgetIdMap) {
        keys.push_back(k);
    }
    std::sort(keys.begin(), keys.end());

    if (index < 0 || index >= static_cast<int32_t>(keys.size())) return "";
    return keys[index];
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
