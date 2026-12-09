# Validation status — design system 0.3

Reviewed 2026-12-09 in Figma file `qNyVuZx39G2xR9wX65e380`. Machine-readable results: [figma-validation.json](figma-validation.json).

## Verified in Figma

- **Inventory:** 27 component sets, 215 variants, 32 icons; 102 variables (43 primitives, 26 semantic colors with Light and Dark modes, 33 metrics); 7 text styles; 1 effect style. Each set's variant count equals the product of its variant axes.
- **Theme as a mode:** no component has a Theme variant. Screens and boards set the `FM / Color` mode explicitly (Dark frames 8:459, 24:1233, 26:2210 and 70:2597).
- **Bindings:** every visible solid fill and stroke on component-owned layers is bound to a color variable, and every text layer uses an `FM /` text style. 265 corner radii and 704 paddings/gaps are bound to tokens. 47 off-scale radii and two off-scale paddings were normalised; none remain.
- **State layers propagate to instances.** Paint opacity on variable-bound paints did not reach instances: hover rows, for example, rendered solid black. The fix moved opacity to the layer: 29 leaf nodes, plus 56 `State layer` and 7 `Border layer` children. After the fix, 0 instances on page 01 differ from their main component's fill.
- **Layout:** strokes are excluded from layout in 174 auto-layout frames; 19 non-content frames are unclipped so focus rings render. No top-level nodes on page 01 overlap. Breadcrumb Error now contains its message.
- **Contrast:** 21 pairs × 2 modes pass ([contrast-report.json](contrast-report.json)). Minimum text ratio is 5.47:1; outline on surface is 4.18:1 against a 3:1 target. Ratios were computed in Figma and recomputed independently from tokens.json; they agree within 0.01.
- **Dependent pages:** page 02 (143 instances) and page 03 (758 instances) have 0 missing main components and 0 overrides colliding with the new state layers.
- **Visual review:** screenshots of the following were reviewed after the final changes:
  - Foundations sections 01–08;
  - every group on Component review · Light;
  - the Actions and Feedback groups on Component review · Dark;
  - all component sections;
  - page 02;
  - page 03's context-menu and Dark Appearance screens.

## Passed locally

- tokens.json, contrast-report.json, figma-state.json and figma-validation.json parse as JSON. They are generated from the Figma export by one script that asserts the counts above.

## Not verified

- Interactive prototype behaviour, keyboard traversal and screen-reader output. The library is a static design; the keyboard rules are specifications.
- **index.html and figma-builder are still v0.1.** The earlier DOM checks (LinkeDOM, eleven checks on the preview script) and the "preview matches tokens.json" check apply to v0.1 and were not re-run. The preview does not contain the 0.3 tokens or components.
- Page 03 contains some detached, page-specific compositions, such as the inline Rename field in the Rename flow. They were not rebuilt from library instances.
- Browser visual review, responsive and long-content checks, and cross-platform Qt implementation and accessibility testing.
- Usability testing with representative users and plugin authors.

## Implementation boundary

The Qt application was not modified. These are design artifacts.
