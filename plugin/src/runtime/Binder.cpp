#include "Binder.hpp"
#include "renderer/Renderer.hpp"
#include <RED4ext/RTTISystem.hpp>
#include <RED4ext/Scripting/Stack.hpp>
#include <RED4ext/Scripting/Utils.hpp>

namespace NightUI {

namespace {
void SetTextOnWidget(RED4ext::IScriptable* widget, const std::string& value) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* textClass = rtti->GetClass("inkTextWidget");
    auto* setTextFunc = textClass ? textClass->GetFunction("SetText") : nullptr;
    if (!setTextFunc) return;

    RED4ext::CString str(value.c_str());
    RED4ext::StackArgs_t args;
    args.emplace_back(rtti->GetType("String"), &str);
    RED4ext::ExecuteFunction(widget, setTextFunc, nullptr, args);
}
} // anonymous namespace

void Binder::BindTextToWidget(RED4ext::WeakHandle<RED4ext::IScriptable> widgetHandle,
                               Observable<std::string>& observable)
{
    // Set initial value
    if (!widgetHandle.Expired()) {
        SetTextOnWidget(widgetHandle.instance, observable.Get());
    }

    // Subscribe for updates
    auto subId = observable.Subscribe([widgetHandle](const std::string& value) {
        if (widgetHandle.Expired()) return;
        SetTextOnWidget(widgetHandle.instance, value);
    });

    subscriptions_.push_back({"", subId, [&observable, subId]() {
        observable.Unsubscribe(subId);
    }});
}

void Binder::BindText(const std::string& widgetId,
                       Observable<std::string>& observable,
                       const RenderedPage& page,
                       const RenderContext& ctx)
{
    auto it = page.idMap.find(widgetId);
    if (it == page.idMap.end()) return;

    auto widgetHandle = it->second;
    auto subId = observable.Subscribe([widgetHandle](const std::string& value) {
        if (widgetHandle.Expired()) return;
        auto* widget = widgetHandle.instance;

        auto* rtti = RED4ext::CRTTISystem::Get();
        auto* textClass = rtti->GetClass("inkTextWidget");
        auto* setTextFunc = textClass ? textClass->GetFunction("SetText") : nullptr;
        if (!setTextFunc) return;

        RED4ext::CString str(value.c_str());
        RED4ext::StackArgs_t args;
        args.emplace_back(rtti->GetType("String"), &str);
        RED4ext::ExecuteFunction(widget, setTextFunc, nullptr, args);
    });

    subscriptions_.push_back({widgetId, subId, [&observable, subId]() {
        observable.Unsubscribe(subId);
    }});
}

void Binder::BindVisible(const std::string& widgetId,
                           Observable<bool>& observable,
                           const RenderedPage& page,
                           const RenderContext& ctx)
{
    auto it = page.idMap.find(widgetId);
    if (it == page.idMap.end()) return;

    auto widgetHandle = it->second;
    auto subId = observable.Subscribe([widgetHandle](const bool& visible) {
        if (widgetHandle.Expired()) return;
        auto* widget = widgetHandle.instance;

        auto* rtti = RED4ext::CRTTISystem::Get();
        auto* widgetClass = rtti->GetClass("inkWidget");
        auto* setVisibleFunc = widgetClass ? widgetClass->GetFunction("SetVisible") : nullptr;
        if (!setVisibleFunc) return;

        bool val = visible;
        RED4ext::StackArgs_t args;
        args.emplace_back(rtti->GetType("Bool"), &val);
        RED4ext::ExecuteFunction(widget, setVisibleFunc, nullptr, args);
    });

    subscriptions_.push_back({widgetId, subId, [&observable, subId]() {
        observable.Unsubscribe(subId);
    }});
}

void Binder::UnbindAll() {
    for (auto& sub : subscriptions_) {
        sub.cleanup();
    }
    subscriptions_.clear();
}

} // namespace NightUI
