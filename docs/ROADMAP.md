# NightUI Roadmap

## Completed

- [x] Native bridge (RED4ext C++ plugin, RTTI registration)
- [x] .inkx parser (lexer, parser, AST)
- [x] Renderer (AST to ink widgets via RTTI)
- [x] Hub tab injection (dynamic multi-mod tabs)
- [x] Multi-mod support (auto-scan, index-based API)
- [x] Data binding (Observable<T>, reactive text updates)
- [x] Button interactivity (SetInteractive, click events, NightUIOn helper)
- [x] State persistence (observable as single source of truth, NightUIGetInt/GetString)

## Next Steps

These are independent features that build on the current foundation. No priority order implied.

### Gamepad/Keyboard Navigation
Wire InputManager so controller users can navigate NightUI pages. Focus management, d-pad traversal between interactive widgets, A/B button mapping.

### Compound Widgets
- `<Dropdown>` — selection from a list of options
- `<Toggle>` — on/off switch with visual state
- `<Slider>` — numeric value with drag input

Each needs its own render function in Renderer.cpp, matching ink widget subtree, and event wiring pattern.

### bind:foreach List Rendering
Repeat elements from an ObservableList. When items are added/removed, the widget tree updates automatically. Requires template instantiation during render and subscription to ListChangeEvent.

### Expression Evaluation in Bindings
Support expressions like `{count + " items"}` or `{health / maxHealth * 100}%` in text bindings. Currently only simple variable references `{varName}` are supported.

### Custom Visual States
Extend beyond inkButtonController's built-in Normal/Hover/Press/Disabled states. Allow modders to define custom visual transitions (color changes, size animations, opacity shifts).

### Event Bubbling / Capture
Allow parent widgets to intercept events from children. Currently events only fire on the specific widget registered via RegisterToCallback.
