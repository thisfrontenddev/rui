import Codeware.UI.*

// =============================================================================
// Native function declarations — implemented in C++ RED4ext plugin
// =============================================================================

native func NightUIRenderPage(parentWidget: wref<inkWidget>, modName: String, pageName: String) -> Bool;
native func NightUIGetModEntryPage(modName: String) -> String;

// =============================================================================
// NightUI Framework — Config-driven tab injection
// =============================================================================

// --- Inject tab into hub menu ---

@wrapMethod(SubMenuPanelLogicController)
public func AddMenus(selectedMenu: script_ref<MenuData>, menuDataArray: script_ref<array<MenuData>>, subMenuData: MenuData, forceRefreshLines: Bool) -> Void {
    let nightuiMenu: MenuData;
    nightuiMenu.identifier = 100;
    nightuiMenu.label = "NIGHTUI";
    nightuiMenu.icon = n"ico_inteli";
    nightuiMenu.fullscreenName = n"nightui_screen";
    nightuiMenu.disabled = false;
    nightuiMenu.parentIdentifier = -1;

    ArrayPush(Deref(menuDataArray), nightuiMenu);

    wrappedMethod(selectedMenu, menuDataArray, subMenuData, forceRefreshLines);
}

// --- Content panel on game controller ---

@addField(MenuHubGameController)
private let m_nightuiPanel: wref<inkWidget>;

@addField(MenuHubGameController)
private let m_nightuiRendered: Bool;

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
    this.m_nightuiRendered = false;
}

// --- Tab selection handler ---

@addField(SubMenuPanelLogicController)
private let m_nightuiRendered: Bool;

@wrapMethod(SubMenuPanelLogicController)
protected cb func OnMenuChanged(index: Int32, value: String) -> Bool {
    let result = wrappedMethod(index, value);

    // Find the NightUI panel
    let nightuiPanel: wref<inkWidget>;
    let w = this.GetRootWidget();
    let i = 0;
    while IsDefined(w) && i < 20 {
        let compound = w as inkCompoundWidget;
        if IsDefined(compound) {
            let found = compound.GetWidgetByPathName(n"nightui_panel");
            if IsDefined(found) {
                nightuiPanel = found;
                break;
            }
        }
        w = w.GetParentWidget();
        i += 1;
    }

    if Equals(value, "NIGHTUI") {
        if IsDefined(nightuiPanel) {
            nightuiPanel.SetVisible(true);

            if !this.m_nightuiRendered {
                let parentCompound = nightuiPanel as inkCompoundWidget;
                if IsDefined(parentCompound) {
                    this.RenderNightUIContent(parentCompound);
                    this.m_nightuiRendered = true;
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

// --- Render content via C++ .inkx renderer ---

@addMethod(SubMenuPanelLogicController)
private func RenderNightUIContent(parent: ref<inkCompoundWidget>) {
    let modName = "NightUITest";
    let entryPage = NightUIGetModEntryPage(modName);
    if StrLen(entryPage) == 0 {
        entryPage = "main";
    }

    let success = NightUIRenderPage(parent, modName, entryPage);
    if !success {
        // Fallback: show error message if .inkx rendering fails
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
