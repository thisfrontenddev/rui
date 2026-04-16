import Codeware.UI.*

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

// --- Render content programmatically (will be replaced by C++ .inkx renderer) ---

@addMethod(SubMenuPanelLogicController)
private func RenderNightUIContent(parent: ref<inkCompoundWidget>) {
    let content = new inkVerticalPanel();
    content.SetAnchor(inkEAnchor.Centered);
    content.SetAnchorPoint(new Vector2(0.5, 0.5));
    content.SetFitToContent(true);
    content.SetChildMargin(new inkMargin(0.0, 16.0, 0.0, 0.0));
    content.Reparent(parent);

    let title = new inkText();
    title.SetText("NIGHTUI");
    title.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", n"Semi-Bold");
    title.SetFontSize(56);
    title.SetLetterCase(textLetterCase.UpperCase);
    title.SetHorizontalAlignment(textHorizontalAlignment.Center);
    title.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    title.BindProperty(n"tintColor", n"MainColors.Red");
    title.Reparent(content);

    let line = new inkRectangle();
    line.SetSize(new Vector2(500.0, 2.0));
    line.SetHAlign(inkEHorizontalAlign.Center);
    line.SetMargin(new inkMargin(0.0, 8.0, 0.0, 8.0));
    line.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    line.BindProperty(n"tintColor", n"MainColors.Red");
    line.SetOpacity(0.4);
    line.Reparent(content);

    let subtitle = new inkText();
    subtitle.SetText("Declarative UI Framework for Cyberpunk 2077");
    subtitle.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", n"Regular");
    subtitle.SetFontSize(28);
    subtitle.SetHorizontalAlignment(textHorizontalAlignment.Center);
    subtitle.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    subtitle.BindProperty(n"tintColor", n"MainColors.Blue");
    subtitle.Reparent(content);

    let info = new inkText();
    info.SetText("Tab injected via nightui.yml\nContent rendered programmatically\nNext: .inkx file rendering via C++ bridge");
    info.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", n"Regular");
    info.SetFontSize(20);
    info.SetHorizontalAlignment(textHorizontalAlignment.Center);
    info.SetMargin(new inkMargin(0.0, 30.0, 0.0, 0.0));
    info.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    info.BindProperty(n"tintColor", n"MainColors.White");
    info.SetOpacity(0.7);
    info.Reparent(content);

    let version = new inkText();
    version.SetText("NightUI v0.1.0");
    version.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily", n"Regular");
    version.SetFontSize(16);
    version.SetHorizontalAlignment(textHorizontalAlignment.Center);
    version.SetMargin(new inkMargin(0.0, 40.0, 0.0, 0.0));
    version.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    version.BindProperty(n"tintColor", n"MainColors.Blue");
    version.SetOpacity(0.4);
    version.Reparent(content);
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
