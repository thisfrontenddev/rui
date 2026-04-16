#include "Renderer.hpp"
#include "ThemeManager.hpp"
#include <RED4ext/RTTISystem.hpp>
#include <RED4ext/Scripting/Stack.hpp>
#include <RED4ext/Scripting/Utils.hpp>

namespace NightUI {

namespace {

// Map element tag names to ink widget type names
static const std::unordered_map<std::string, std::string> kTagToWidgetType = {
    {"VStack",      "inkVerticalPanelWidget"},
    {"HStack",      "inkHorizontalPanelWidget"},
    {"Canvas",      "inkCanvasWidget"},
    {"Flex",        "inkFlexWidget"},
    {"ScrollArea",  "inkScrollAreaWidget"},
    {"Text",        "inkTextWidget"},
    {"TextInput",   "inkTextInputWidget"},
    {"Image",       "inkImageWidget"},
    {"Rect",        "inkRectangleWidget"},
    {"Circle",      "inkCircleWidget"},
    {"Border",      "inkBorderWidget"},
    // Compound elements (Button, Dropdown, etc.) will be handled specially
};

// Call inkCompoundWidget::AddChild() via RTTI to create a child widget
RED4ext::WeakHandle<RED4ext::IScriptable> AddChild(
    RED4ext::IScriptable* parent,
    const std::string& widgetTypeName,
    const RenderContext& ctx)
{
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* compoundClass = rtti->GetClass("inkCompoundWidget");
    if (!compoundClass) return {};

    auto* addChildFunc = compoundClass->GetFunction("AddChild");
    if (!addChildFunc) return {};

    RED4ext::CName typeName(widgetTypeName.c_str());
    RED4ext::WeakHandle<RED4ext::IScriptable> result;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("CName"), &typeName);

    RED4ext::ExecuteFunction(parent, addChildFunc, &result, args);
    return result;
}

// Set a string property on an ink text widget via RTTI function call
void CallSetText(RED4ext::IScriptable* widget, const std::string& text, const RenderContext& ctx) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* textClass = rtti->GetClass("inkTextWidget");
    if (!textClass) return;

    auto* setTextFunc = textClass->GetFunction("SetText");
    if (!setTextFunc) return;

    RED4ext::CString str(text.c_str());
    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("String"), &str);

    RED4ext::ExecuteFunction(widget, setTextFunc, nullptr, args);
}

// Set widget name via property
void SetWidgetName(RED4ext::IScriptable* widget, const std::string& name) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* widgetClass = rtti->GetClass("inkWidget");
    if (!widgetClass) return;

    auto* nameProp = widgetClass->GetProperty("name");
    if (!nameProp) return;

    RED4ext::CName cname(name.c_str());
    nameProp->SetValue(widget, &cname);
}

// Render a single element node, returns the created widget
RED4ext::WeakHandle<RED4ext::IScriptable> RenderElement(
    const ElementNode& elem,
    RED4ext::IScriptable* parent,
    RenderedPage& page,
    const RenderContext& ctx)
{
    // Look up ink widget type
    auto typeIt = kTagToWidgetType.find(elem.tag);
    if (typeIt == kTagToWidgetType.end()) {
        // TODO: Handle compound elements (Button, etc.) and unknown tags
        ctx.sdk->logger->Warn(ctx.pluginHandle,
            ("NightUI: Unknown element tag: " + elem.tag).c_str());
        return {};
    }

    // Create the widget
    auto widgetHandle = AddChild(parent, typeIt->second, ctx);
    if (widgetHandle.Expired()) {
        ctx.sdk->logger->Error(ctx.pluginHandle,
            ("NightUI: Failed to create widget: " + typeIt->second).c_str());
        return {};
    }

    auto* widget = widgetHandle.instance;

    // Set name from id attribute if present
    if (auto* idAttr = elem.FindAttr("id")) {
        SetWidgetName(widget, idAttr->value.value);
        page.idMap[idAttr->value.value] = widgetHandle;
    }

    // Apply attributes
    // TODO: Apply padding, gap, margin, flex, style, atlas, font, etc.
    // This is where ThemeManager.ApplyStyle() will be called for color attributes

    // Render children
    for (auto& child : elem.children) {
        if (auto* childElem = std::get_if<std::unique_ptr<ElementNode>>(&child)) {
            RenderElement(**childElem, widget, page, ctx);
        } else if (auto* textNode = std::get_if<std::unique_ptr<TextNode>>(&child)) {
            // If parent is a text widget, set its text directly
            if (elem.tag == "Text" || elem.tag == "Button") {
                CallSetText(widget, (*textNode)->text, ctx);
            }
        }
        // TODO: ExpressionNode handling (binding)
    }

    return widgetHandle;
}

} // anonymous namespace

RenderedPage RenderPage(const PageNode& page,
                        RED4ext::IScriptable* parentWidget,
                        const RenderContext& ctx)
{
    RenderedPage result;

    if (!page.root) {
        ctx.sdk->logger->Error(ctx.pluginHandle, "NightUI: Page has no root element");
        return result;
    }

    result.rootWidget = RenderElement(*page.root, parentWidget, result, ctx);
    return result;
}

} // namespace NightUI
