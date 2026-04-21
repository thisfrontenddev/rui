import Codeware.UI.*

// =============================================================================
// Native function declarations — implemented in C++ RED4ext plugin
// =============================================================================

native func RuiRenderPage(parentWidget: wref<inkWidget>, modName: String, pageName: String) -> Bool;
native func RuiGetModEntryPage(modName: String) -> String;
native func RuiGetModCount() -> Int32;
native func RuiGetModNameByIndex(index: Int32) -> String;
native func RuiGetModLabel(modName: String) -> String;
native func RuiGetModIcon(modName: String) -> String;
native func RuiSetString(modName: String, name: String, value: String) -> Void;
native func RuiSetInt(modName: String, name: String, value: Int32) -> Void;
native func RuiGetString(modName: String, name: String) -> String;
native func RuiGetInt(modName: String, name: String) -> Int32;
native func RuiGetWidgetByID(modName: String, widgetId: String) -> wref<inkWidget>;
native func RuiGetWidgetIDCount(modName: String) -> Int32;
native func RuiGetWidgetIDByIndex(modName: String, index: Int32) -> String;

// =============================================================================
// Event registration helper — supports trailing wildcard (e.g. "edit-*")
// =============================================================================

public static func RuiOn(modName: String, widgetId: String, event: CName, target: ref<IScriptable>, callback: CName) -> Void {
    if StrContains(widgetId, "*") {
        let prefix = StrBeforeFirst(widgetId, "*");
        let count = RuiGetWidgetIDCount(modName);
        let i = 0;
        while i < count {
            let id = RuiGetWidgetIDByIndex(modName, i);
            if StrBeginsWith(id, prefix) {
                let w = RuiGetWidgetByID(modName, id);
                if IsDefined(w) {
                    w.RegisterToCallback(event, target, callback);
                }
            }
            i += 1;
        }
    } else {
        let w = RuiGetWidgetByID(modName, widgetId);
        if IsDefined(w) {
            w.RegisterToCallback(event, target, callback);
        }
    }
}

// =============================================================================
// Rui Framework — Dynamic multi-mod tab injection
// =============================================================================

// --- Inject one hub tab per registered Rui mod ---

@wrapMethod(SubMenuPanelLogicController)
public func AddMenus(selectedMenu: script_ref<MenuData>, menuDataArray: script_ref<array<MenuData>>, subMenuData: MenuData, forceRefreshLines: Bool) -> Void {
    let modCount = RuiGetModCount();
    let i = 0;
    while i < modCount {
        let modName = RuiGetModNameByIndex(i);
        let label = RuiGetModLabel(modName);

        let menu: MenuData;
        menu.identifier = 200 + i;
        menu.label = label;
        menu.icon = n"ico_inteli";
        menu.fullscreenName = n"rui_screen";
        menu.disabled = false;
        menu.parentIdentifier = -1;

        ArrayPush(Deref(menuDataArray), menu);
        i += 1;
    }

    wrappedMethod(selectedMenu, menuDataArray, subMenuData, forceRefreshLines);
}

// --- Content panel on game controller ---

@addField(MenuHubGameController)
private let m_ruiPanel: wref<inkWidget>;

@wrapMethod(MenuHubGameController)
protected cb func OnInitialize() -> Bool {
    wrappedMethod();

    let root = this.GetRootCompoundWidget();

    let panel = new inkCanvas();
    panel.SetName(n"rui_panel");
    panel.SetAnchor(inkEAnchor.Fill);
    panel.SetMargin(new inkMargin(0.0, 154.0, 0.0, 0.0));
    panel.SetVisible(false);
    panel.Reparent(root);

    this.m_ruiPanel = panel;
}

// --- Tab selection handler ---

@addField(SubMenuPanelLogicController)
private let m_ruiCurrentMod: String;

@wrapMethod(SubMenuPanelLogicController)
protected cb func OnMenuChanged(index: Int32, value: String) -> Bool {
    let result = wrappedMethod(index, value);

    // Match tab label to a registered Rui mod
    let selectedMod = "";
    let modCount = RuiGetModCount();
    let i = 0;
    while i < modCount {
        let modName = RuiGetModNameByIndex(i);
        let label = RuiGetModLabel(modName);
        if Equals(value, label) {
            selectedMod = modName;
            break;
        }
        i += 1;
    }

    // Find the shared Rui panel
    let ruiPanel: wref<inkWidget>;
    let w = this.GetRootWidget();
    let j = 0;
    while IsDefined(w) && j < 20 {
        let compound = w as inkCompoundWidget;
        if IsDefined(compound) {
            let found = compound.GetWidgetByPathName(n"rui_panel");
            if IsDefined(found) {
                ruiPanel = found;
                break;
            }
        }
        w = w.GetParentWidget();
        j += 1;
    }

    if StrLen(selectedMod) > 0 {
        if IsDefined(ruiPanel) {
            ruiPanel.SetVisible(true);

            // Render on first selection or when switching to a different mod
            if !Equals(selectedMod, this.m_ruiCurrentMod) {
                let parentCompound = ruiPanel as inkCompoundWidget;
                if IsDefined(parentCompound) {
                    parentCompound.RemoveAllChildren();
                    this.RenderRuiMod(parentCompound, selectedMod);
                    this.m_ruiCurrentMod = selectedMod;
                }
            }
        }
    } else {
        if IsDefined(ruiPanel) {
            ruiPanel.SetVisible(false);
        }
    }

    return result;
}

// --- Button click handlers ---

@addMethod(SubMenuPanelLogicController)
protected cb func OnTestButtonClick(evt: ref<inkPointerEvent>) -> Bool {
    if evt.IsAction(n"click") {
        let count = RuiGetInt("RuiTest", "counter") + 1;
        RuiSetInt("RuiTest", "counter", count);

        if count % 2 == 0 {
            RuiSetString("RuiTest", "status", "Online");
        } else {
            RuiSetString("RuiTest", "status", "Offline");
        }
    }
}

@addMethod(SubMenuPanelLogicController)
protected cb func OnAddRuleClick(evt: ref<inkPointerEvent>) -> Bool {
    if evt.IsAction(n"click") {
        let count = RuiGetInt("OutfitRules", "ruleCount") + 1;
        RuiSetInt("OutfitRules", "ruleCount", count);
    }
}

// --- Render a mod's entry page via C++ .inkx renderer ---

@addMethod(SubMenuPanelLogicController)
private func RenderRuiMod(parent: ref<inkCompoundWidget>, modName: String) {
    let entryPage = RuiGetModEntryPage(modName);
    if StrLen(entryPage) == 0 {
        entryPage = "main";
    }

    // Initialize observables on first render only (empty = never set)
    if Equals(modName, "RuiTest") {
        if StrLen(RuiGetString(modName, "status")) == 0 {
            RuiSetString(modName, "status", "Online");
            RuiSetInt(modName, "counter", 0);
        }
    }
    if Equals(modName, "OutfitRules") {
        if StrLen(RuiGetString(modName, "ruleCount")) == 0 {
            RuiSetInt(modName, "ruleCount", 0);
        }
    }

    let success = RuiRenderPage(parent, modName, entryPage);
    if success {
        // Wire button click handlers after render
        if Equals(modName, "RuiTest") {
            RuiOn(modName, "test-btn", n"OnClick", this, n"OnTestButtonClick");
        }
        if Equals(modName, "OutfitRules") {
            RuiOn(modName, "add-rule", n"OnClick", this, n"OnAddRuleClick");
            RuiOn(modName, "edit-rule", n"OnClick", this, n"OnAddRuleClick");
        }
    }
    if !success {
        let errorText = new inkText();
        errorText.SetText("Rui: failed to render " + modName + "/" + entryPage + ".inkx");
        errorText.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", n"Regular");
        errorText.SetFontSize(24);
        errorText.SetHorizontalAlignment(textHorizontalAlignment.Center);
        errorText.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
        errorText.BindProperty(n"tintColor", n"MainColors.Red");
        errorText.Reparent(parent);
    }
}

// --- Clean up ---

@wrapMethod(MenuHubGameController)
protected cb func OnUninitialize() -> Bool {
    return wrappedMethod();
}

// =============================================================================
// API stubs
// =============================================================================

public abstract class RuiPage extends IScriptable {
    protected func OnPageLoad(params: array<Variant>) -> Void {}
    protected func OnPageResume() -> Void {}
    protected func OnPagePause() -> Void {}
    protected func OnPageUnload() -> Void {}
    protected func Bind(name: String, value: Variant) -> Void {}
    protected func On(widgetId: String, event: String, target: ref<IScriptable>, callback: CName) -> Void {}
    protected func Navigate(pageName: String) -> Void {}
    protected func Back() -> Void {}
}

public abstract class Rui {
    public static func Open(modName: String) -> Void {}
    public static func OpenFullscreen(modName: String) -> Void {}
}
