#pragma once
#include "Observable.hpp"
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>
#include <string>
#include <unordered_map>
#include <functional>
#include <vector>

namespace NightUI {

// Forward declare to avoid circular include
struct RenderedPage;
struct RenderContext;

class Binder {
public:
    // Bind an observable string directly to a widget's SetText (used during render)
    void BindTextToWidget(RED4ext::WeakHandle<RED4ext::IScriptable> widgetHandle,
                          Observable<std::string>& observable);

    // Bind an observable string to a text widget's SetText (by widget id)
    void BindText(const std::string& widgetId,
                  Observable<std::string>& observable,
                  const RenderedPage& page,
                  const RenderContext& ctx);

    // Bind an observable bool to a widget's SetVisible (by widget id)
    void BindVisible(const std::string& widgetId,
                     Observable<bool>& observable,
                     const RenderedPage& page,
                     const RenderContext& ctx);

    // Clean up all subscriptions
    void UnbindAll();

private:
    struct Subscription {
        std::string widgetId;
        SubscriptionId subId;
        std::function<void()> cleanup;
    };
    std::vector<Subscription> subscriptions_;
};

} // namespace NightUI
