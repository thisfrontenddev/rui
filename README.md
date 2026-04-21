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
│   └── tests/      Catch2 unit tests (lexer, parser, config, observable)
├── redscript/      Rui.reds — redscript-side API and mod registration helpers
├── web/            Fumadocs-powered site (docs + landing, pnpm workspace)
├── ROADMAP.md      Completed milestones and next features
├── CMakeLists.txt  Plugin build entry point
└── package.json    Workspace scripts (web + plugin tasks)
```

## Getting started

### Prerequisites

- **Visual Studio 2022** with the "Desktop development with C++" workload
- **CMake 3.20+** (bundled with VS 2022)
- **Cyberpunk 2077** with [RED4ext](https://docs.red4ext.com/) installed

### Plugin

```sh
pnpm configure:plugin   # CMake configure (VS 2022, x64)
pnpm build:plugin       # Release build
pnpm test:plugin        # run Catch2 tests
```

The built plugin goes to `build/plugin/Release/rui.dll`. Drop it into `<Cyberpunk>\red4ext\plugins\rui\` alongside any `.rui` files your mod ships.

### Site (landing + docs)

Requires **Node 20+** and pnpm — use whatever pnpm install method you prefer (Corepack, `npm i -g pnpm`, Homebrew, etc.).

```sh
pnpm install
pnpm dev         # http://localhost:3000 (docs at /docs)
pnpm build:web   # static build
```

## Documentation

Long-form docs live under [`web/content/docs/`](./web/content/docs/) and render at `/docs` when the dev server is running. They cover installing Rui into a game, authoring `.rui` pages, the reactive data model, and the plugin internals for contributors.

The `content/docs/` tree is split into two top-level sections:

- **`modding/`** — everything a mod author needs: installation, project layout, the `.rui` grammar and widget reference, observables and event handling, and example mods.
- **`internals/`** — architecture overview, parser/renderer internals, the redscript bridge, and contributor guides for adding widgets, running tests, and building from source.

## License

TBD.
