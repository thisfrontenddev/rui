#pragma once
#include "Observable.hpp"
#include "renderer/Renderer.hpp"
#include <string>
#include <unordered_map>
#include <functional>
#include <vector>

namespace NightUI {

class Binder {
public:
    // Bind an observable string to a text widget's SetText
    void BindText(const std::string& widgetId,
                  Observable<std::string>& observable,
                  const RenderedPage& page,
                  const RenderContext& ctx);

    // Bind an observable bool to a widget's SetVisible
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
