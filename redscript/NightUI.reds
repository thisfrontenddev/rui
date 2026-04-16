// NightUI Redscript API
// Base classes and static functions for modder integration

// Base class for a NightUI page controller
// Modders extend this and override lifecycle hooks
public abstract class NightUIPage extends IScriptable {
    // Called when the page is pushed onto the stack
    protected func OnPageLoad(params: array<Variant>) -> Void {}

    // Called when the page is revealed after a pop above it
    protected func OnPageResume() -> Void {}

    // Called when the page is hidden by a push on top
    protected func OnPagePause() -> Void {}

    // Called when the page is popped and destroyed
    protected func OnPageUnload() -> Void {}

    // Bind a named variable to the UI
    protected func Bind(name: String, value: Variant) -> Void {
        // TODO: Bridge to C++ Binder via RTTI
    }

    // Register an event handler for a widget ID
    protected func On(widgetId: String, event: String, target: ref<IScriptable>, callback: CName) -> Void {
        // TODO: Bridge to C++ event system
    }

    // Navigate to another page
    protected func Navigate(pageName: String) -> Void {
        // TODO: Bridge to C++ Navigator
    }

    // Go back (pop current page)
    protected func Back() -> Void {
        // TODO: Bridge to C++ Navigator
    }
}

// Static API for opening NightUI mod pages
public abstract class NightUI {
    // Open a mod's entry page as an overlay
    public static func Open(modName: String) -> Void {
        // TODO: Bridge to C++ NightUISystem::Open()
    }

    // Open a mod's entry page fullscreen
    public static func OpenFullscreen(modName: String) -> Void {
        // TODO: Bridge to C++ NightUISystem::Open() with fullscreen flag
    }
}
