# Project rules for Claude

These instructions apply to every Claude Code session in this repo. They override Claude's defaults where they conflict. User-local overrides live in `CLAUDE.local.md` (gitignored).

## Documentation-first workflow

Every code change must stay in sync with the docs and README. Follow this loop:

**Before making changes:**
1. Read `README.md` to understand how the repo is described to contributors and users.
2. Read the relevant pages under `docs/content/docs/` for the area you're touching (e.g. if you're editing the parser, read `docs/content/docs/modding/rui-syntax/grammar-spec.mdx` and `docs/content/docs/internals/architecture/parser-and-renderer.mdx`).
3. Read `ROADMAP.md` if the change affects roadmap status.

**After making changes:**
1. Update `README.md` if the change alters how someone gets started, builds, or uses the repo.
2. Update the affected `docs/content/docs/**` pages so prose, code samples, and API references match the new behavior.
3. Update `ROADMAP.md` if a roadmap item was completed or newly scoped.
4. Include the doc updates in the **same commit** as the code change. Stale docs are treated as bugs.

**Exception:** skip the doc update only if the change is provably doc-invisible — e.g. an internal refactor with identical external behavior, a build config tweak, a comment typo. When in doubt, update the docs.
