#include "Renderer.hpp"
#include "ThemeManager.hpp"
#include "NightUI.hpp"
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
    // Button is handled as a special compound element below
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

// Set widget size
void SetSize(RED4ext::IScriptable* widget, float width, float height) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetSize");
    if (!func) return;

    struct { float x, y; } size{width, height};
    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Vector2"), &size);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set widget anchor
void SetAnchor(RED4ext::IScriptable* widget, int32_t anchor) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetAnchor");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("inkEAnchor"), &anchor);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set fit-to-content on inkWidget
void SetFitToContent(RED4ext::IScriptable* widget, bool fit) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetFitToContent");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Bool"), &fit);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set horizontal alignment on inkWidget
void SetHAlign(RED4ext::IScriptable* widget, int32_t align) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetHAlign");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("inkEHorizontalAlign"), &align);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set widget interactivity (required for pointer events like OnClick)
void SetInteractive(RED4ext::IScriptable* widget, bool interactive) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetInteractive");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("Bool"), &interactive);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set vertical alignment on inkWidget
void SetVAlign(RED4ext::IScriptable* widget, int32_t align) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetVAlign");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("inkEVerticalAlign"), &align);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// BindProperty for theme-reactive colors
void BindProperty(RED4ext::IScriptable* widget, const std::string& propName, const std::string& stylePath) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("BindProperty");
    if (!func) return;

    RED4ext::CName prop(propName.c_str());
    RED4ext::CName path(stylePath.c_str());

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("CName"), &prop);
    args.emplace_back(rtti->GetType("CName"), &path);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// SetStyle for theme stylesheets
void SetStyle(RED4ext::IScriptable* widget, const std::string& stylePath) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetStyle");
    if (!func) return;

    // SetStyle takes a ResRef (resource reference path)
    RED4ext::CString path(stylePath.c_str());
    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("redResourceReferenceScriptToken"), &path);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Set horizontal text alignment
void SetTextHAlign(RED4ext::IScriptable* widget, int32_t align) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti->GetClass("inkTextWidget");
    if (!cls) return;
    auto* func = cls->GetFunction("SetHorizontalAlignment");
    if (!func) return;

    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("textHorizontalAlignment"), &align);
    RED4ext::ExecuteFunction(widget, func, nullptr, args);
}

// Render a Button compound element: canvas container with background rect + text label
RED4ext::WeakHandle<RED4ext::IScriptable> RenderButton(
    const ElementNode& elem,
    RED4ext::IScriptable* parent,
    RenderedPage& page,
    const RenderContext& ctx)
{
    // Create outer container
    auto containerHandle = AddChild(parent, "inkHorizontalPanelWidget", ctx);
    if (containerHandle.Expired()) return {};
    auto* container = containerHandle.instance;

    SetFitToContent(container, true);
    SetMargin(container, 0.0f, 4.0f, 0.0f, 4.0f);
    SetInteractive(container, true);

    // Background rectangle
    auto bgHandle = AddChild(container, "inkRectangleWidget", ctx);
    if (!bgHandle.Expired()) {
        auto* bg = bgHandle.instance;
        SetAnchor(bg, 8); // inkEAnchor.Fill = 8
        SetOpacity(bg, 0.15f);
        SetTintColor(bg, 0.216f, 0.847f, 0.890f, 1.0f); // CP2077 cyan
    }

    // Text label
    auto textHandle = AddChild(container, "inkTextWidget", ctx);
    if (!textHandle.Expired()) {
        auto* text = textHandle.instance;
        SetFontFamily(text, "base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", "Semi-Bold");
        SetFontSize(text, 28);
        SetTintColor(text, 0.216f, 0.847f, 0.890f, 1.0f); // CP2077 cyan
        SetMargin(text, 24.0f, 8.0f, 24.0f, 8.0f);

        // Extract text content from children
        for (auto& child : elem.children) {
            if (auto* textNode = std::get_if<std::unique_ptr<TextNode>>(&child)) {
                CallSetText(text, (*textNode)->text, ctx);
            }
        }
    }

    // Register id
    if (auto* idAttr = elem.FindAttr("id")) {
        SetWidgetName(container, idAttr->value.value);
        page.idMap[idAttr->value.value] = containerHandle;
    }

    ApplyCommonAttributes(container, elem, ctx);
    return containerHandle;
}

// Apply text-specific attributes from the AST element
void ApplyTextAttributes(RED4ext::IScriptable* widget, const ElementNode& elem, const RenderContext& ctx) {
    // Determine style preset
    std::string fontStyle = "Regular";
    int32_t fontSize = 28;

    if (auto* attr = elem.FindAttr("style")) {
        if (attr->value.value == "heading") {
            fontStyle = "Semi-Bold";
            fontSize = 50;
        } else if (attr->value.value == "subheading") {
            fontStyle = "Semi-Bold";
            fontSize = 36;
        } else if (attr->value.value == "caption") {
            fontSize = 20;
        }
    }

    SetFontFamily(widget, "base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", fontStyle);
    SetFontSize(widget, fontSize);

    // fontSize attribute overrides style preset
    if (auto* attr = elem.FindAttr("fontSize")) {
        int32_t size = ParseInt(attr->value.value);
        if (size > 0) SetFontSize(widget, size);
    }

    // Default: theme-reactive white via BindProperty
    SetTintColor(widget, 0.871f, 0.937f, 0.941f, 1.0f);
}

// Render a single element node, returns the created widget
RED4ext::WeakHandle<RED4ext::IScriptable> RenderElement(
    const ElementNode& elem,
    RED4ext::IScriptable* parent,
    RenderedPage& page,
    const RenderContext& ctx)
{
    // Handle compound elements first
    if (elem.tag == "Button") {
        return RenderButton(elem, parent, page, ctx);
    }

    // Look up ink widget type
    auto typeIt = kTagToWidgetType.find(elem.tag);
    if (typeIt == kTagToWidgetType.end()) {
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
        } else if (auto* exprNode = std::get_if<std::unique_ptr<ExpressionNode>>(&child)) {
            // Bind expression to observable: {varName} in text content
            if (elem.tag == "Text" && !ctx.modName.empty()) {
                auto* obs = NightUISystem::Get().GetOrCreateObservable(ctx.modName, (*exprNode)->expression);
                if (obs) {
                    // Set initial text from observable
                    if (!obs->Get().empty()) {
                        CallSetText(widget, obs->Get(), ctx);
                    }
                    // Subscribe for live updates (inline, no Binder)
                    auto wh = widgetHandle;
                    obs->Subscribe([wh](const std::string& value) {
                        if (wh.Expired()) return;
                        auto* rtti = RED4ext::CRTTISystem::Get();
                        auto* cls = rtti->GetClass("inkTextWidget");
                        auto* fn = cls ? cls->GetFunction("SetText") : nullptr;
                        if (!fn) return;
                        RED4ext::CString str(value.c_str());
                        RED4ext::StackArgs_t args;
                        args.emplace_back(rtti->GetType("String"), &str);
                        RED4ext::ExecuteFunction(wh.instance, fn, nullptr, args);
                    });
                }
            }
        }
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
