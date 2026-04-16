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

// ---------------------------------------------------------------------------
// Attribute helpers
// ---------------------------------------------------------------------------

// Set inkWidget visibility
void SetVisible(RED4ext::IScriptable* widget, bool visible) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetVisible");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Bool"), &visible);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set inkWidget opacity
void SetOpacity(RED4ext::IScriptable* widget, float opacity) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetOpacity");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Float"), &opacity);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set inkWidget margin (used for both margin and padding attributes)
void SetMargin(RED4ext::IScriptable* widget, float left, float top, float right, float bottom) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetMargin");
    if (!func) return;

    // inkMargin is a struct with 4 floats
    struct { float left, top, right, bottom; } margin{left, top, right, bottom};

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("inkMargin"), &margin);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set child margin on inkCompoundWidget (used for gap attribute)
void SetChildMargin(RED4ext::IScriptable* widget, float left, float top, float right, float bottom) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkCompoundWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetChildMargin");
    if (!func) return;

    struct { float left, top, right, bottom; } margin{left, top, right, bottom};

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("inkMargin"), &margin);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set font family on inkTextWidget
void SetFontFamily(RED4ext::IScriptable* widget, const std::string& fontPath, const std::string& fontStyle) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkTextWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetFontFamily");
    if (!func) return;

    RED4ext::CString path(fontPath.c_str());
    RED4ext::CName style(fontStyle.c_str());

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("String"), &path);
    args.emplace_back(rtti->GetType("CName"), &style);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set font size on inkTextWidget
void SetFontSize(RED4ext::IScriptable* widget, int32_t size) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkTextWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetFontSize");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Int32"), &size);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set tint color on inkWidget (HDRColor: r, g, b, a floats)
void SetTintColor(RED4ext::IScriptable* widget, float r, float g, float b, float a) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetTintColor");
    if (!func) return;

    struct { float r, g, b, a; } color{r, g, b, a};

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("HDRColor"), &color);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Parse a uniform spacing value (e.g. "8") or log if unsupported format
float ParseFloat(const std::string& value) {
    try { return std::stof(value); }
    catch (...) { return 0.0f; }
}

int32_t ParseInt(const std::string& value) {
    try { return std::stoi(value); }
    catch (...) { return 0; }
}

// Apply common widget attributes from the AST element
void ApplyCommonAttributes(RED4ext::IScriptable* widget, const ElementNode& elem, const RenderContext& ctx) {
    // padding -> SetMargin (ink has no padding, use margin as substitute)
    if (auto* attr = elem.FindAttr("padding")) {
        float val = ParseFloat(attr->value.value);
        SetMargin(widget, val, val, val, val);
    }

    // margin
    if (auto* attr = elem.FindAttr("margin")) {
        float val = ParseFloat(attr->value.value);
        SetMargin(widget, val, val, val, val);
    }

    // visible
    if (auto* attr = elem.FindAttr("visible")) {
        bool val = (attr->value.value != "false" && attr->value.value != "0");
        SetVisible(widget, val);
    }

    // opacity
    if (auto* attr = elem.FindAttr("opacity")) {
        float val = ParseFloat(attr->value.value);
        SetOpacity(widget, val);
    }

    // gap -> SetChildMargin on compound widgets (VStack/HStack)
    if (auto* attr = elem.FindAttr("gap")) {
        float val = ParseFloat(attr->value.value);
        if (elem.tag == "VStack") {
            SetChildMargin(widget, 0.0f, 0.0f, 0.0f, val);  // bottom margin = gap
        } else if (elem.tag == "HStack") {
            SetChildMargin(widget, 0.0f, 0.0f, val, 0.0f);  // right margin = gap
        }
    }
}

// Apply text-specific attributes from the AST element
void ApplyTextAttributes(RED4ext::IScriptable* widget, const ElementNode& elem, const RenderContext& ctx) {
    // Set default font so text is visible
    SetFontFamily(widget,
                  "base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily",
                  "Regular");

    // Default tint color: white so text is visible against dark backgrounds
    SetTintColor(widget, 1.0f, 1.0f, 1.0f, 1.0f);

    // fontSize attribute
    if (auto* attr = elem.FindAttr("fontSize")) {
        int32_t size = ParseInt(attr->value.value);
        if (size > 0) SetFontSize(widget, size);
    }

    // style attribute: log for now, full styling system comes later
    if (auto* attr = elem.FindAttr("style")) {
        if (ctx.sdk) ctx.sdk->logger->Info(ctx.pluginHandle,
            ("NightUI: Text style attribute '" + attr->value.value + "' -- styling not yet implemented").c_str());
    }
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

    // Apply common attributes (margin/padding, gap, visible, opacity)
    ApplyCommonAttributes(widget, elem, ctx);

    // Apply text-specific attributes (font, fontSize, tintColor)
    if (elem.tag == "Text") {
        ApplyTextAttributes(widget, elem, ctx);
    }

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
