# Design language (design system 0.4)

Decided 2026-12-16. This note says how the app should look and feel, and why, so a new screen can be designed without re-reading the reference. Exact values are in [tokens.json](tokens.json); component specs are in [design-system.md](design-system.md); the Figma components are in the section "Components · 0.4 additions".

## Where it comes from

We follow the design language of the open-source file manager [rustyfiles](https://github.com/gelenmedya/rustyfiles) (MIT), studied from screenshots of its macOS build and from its source (`macos/Sources/RustyFiles/Theme.swift`, `Draw.swift`, `crates/rf-app/src/theme.rs`, `themes/*/theme.toml`).

We take the language only: layout, density, color roles, patterns and tone. We do not use its name, logo, icons or its glass and translucent materials. Its "Solid" palette is the base for our values; the colors in its screenshots are glass over a wallpaper and are not token values.

## Principles

1. **Neutral surfaces.** Three grey layers carry the structure: `surface-container` for the window, sidebar and bars; `surface` for the content card and the file list; `surface-container-high` for cards, tiles, menus and dialogs. No tinted greys.
2. **Text in three strengths.** `on-surface` for content, `on-surface-variant` for secondary text and metadata, `on-surface-muted` for section labels, shortcuts and hints. Never muted text for something the user must read.
3. **Quiet selection.** A grey `selection` fill plus a `primary` mark. Selection never relies on the fill alone.
4. **Sparing accent.** `primary` only where it means something: switches that are on, links, focus, the selection mark, progress and drive-usage bars, place icons on the Home page. No large accent fills except a single primary button.
5. **Dense, calm, rounded at 8.** Rows 32 (compact 24), controls 32 (28). Cards, tiles and rows use radius 8; menus 12; the content card 16; the address bar, switches and selected sidebar items are pills.

What we keep that the reference lacks: a visible focus ring, error, warning and success roles, a contrast check for every text pair, and a selection mark beside the fill.

## Window anatomy

| Part | Size | Surface | Notes |
|---|---|---|---|
| Tab bar | 40 high (32 compact) | `surface-container` | Tabs carry an icon and the folder name; `+` at the end |
| Address row | 48 high (40 compact) | `surface-container` | Sidebar toggle, back, forward, up, refresh, then the pill address bar (36 high) with terminal and search at its end |
| Sidebar | 232 wide (160 to 420) | `surface-container` | Home, then collapsible sections (Pinned, Drives, Tags) with muted headers; drives show a thin usage line; Trash and Settings at the bottom |
| Content card | fills the rest, inset 8 from the right and bottom | `surface`, radius 16, `outline-variant` border | Holds the command bar, the view and the status bar |
| Command bar | 44 high (38 compact) | inside the card | New menu, item actions, then filter, sort, layout and preview toggles at the end |
| Column header | 32 high | inside the card | Name, Date modified, Type, Size; size right-aligned |
| Status bar | 32 high | inside the card | Item count, then selection count and size |
| Preview pane | 300 wide (220 to 720) | inside the card | "Select an item to preview" when empty |

## Patterns

- **Home page.** Quick access tiles (icon in `primary`, name), Drives as cards with a usage bar and "232 GB free of 460 GB", Tags as cards with a dot and an item count, then Recent files with their folder and a relative time.
- **Details list.** Recent dates are relative ("12 h ago", "1 d ago"), older ones are short dates. Folders show "Calculate size" in muted text instead of a size.
- **Context menus.** An item menu starts with a row of icon buttons (cut, copy, paste, rename, share, delete, properties), then icon-led items in groups with shortcuts or submenu chevrons. The background menu holds view items (Layout, Sort, Group by, Refresh, Select, New) and folder items (Copy path, Open in Terminal). Actions that do not apply are disabled, never hidden.
- **Settings.** A page in a tab, not a dialog. Left: "Settings", a search field and the categories. Right: the category title, section headings, and one card per setting with an icon, a title, an optional description and one control at the end.
- **Toolbar buttons** are icon-only with a tooltip and an accessible name, except "New", which has a label and a menu.

## Writing

The reference writes settings the way we want ours: plain sentences that say what happens.

- Say the effect: "Takes effect when the app opens again."
- Say what Off means when it is not obvious: "Off: each folder remembers its own layout, sort and grouping."
- Give the example instead of the rule: "Binary: 1 KB = 1024 bytes. Decimal: 1 KB = 1000 bytes."
- Name the thing, not the feature: "Show hidden items", not "Hidden file visibility".

## Do not

- Do not use glass, blur or translucent window backgrounds.
- Do not tint neutral surfaces with the accent.
- Do not paint tracks or neutral badges with `surface-container-high`; on a card they disappear. Use `on-surface` at 12% as a separate layer.
- Do not let color be the only signal for state, selection, errors or tags.
- Do not hide an action because it does not apply; disable it and explain where useful.
