#pragma once
#include "parser/ASTNode.hpp"
#include "renderer/Renderer.hpp"
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>
#include <vector>

namespace NightUI {

class InputManager {
public:
    // Walk the rendered widget tree and wire up controller navigation
    // based on layout structure (VStack -> up/down, HStack -> left/right)
    static void WireNavigation(const ElementNode& ast,
                               const RenderedPage& rendered,
                               const RenderContext& ctx);

private:
    // Focusable tags
    static bool IsFocusable(const std::string& tag);

    // Collect focusable widget handles in document order
    static void CollectFocusable(
        const ElementNode& node,
        const RenderedPage& rendered,
        std::vector<RED4ext::WeakHandle<RED4ext::IScriptable>>& out);
};

} // namespace NightUI
