#include "InputManager.hpp"
#include <RED4ext/RTTISystem.hpp>
#include <unordered_set>

namespace NightUI {

static const std::unordered_set<std::string> kFocusableTags = {
    "Button", "IconButton", "Toggle", "Dropdown", "Slider", "TextInput"
};

bool InputManager::IsFocusable(const std::string& tag) {
    return kFocusableTags.count(tag) > 0;
}

void InputManager::CollectFocusable(
    const ElementNode& node,
    const RenderedPage& rendered,
    std::vector<RED4ext::WeakHandle<RED4ext::IScriptable>>& out)
{
    if (IsFocusable(node.tag)) {
        if (auto* idAttr = node.FindAttr("id")) {
            auto it = rendered.idMap.find(idAttr->value.value);
            if (it != rendered.idMap.end()) {
                out.push_back(it->second);
            }
        }
    }

    for (auto& child : node.children) {
        if (auto* childElem = std::get_if<std::unique_ptr<ElementNode>>(&child)) {
            CollectFocusable(**childElem, rendered, out);
        }
    }
}

void InputManager::WireNavigation(const ElementNode& ast,
                                   const RenderedPage& rendered,
                                   const RenderContext& ctx)
{
    std::vector<RED4ext::WeakHandle<RED4ext::IScriptable>> focusable;
    CollectFocusable(ast, rendered, focusable);

    if (focusable.size() < 2) return;

    // TODO: For each pair of adjacent focusable widgets, call
    // inkDiscreteNavigationController::OverrideNavigation(direction, target)
    // Direction depends on parent layout:
    //   VStack parent -> wire Up/Down between children
    //   HStack parent -> wire Left/Right between children
    //
    // This requires:
    // 1. Getting the inkDiscreteNavigationController from each widget
    // 2. Calling OverrideNavigation with the correct direction enum
    //
    // For MVP, wire linear up/down navigation in document order:
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* navClass = rtti->GetClass("inkDiscreteNavigationController");
    if (!navClass) {
        ctx.sdk->logger->Warn(ctx.pluginHandle,
            "NightUI: inkDiscreteNavigationController not found");
        return;
    }

    ctx.sdk->logger->Info(ctx.pluginHandle,
        ("NightUI: Wiring navigation for " + std::to_string(focusable.size()) + " focusable elements").c_str());

    // Navigation wiring will be implemented once we verify widget creation works in-game
}

} // namespace NightUI
