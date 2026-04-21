# Rui

A declarative UI framework for Cyberpunk 2077 mods. Write `.rui` files in a JSX-like syntax, bind them to reactive state, and let the runtime render them through the game's native ink system.

> **Status:** early development. The runtime works end-to-end (parser, renderer, tab injection, data binding, button events, state persistence), but the public API is unstable and breaking changes are expected. See [`ROADMAP.md`](./ROADMAP.md) for what's next.

## What it looks like

```rui
<Page>
  <VBox gap="16">
    <Text>Clicks: {count}</Text>
    <Button on:click="increment">Press me</Button>
  </VBox>
</Page>
```

State is exposed from redscript as observables; the renderer re-renders bound text when values change and fires named handlers on click.

## Repository layout

```
.
├── plugin/         RED4ext C++ plugin — parser, renderer, RTTI bridge
├── redscript/      Rui.reds — redscript-side API and mod registration helpers
├── tests/          Catch2 unit tests (lexer, parser, config, observable)
├── web/            Fumadocs-powered site (docs + landing, pnpm workspace)
├── ROADMAP.md      Completed milestones and next features
├── CMakeLists.txt  Plugin build entry point
└── package.json    Workspace scripts (web + plugin tasks)
```

## Getting started

### Prerequisites

- **Node 20+** (24 recommended — Corepack ships built-in; no admin install needed for pnpm)
- **Visual Studio 2022** with the "Desktop development with C++" workload
- **CMake 3.20+** (bundled with VS 2022)
- **Cyberpunk 2077** with [RED4ext](https://docs.red4ext.com/) installed

### Site (landing + docs)

```sh
corepack pnpm install
corepack pnpm dev         # http://localhost:3000 (docs at /docs)
corepack pnpm build:web   # static build
```

### Plugin

```sh
corepack pnpm configure:plugin   # CMake configure (VS 2022, x64)
corepack pnpm build:plugin       # Release build
corepack pnpm test:plugin        # run Catch2 tests
```

The built plugin goes to `build/plugin/Release/rui.dll`. Drop it into `<Cyberpunk>\red4ext\plugins\rui\` alongside any `.rui` files your mod ships.

## Documentation

The full docs live under [`web/content/docs/`](./web/content/docs/) and render at `/docs` when the dev server is running. Good entry points:

- [`modding/installation.mdx`](./web/content/docs/modding/installation.mdx) — install Rui and set up your first mod folder
- [`modding/first-mod-ui.mdx`](./web/content/docs/modding/first-mod-ui.mdx) — end-to-end walkthrough
- [`modding/rui-syntax/`](./web/content/docs/modding/rui-syntax/) — grammar, widgets, styling, attributes
- [`modding/data-and-events/`](./web/content/docs/modding/data-and-events/) — observables, bindings, click handlers
- [`internals/`](./web/content/docs/internals/) — architecture and contributor notes

## License

TBD.
