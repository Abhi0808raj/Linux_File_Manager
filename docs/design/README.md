# File Manager — design package

Design system 0.4. Start with [the Figma foundations](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-972), then the [Light](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-1021) and [Dark](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=70-2597) component review boards.

## Contents

- [PRD](PRD.md): confirmed direction, proposed requirements, user journeys and release acceptance.
- [Design language](design-language.md): the look and feel of 0.4, where it comes from, window anatomy, patterns, writing and what not to do.
- [Design specification](design-system.md): tokens, components, states, construction rules, accessibility and plugin rules (0.4).
- [Delivery process](process.md): review, implementation milestones and contribution process.
- [Token export](tokens.json): colors (Light/Dark), typography, spacing, radius, density, focus, selection, state layers, motion and elevation (0.4.0).
- [Contrast results](contrast-report.json): 32 semantic pairs in both modes, all passing.
- [Figma state](figma-state.json): page, frame, section, component-set, icon, style and variable IDs.
- [Figma validation](figma-validation.json) and [validation status](validation.md): what was checked and what remains unverified.
- [Interactive preview](index.html) and [Figma builder](figma-builder/README.md): **still v0.1** (see below).

## Current Figma status

The [Figma file](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager) has three pages:

- **01 · Foundations & components:** 147 variables in three collections (Light/Dark color modes), seven text styles, one effect style, 38 component sets with 243 variants, 3 single components, and 56 icons. Also on this page: the Foundations sheet and the Light and Dark component review boards.
- **02 · Workspace patterns:** eight screens built from instances. Four are from 0.3 (Light workspace, Dark split workspace, plugins and settings, operations and recovery). Four are 0.4 review screens (Home, Folder and context menu, Settings, Home · Dark).
- **03 · Complete flows & preferences:** 36 flow and settings frames with 758 linked instances. Start at `FM / START HERE · v0.3`.

Figma has the 0.4 variables, components and review screens (updated 2026-12-16). The remaining Figma work is listed in [design-system.md](design-system.md#still-to-do-in-figma). The library is local to this file; it has not been published as a team library. Figma screens are static design examples.

## Preview and builder are behind

[index.html](index.html) and [figma-builder/](figma-builder/README.md) were written for v0.1. They still produce a Theme variant, 24 icons and 17 component sets, and they do not include the 0.3 tokens. tokens.json and the documents above are the source of truth; Figma follows them. To view the v0.1 preview, open it in a desktop browser or serve this directory with `python -m http.server 8765 --bind 127.0.0.1`.
