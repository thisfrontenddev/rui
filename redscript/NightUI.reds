import Codeware.UI.*

// =============================================================================
// Native function declarations — implemented in C++ RED4ext plugin
// =============================================================================

native func NightUIRenderPage(parentWidget: wref<inkWidget>, modName: String, pageName: String) -> Bool;
native func NightUIGetModEntryPage(modName: String) -> String;
native func NightUIGetModCount() -> Int32;
native func NightUIGetModNameByIndex(index: Int32) -> String;
native func NightUIGetModLabel(modName: String) -> String;
native func NightUIGetModIcon(modName: String) -> String;
native func NightUISetString(modName: String, name: String, value: String) -> Void;
native func NightUISetInt(modName: String, name: String, value: Int32) -> Void;
native func NightUIGetString(modName: String, name: String) -> String;
native func NightUIGetInt(modName: String, name: String) -> Int32;
native func NightUIGetWidgetByID(modName: String, widgetId: String) -> wref<inkWidget>;
native func NightUIGetWidgetIDCount(modName: String) -> Int32;
native func NightUIGetWidgetIDByIndex(modName: String, index: Int32) -> String;

// =============================================================================
// Event registration helper — supports trailing wildcard (e.g. "edit-*")
// =============================================================================

public static func NightUIOn(modName: String, widgetId: String, event: CName, target: ref<IScriptable>, callback: CName) -> Void {
    if StrContains(widgetId, "*") {
        let prefix = StrBeforeFirst(widgetId, "*");
        let count = NightUIGetWidgetIDCount(modName);
        let i = 0;
        while i < count {
            let id = NightUIGetWidgetIDByIndex(modName, i);
            if StrBeginsWith(id, prefix) {
                let w = NightUIGetWidgetByID(modName, id);
                if IsDefined(w) {
                    w.RegisterToCallback(event, target, callback);
                }
            }
            i += 1;
        }
    } else {
        let w = NightUIGetWidgetByID(modName, widgetId);
        if IsDefined(w) {
            w.RegisterToCallback(event, target, callback);
        }
    }
}

// =============================================================================
// NightUI Framework — Dynamic multi-mod tab injection
// =============================================================================

// --- Inject one hub tab per registered NightUI mod ---

@wrapMethod(SubMenuPanelLogicController)
public func AddMenus(selectedMenu: script_ref<MenuData>, menuDataArray: script_ref<array<MenuData>>, subMenuData: MenuData, forceRefreshLines: Bool) -> Void {
    let modCount = NightUIGetModCount();
    let i = 0;
    while i < modCount {
        let modName = NightUIGetModNameByIndex(i);
        let label = NightUIGetModLabel(modName);

        let menu: MenuData;
        menu.identifier = 200 + i;
        menu.label = label;
        menu.icon = n"ico_inteli";
        menu.fullscreenName = n"nightui_screen";
        menu.disabled = false;
        menu.parentIdentifier = -1;

        ArrayPush(Deref(menuDataArray), menu);
        i += 1;
    }

    wrappedMethod(selectedMenu, menuDataArray, subMenuData, forceRefreshLines);
}

// --- Content panel on game controller ---

@addField(MenuHubGameController)
private let m_nightuiPanel: wref<inkWidget>;

@wrapMethod(MenuHubGameController)
protected cb func OnInitialize() -> Bool {
    wrappedMethod();

    let root = this.GetRootCompoundWidget();

    let panel = new inkCanvas();
    panel.SetName(n"nightui_panel");
    panel.SetAnchor(inkEAnchor.Fill);
    panel.SetMargin(new inkMargin(0.0, 154.0, 0.0, 0.0));
    panel.SetVisible(false);
    panel.Reparent(root);

    this.m_nightuiPanel = panel;
}

// --- Tab selection handler ---

@addField(SubMenuPanelLogicController)
private let m_nightuiCurrentMod: String;

@wrapMethod(SubMenuPanelLogicController)
protected cb func OnMenuChanged(index: Int32, value: String) -> Bool {
    let result = wrappedMethod(index, value);

    // Match tab label to a registered NightUI mod
    let selectedMod = "";
    let modCount = NightUIGetModCount();
    let i = 0;
    while i < modCount {
        let modName = NightUIGetModNameByIndex(i);
        let label = NightUIGetModLabel(modName);
        if Equals(value, label) {
            selectedMod = modName;
            break;
        }
        i += 1;
    }

    // Find the shared NightUI panel
    let nightuiPanel: wref<inkWidget>;
    let w = this.GetRootWidget();
    let j = 0;
    while IsDefined(w) && j < 20 {
        let compound = w as inkCompoundWidget;
        if IsDefined(compound) {
            let found = compound.GetWidgetByPathName(n"nightui_panel");
            if IsDefined(found) {
                nightuiPanel = found;
                break;
            }
        }
        w = w.GetParentWidget();
        j += 1;
    }

    if StrLen(selectedMod) > 0 {
        if IsDefined(nightuiPanel) {
            nightuiPanel.SetVisible(true);

            // Render on first selection or when switching to a different mod
            if !Equals(selectedMod, this.m_nightuiCurrentMod) {
                let parentCompound = nightuiPanel as inkCompoundWidget;
                if IsDefined(parentCompound) {
                    parentCompound.RemoveAllChildren();
                    this.RenderNightUIMod(parentCompound, selectedMod);
                    this.m_nightuiCurrentMod = selectedMod;
                }
            }
        }
    } else {
        if IsDefined(nightuiPanel) {
            nightuiPanel.SetVisible(false);
        }
    }

    return result;
}

// --- Button click handlers ---

@addMethod(SubMenuPanelLogicController)
protected cb func OnTestButtonClick(evt: ref<inkPointerEvent>) -> Bool {
    if evt.IsAction(n"click") {
        let count = NightUIGetInt("NightUITest", "counter") + 1;
        NightUISetInt("NightUITest", "counter", count);

        if count % 2 == 0 {
            NightUISetString("NightUITest", "status", "Online");
        } else {
            NightUISetString("NightUITest", "status", "Offline");
        }
    }
}

@addMethod(SubMenuPanelLogicController)
protected cb func OnAddRuleClick(evt: ref<inkPointerEvent>) -> Bool {
    if evt.IsAction(n"click") {
        let count = NightUIGetInt("OutfitRules", "ruleCount") + 1;
        NightUISetInt("OutfitRules", "ruleCount", count);
    }
}

// --- Render a mod's entry page via C++ .inkx renderer ---

@addMethod(SubMenuPanelLogicController)
private func RenderNightUIMod(parent: ref<inkCompoundWidget>, modName: String) {
    let entryPage = NightUIGetModEntryPage(modName);
    if StrLen(entryPage) == 0 {
        entryPage = "main";
    }

    // Initialize observables on first render only (empty = never set)
    if Equals(modName, "NightUITest") {
        if StrLen(NightUIGetString(modName, "status")) == 0 {
            NightUISetString(modName, "status", "Online");
            NightUISetInt(modName, "counter", 0);
        }
    }
    if Equals(modName, "OutfitRules") {
        if StrLen(NightUIGetString(modName, "ruleCount")) == 0 {
            NightUISetInt(modName, "ruleCount", 0);
        }
    }

    let success = NightUIRenderPage(parent, modName, entryPage);
    if success {
        // Wire button click handlers after render
        if Equals(modName, "NightUITest") {
            NightUIOn(modName, "test-btn", n"OnClick", this, n"OnTestButtonClick");
        }
        if Equals(modName, "OutfitRules") {
            NightUIOn(modName, "add-rule", n"OnClick", this, n"OnAddRuleClick");
            NightUIOn(modName, "edit-rule", n"OnClick", this, n"OnAddRuleClick");
        }
    }
    if !success {
        let errorText = new inkText();
        errorText.SetText("NightUI: failed to render " + modName + "/" + entryPage + ".inkx");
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

public abstract class NightUIPage extends IScriptable {
    protected func OnPageLoad(params: array<Variant>) -> Void {}
    protected func OnPageResume() -> Void {}
    protected func OnPagePause() -> Void {}
    protected func OnPageUnload() -> Void {}
    protected func Bind(name: String, value: Variant) -> Void {}
    protected func On(widgetId: String, event: String, target: ref<IScriptable>, callback: CName) -> Void {}
    protected func Navigate(pageName: String) -> Void {}
    protected func Back() -> Void {}
}

public abstract class NightUI {
    public static func Open(modName: String) -> Void {}
    public static func OpenFullscreen(modName: String) -> Void {}
}
