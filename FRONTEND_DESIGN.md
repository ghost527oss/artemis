# FRONTEND_DESIGN.md — visual system (redesign 2026-09-05)

Full-screen, mobile-first environmental app. Forest identity + neumorphism + glassmorphism.
**No emoji anywhere** — all glyphs are custom stroke SVG from `static/js/icons.js`.

## Layers (load order in index.html)

1. `style.css` (legacy components, unchanged)
2. `design/variables.css` → tokens (colors/radius/shadow/type/safe-areas/motion)
3. `design/animations.css` → keyframes + `prefers-reduced-motion` + `.reduce-motion`
4. `themes/forest-theme.css` → body.shell background, glass/neu helpers, screens
5. `components/*.css` → shell, toolbar, progress, plant, fab, database, tools, settings, modal
6. `js/` → icons, plant-data, image-growth, app (legacy), plant-system, navigation

Edit **tokens** in `variables.css` and **motion** in `animations.css` only; component files consume them.

## Color system

Deep forest greens (`--c-bg-0/1/2`), leaf accents (`--c-leaf`, `--c-leaf-bright`), sun (`--c-sun`),
soil browns (`--c-soil-0/1`), light ink on dark (`--c-ink/-dim/-faint`). Severity colors are
inherited from the legacy `app.js` `SEVERITY_COLORS` (unchanged, used by map pins/charts).

## Glassmorphism / Neumorphism

- Glass: translucent white bg + `backdrop-filter: blur(--glass-blur)` + 1px light border + soft shadow.
- Neu: dual inset highlight/shadow (`--shadow-inset`) on top of a gradient — used for toolbar
  active state, brand tile, plant info control.

## Typography & spacing

Type scale `--fs-xs…xl`; system font stack (`--font`). Radius `--r-s/m/l/pill`.
Spacing by component padding (12–20px); content max-width ~420–560px centered on mobile, responsive
grids (`auto-fill,minmax`) expand on larger screens.

## Navigation

Primary = fixed glass **bottom toolbar** (4 tabs: Progress/Database/Tools/Settings), above the
bottom safe area. Tools hosts the legacy 5 views via `.tools-chips` (`.nav-btn` chips keep the
legacy `showView` wiring). Progress is default; the plant FAB + info control render **only** on
Progress (`body[data-shell]` CSS gating).

## Responsive & accessibility

`min-height:100dvh` + `env(safe-area-inset-*)`; touch targets ≥40px; `:focus-visible` outlines;
meaningful `aria-label`s; reduced-motion honored (media query + Settings toggle); state is not
conveyed by color alone (icons + text labels).
