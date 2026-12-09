# File Manager — design system 0.3

Status: 0.3 library, foundations sheet and Light/Dark review boards built and visually reviewed in the [Figma file](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-972). Application styling has not been changed; implementation and usability validation remain separate work. Exact node and variable IDs are in [figma-state.json](figma-state.json); check results are in [figma-validation.json](figma-validation.json).

| Where | What |
|---|---|
| Page 01 · [Foundations](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-972) | Color roles (Light and Dark), type, spacing and radius, density, elevation, interaction states, icons, contrast |
| Page 01 · [Component review · Light](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-1021) / [Dark](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=70-2597) | Every comfortable variant of every set as a captioned linked instance; Dark is the same board with the Dark mode set |
| Page 01 · Components sections | Main components grouped as Icons, Actions, Inputs & selection, Navigation, Files, Menus & overlays, Feedback & status |
| Page 02 · Workspace patterns | Four screens (one Dark) built from instances |
| Page 03 · Complete flows & preferences | 36 flow and settings frames; start at `FM / START HERE · v0.3` |

## Changes since 0.1

- **Theme is a variable mode, not a variant.** The `Theme` variant axis and the 12 Dark icon components were removed. Frames set the `FM / Color` mode; instances inherit it.
- **New tokens:** `color/on-error`, `color/inverse-surface`, `color/inverse-on-surface`, `color/inverse-primary`, `color/scrim`, `focus/*`, `selection/indicator-width`, `motion/*` (17 variables, 85 → 102).
- **New sets:** Select, Radio option, Setting row, Breadcrumb, Pane divider, File tile, Column header, Context menu, Tooltip, Toast (17 → 27 sets, 198 → 215 variants).
- **Replaced:** v0.1 `Menu item` (7:637) is retired; the current `FM / Menu item` (21:362, formerly "Menu action") has Type × State.
- **New states:** Danger tone on Filled buttons, compact density for Icon button, Field and Tab, Hover/Open on Select, focus variants for Checkbox, Radio and Switch, Selected + Unfocused, Cut + Selected, Drop target and Rename on File row, Preparing/Paused on Progress, Loading on State panel, Input on Dialog.
- **Density removed** from Checkbox, Status badge and State panel (their size does not change with density).
- **Construction:** translucent state paints are now separate layers (see [Construction rules](#construction-rules)); every radius, padding and gap is bound to a token.
- **Icons:** 24 → 32; Back, Forward and Up redrawn as arrows so they no longer duplicate the chevrons.

Migration: replace `Theme=Dark` instances by setting the Dark mode on the containing frame; swap any remaining v0.1 Menu item instances to `FM / Menu item` Type=Action.

## Direction

Material 3 provides semantic color roles, typography hierarchy, surface hierarchy and state conventions. Desktop adaptations provide denser file rows, persistent paths and tabs, pointer hover, keyboard focus and an optional two-pane workspace. This is an application-specific adaptation, not a claim of exact coverage of every Material component.

Use Roboto for the design specimens. A Qt implementation should bundle an appropriately licensed font or explicitly test system-font fallbacks. Error, warning and success always pair color with text or an icon.

## Tokens

Three collections. Every variable has explicit scopes and WEB code syntax `var(--fm-<path>)`, e.g. `color/primary` → `var(--fm-color-primary)`. The export is [tokens.json](tokens.json).

| Collection | Modes | Variables | Contents |
|---|---|---|---|
| `FM / Primitives` | Value | 43 | `palette/<hex>` raw colors; no scopes (hidden from pickers) |
| `FM / Color` | Light, Dark | 26 | Semantic roles, each an alias of a primitive per mode |
| `FM / Metrics` | Value | 33 | space, radius, density, focus, selection, motion |

### Color roles

| Role | Light | Dark | Use |
|---|---|---|---|
| `surface` | #F7F9FF | #111318 | Window and pane background |
| `surface-container` | #EDF1F9 | #1D2026 | Sidebar, cards, menus, state panels |
| `surface-container-high` | #E3E9F3 | #282C34 | Dialogs, progress tracks, neutral badges, file thumbnails, unfocused selection |
| `scrim` | #000000 | #000000 | Dims the window behind modal dialogs (Material 3 applies it at 32%) |
| `on-surface` | #191C20 | #E2E6EF | Primary text and icons |
| `on-surface-variant` | #444B57 | #BDC6D6 | Secondary text, metadata, default icon color |
| `outline` | #707987 | #8993A3 | Borders that must be seen: outlined buttons, fields, selects, switch track, pane-divider grip |
| `outline-variant` | #C3CCDA | #414A58 | Decorative dividers and edges only: menu border and separators, breadcrumb, pane divider line |
| `primary` | #174EA6 | #A8C7FA | Primary actions, focus ring, selection bar, links |
| `on-primary` | #FFFFFF | #002F65 | Content on primary |
| `primary-hover` | #103F8A | #C2D7FC | Filled primary button, hover |
| `primary-pressed` | #0A326F | #D5E3FD | Filled primary button, pressed |
| `primary-container` | #D6E3FF | #173E71 | Selected rows/items, tonal buttons, active tab |
| `on-primary-container` | #001B3E | #D6E3FF | Content on primary-container |
| `error` | #BA1A1A | #FFB4AB | Error text and borders, Danger button, destructive menu items |
| `on-error` | #FFFFFF | #690005 | Content on error |
| `error-container` | #FFDAD6 | #650D0D | Error cards, access-error badge |
| `on-error-container` | #410002 | #FFDAD6 | Content on error-container |
| `success` | #146C43 | #79DCAA | Success text and icons |
| `success-container` | #D0F5DF | #073C26 | Success badge |
| `warning` | #765800 | #F2CE73 | Warning text and icons |
| `warning-container` | #FFF0BE | #443400 | Warning notice and badge |
| `on-warning-container` | #332600 | #FFF0BE | Content on warning-container |
| `inverse-surface` | #2E3036 | #E2E6EF | Tooltip, toast |
| `inverse-on-surface` | #EFF0F7 | #2E3036 | Content on inverse-surface |
| `inverse-primary` | #A8C7FA | #174EA6 | Toast action |

Contrast: 21 pairs × 2 modes, all passing; minimum text ratio 5.47:1 (success on success-container, Light); outline on surface 4.18:1 against the 3:1 non-text target. See [contrast-report.json](contrast-report.json).

### Typography

All Roboto, tracking 0. Use styles, never raw sizes.

| Style | Weight | Size / line | Use |
|---|---|---|---|
| `FM / Display` | Bold | 48 / 56 | Empty-state hero, onboarding |
| `FM / Headline` | Medium | 32 / 40 | Dialog and page titles |
| `FM / Title` | Medium | 22 / 28 | Pane and panel titles |
| `FM / Subtitle` | Medium | 16 / 24 | Card titles, state-panel titles |
| `FM / Body` | Regular | 14 / 20 | File names, list cells, paragraphs |
| `FM / Label` | Medium | 14 / 20 | Buttons, tabs, menu items, navigation |
| `FM / Caption` | Regular | 12 / 16 | Metadata, shortcuts, helper and error text |

### Spacing, radius, density

- **Space** (`space/*`, scope Gap): 0, 2, 4, 8, 12, 16, 20, 24, 32, 40, 48, 64. All component padding and gaps are bound; no off-scale values remain.
- **Radius** (`radius/*`): none 0 · small 4 (checkbox, menus, column header, tooltip) · medium 8 (most controls) · large 12 (dialog content, cards, tiles, progress, state panels) · panel 16 (documentation panels and set frames; no component) · dialog 24 (Dialog) · pill 999 (buttons, switches, badges, bars, round icon badges).
- **Density** (`density/<mode>/*`): Comfortable is the default; Compact is a user setting that changes heights only.

| | rowHeight | controlHeight | navHeight |
|---|---|---|---|
| Comfortable | 48 | 40 | 44 |
| Compact | 32 | 32 | 36 |

### Elevation

One level: `FM / Elevation / Overlay` (drop shadow 0 8, blur 24, black 18%). It is used by Context menu, Toast and Dialog. Everything else is flat and separated by surface-container tones and outline-variant borders; context menus also carry a 1 px outline-variant border so they stay distinct in Dark mode.

### Interaction tokens

| Token / rule | Value |
|---|---|
| `focus/ring-width`, `focus/ring-offset` | 2 px `primary` ring, 2 px outside the control edge, corners follow the control |
| `selection/indicator-width` | 3 px `primary` leading bar (bottom bar on tabs) |
| Hover | Overlay of the content color at 8%; Filled Primary uses `primary-hover` instead |
| Pressed | Same overlay at 12%; Filled Primary uses `primary-pressed` |
| Disabled | Container `on-surface` 12%, content `on-surface` 38%; not focusable |
| Selected | `primary-container` fill + 3 px `primary` bar; window inactive: `surface-container-high` + `on-surface-variant` bar |
| Drop target | `primary-container` fill + dashed `primary` border |
| Cut | Icon at 38%; text keeps full contrast because cut items remain operable |
| `motion/duration/*` | short 100 ms (state layers, checkbox, switch) · medium 200 ms (menus, tooltips, tab indicator, selection) · long 300 ms (dialogs, toasts, panes) |
| `motion/easing/*` | standard `cubic-bezier(0.2, 0, 0, 1)` for entering/moving · exit `cubic-bezier(0.3, 0, 1, 1)` for leaving. Reduced motion sets durations to 0 except progress bars |

## Component inventory

27 component sets, 215 variants, 32 icons. "Comfortable/compact" means a `Density` axis. Text properties are editable on instances; text not listed is variant content (state-specific wording) and is edited directly on the instance.

| Set | Variants | Axes | Properties |
|---|---|---|---|
| **Actions** | | | |
| Button / Filled | 20 | Tone (Primary, Danger) × Density × State (Default, Hover, Pressed, Focus, Disabled) | Label |
| Button / Tonal | 10 | Density × State (same five) | Label |
| Button / Outlined | 10 | Density × State | Label |
| Button / Text | 10 | Density × State | Label |
| Icon button | 10 | Density × State | Icon (swap) |
| **Inputs & selection** | | | |
| Field | 10 | Density × State (Default, Hover, Focus, Error, Disabled) | Value, Message, Leading icon |
| Select | 10 | Density × State (Default, Hover, Focus, Open, Disabled) | Value |
| Checkbox | 8 | State (Off, On, Mixed, Disabled, Off + Focus, On + Focus, Mixed + Focus, On + Disabled) | — |
| Radio option | 5 | State (Off, On, Off + Focus, On + Focus, Disabled) | Label |
| Switch | 6 | State (Off, On, Off + Focus, On + Focus, Disabled, On + Disabled) | — |
| Setting row | 2 | State (Switch, Select) | Label, Description |
| **Navigation** | | | |
| Navigation item | 12 | Density × State (Default, Hover, Selected, Focus, Selected + Focus, Drop target) | Icon, Label |
| Tab | 10 | Density × State (Default, Active, Hover, Focus, Active + Focus) | Icon, Label |
| Breadcrumb | 3 | State (Default, Editing, Error) | Segment 1, Segment 2, Current, Path, Message, Show segment 1, Show segment 2 |
| Pane divider | 4 | State (Default, Hover, Focus, Dragging) | — |
| **Files** | | | |
| File row | 20 | Density × State (Default, Hover, Selected, Focus, Selected + Focus, Selected + Unfocused, Cut, Cut + Selected, Drop target, Rename) | Icon, Name, Kind, Modified |
| File tile | 7 | State (Default, Hover, Selected, Focus, Selected + Focus, Cut, Drop target) | Icon, Name, Detail |
| Column header | 9 | Sort (None, Ascending, Descending) × State (Default, Hover, Focus) | Label |
| **Menus & overlays** | | | |
| Menu item | 20 | Type (Action, Destructive, Submenu, Checkbox, Radio) × State (Default, Hover, Focus, Disabled) | Label, Shortcut, Checked, Indicator column |
| Context menu | 6 | State (File, Folder, Selection, Background, Location, Tab) | — |
| Tooltip | 1 | State (Default) | Label |
| Toast | 3 | State (Undo, Success, Error) | — |
| Dialog | 3 | State (Conflict, Destructive, Input) | — |
| **Feedback & status** | | | |
| Status badge | 4 | State (Neutral, Success, Warning, Error) | — |
| Progress | 5 | State (Preparing, Running, Paused, Complete, Error) | — |
| State panel | 4 | State (Loading, Empty, No results, Access error) | — |
| Plugin card | 3 | State (Enabled, Disabled, Incompatible) | Name, Description, Details |

Each set's Figma description holds its full usage rules. The key rules:

- **Buttons:** one Filled action per view. Danger is only for confirming an irreversible action and is paired with a Text "Cancel" that receives initial focus. Tonal keeps its color on hover (on-primary-container layer).
- **Icon button:** requires an accessible name and a matching tooltip; 40 / 32 px.
- **Field:** Error keeps the typed value, adds a trailing error icon and a message line below; the message is announced with the field.
- **Select vs Radio option:** Radio for up to four options shown in full; Select for five or more. Select's Open state uses Menu item Type=Radio rows.
- **Checkbox:** 18 px box in a 24 px target, always with a clickable label. **Switch** applies immediately and always sits in a Setting row.
- **Navigation item, Tab, File row, File tile:** selection and focus are independent states; selection never relies on color alone (bar, indicator or check badge).
- **Breadcrumb:** Ctrl+L or a click on empty space switches to Editing; Error shows the message below the bar (component grows from 40 to 60 px).
- **Pane divider:** 24 px hit area; Left/Right resize in 16 px steps; Home/End collapse a pane.
- **Column header:** Enter or click cycles Ascending → Descending; exposes the sort state.
- **Menu item / Context menu:** turn on Indicator column for every row in a menu that has a Checkbox or Radio row. Destructive (error label) is for recoverable actions such as Move to Trash. Plugin actions appear above the Trash group only when they apply.
- **Tooltip:** after 500 ms hover or immediately on keyboard focus; never interactive.
- **Toast:** auto-dismisses after 6 s, except while focused or hovered; Error stays until dismissed; one action at most.
- **Dialog:** focus is trapped and returns to the invoking control; Escape cancels; the confirming action is last.
- **Progress:** Error keeps what succeeded and offers Retry failed and Show details.
- **State panel:** every state names what happened and offers the next step (Cancel, New folder, Clear search, Go to Home); Access error is visually distinct from Empty.
- **Plugin card:** always shows source and verification ("Not verified" unless the publisher is verified); Incompatible explains why and offers Update instead of a dead-end disabled button.

## Construction rules

- Components bind every fill, stroke, radius, padding and gap to a variable, and every text layer uses an `FM /` text style.
- **State layers are layers.** A translucent paint on a variable-bound fill does not reliably propagate to instances, so hover/pressed/disabled overlays are an absolutely positioned `State layer` (or `Border layer`) child. It carries the bound color at 100% with the opacity on the layer. Leaf content (text, icons) uses layer opacity. Do not reintroduce paint-opacity on bound paints.
- The **focus ring** is a separate `Focus ring` layer at a −4 px inset with a 2 px inside stroke, so it never changes the control's size. Containers that host focusable children do not clip content.
- Auto-layout frames do not include strokes in layout, so borders and focus states never shift content.
- Use instance properties and icon swaps; do not detach. Keep construction components outside review frames.

## Workspace and plugin rules

- Single pane and tabs form the default workspace. Split view is an explicit user choice.
- The path and active pane remain identifiable. Selecting a file must not silently switch panes; the inactive pane shows Selected + Unfocused.
- The preview area is a host surface. A plugin supplies preview content; it does not rearrange the main workspace.
- Plugin actions appear in a context menu or actions area only when applicable. Explain unavailable actions where useful.
- Plugin settings use the same field, switch, select and validation patterns as application settings.
- Install/enable/disable/compatibility states are distinct. Do not imply that an enabled plugin is sandboxed or verified.
- Reset appearance/layout is available alongside customization settings.

## Interaction and accessibility

- **Focus vs selection:** arrow keys move focus; Space toggles selection; Shift/Ctrl extend it. Ring and bar can appear together, separately or not at all.
- **Menus:** arrows move, Enter activates, Right/Left open and close submenus, Escape closes. Shift+F10 or the Menu key opens the context menu for the focused item, and focus returns to it on close.
- **Dialogs:** modal dialogs trap focus, start on the safest action (Cancel on destructive dialogs), close on Escape and return focus to the invoking control.
- **Sizing:** rows 48 / 32 px, controls 40 / 32 px, nav items 44 / 36 px. Targets never shrink below 24 × 24 px.
- Theme, density and pane layout are independent settings.
- On macOS adapt shortcuts to Command; on Linux and Windows use platform conventions.
- Long file names truncate in rows and tabs with the full name in a tooltip or Properties. Error messages and destructive consequences are never truncated.
- Disabled content (38%) is exempt from contrast requirements but is never the only way to learn why an action is unavailable.

## Qt mapping

Use the token names in [tokens.json](tokens.json) as the proposed interface for a future theme adapter that generates QPalette/QSS and widget metrics. Figma's WEB code syntax is a design-token reference, not evidence that Qt QSS supports CSS custom properties. No Code Connect binding is claimed for Qt/C++.

## Sources

- [Material foundations](https://m3.material.io/foundations/)
- [Material 3 states](https://m3.material.io/foundations/interaction/states/overview)
- [Material theme roles and typography](https://developer.android.com/codelabs/m3-design-theming)
- [WCAG 2.2](https://www.w3.org/TR/WCAG22/)
- [Qt accessibility](https://doc.qt.io/qt-6/accessible.html)
