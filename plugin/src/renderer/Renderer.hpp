#pragma once
#include "parser/ASTNode.hpp"
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>
#include <unordered_map>

namespace NightUI {

struct RenderContext {
    RED4ext::v1::PluginHandle pluginHandle;
    const RED4ext::v1::Sdk* sdk;
    std::string modName; // for observable lookups during render
};

struct RenderedPage {
    RED4ext::WeakHandle<RED4ext::IScriptable> rootWidget;
    // Map of id -> widget for event binding
    std::unordered_map<std::string, RED4ext::WeakHandle<RED4ext::IScriptable>> idMap;
};

// Render a parsed page AST into ink widgets under the given parent
RenderedPage RenderPage(const PageNode& page,
                        RED4ext::IScriptable* parentWidget,
                        const RenderContext& ctx);

} // namespace NightUI
