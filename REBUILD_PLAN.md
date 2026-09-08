# REBUILD_PLAN.md — reference-as-spec implementation plan (2026-09-06)

Reference image = UI specification. Existing functionality MUST survive. Staged, tested.

## Stage 1 — Inspect (done)
Frontend: vanilla JS SPA in `backend/app/static/` (index.html shell + app.js legacy + js/* new modules).
Navigation: `navigation.js setShell()` 4 tabs; legacy views under Tools. Map: Leaflet in `app.js`.
Data: `js/species-data.js` (generated), personal plant in `localStorage["fawa.plant.v1"]`.
Backend: FastAPI `/reports /teams /centers /dashboard /uploads`. 82 tests pin it.

## Stage 2 — Global design system
Balanced palette (forest green + deep neutrals + brown + muted cream + glass), NOT all-green.
Refined type/spacing/radius/shadow in `design/variables.css`; premium surfaces in `themes/forest-theme.css`.

## Stage 3 — Progress screen
Immersive licensed forest-photo background + gradient depth; plant emerges FROM soil surface;
growth card repositioned so it never covers the plant; tip control; retractable FAB.

## Stage 4 — Plant a Tree flow (already: picker asks "What tree are you planting?") — polish.

## Stage 5 — Species database: scale to ~30+ plants & ~30+ animals with VERIFIED, semantically
correct primary images (Mango → tree, not fruit). Data separate from UI. `getSpeciesImage(id)`.
**DONE 2026-09-06:** `scripts/acquire_images.js` defines 66 species (32 plants / 34 animals).
Acquired 58/66 verified images (29 plants / 29 animals) from Wikimedia Commons with full
license + creator + attribution; 0 OK images missing attribution. Mango → "Mangifera indica"
TREE (not fruit); fruit-famous trees queried as "<sci> tree". 8 placeholders (Ashoka, Gulmohar,
Karanj, Gaur, Asian Koel, Eagle-Owl, Parakeet, Common Rose) show placeholder + reason per spec.
Acquisition paces 650ms/species + 3s backoff on Commons throttle ("You are making too many
requests"); merges with existing so re-runs only add, never downgrade. Verified: v2check 11/11,
smoke 22/22, pytest 82, live server serves 66 species. Data in `js/species-data.js`, UI reads via
`image-provider.getSpeciesImage(id)` — fully decoupled.

## Stage 6 — Database screen: search + category filters + rich cards + detail (image, gallery,
habitat, role, care, facts, attribution).

## Stage 7 — Tools/Settings per reference.  Stage 8 — real interactive map + compact glass Layers.
Stage 9 — integrate legacy.  Stage 10 — responsive.  Stage 11 — regression (pytest + jsdom + live).

## Visual rebuild (DONE 2026-09-06, stages 2/3/7/8/10)
- `design/variables.css`: rebalanced palette — forest green + warm brown (--c-bark-*) + cream
  (--c-cream/--c-sand) + warm-neutral ink; text is cream, NOT all-green.
- `components/v3.css` (new, loaded last): immersive licensed forest photo on Progress
  (Synevyr NNP — Rbrechko, CC BY-SA 4.0) with gradient legibility overlay; heading clutter
  hidden; plant emerges from soil mound centred; growth card anchored bottom-left clear of the
  plant; tip control mid-right; compact glass map Layers (white panel removed); grouped
  Settings (Account: Profile/Notifications/Privacy; App: Theme/Language/Reduce-motion/About);
  responsive 3-col @720px / 4-col @1024px grids.
- `index.html`: Settings regrouped, background-credit element (visible attribution), v3.css link.
- `js/icons.js`: added user/bell/lock/globe/palette stroke icons (no emoji).
Verified: node --check icons OK; preview rebuilt 219,239 B; v2check 11/11; smoke 22/22; pytest 82;
live server 200s for v3.css + new markup.

## Home screen exact-match + living growth (DONE 2026-09-06)
Reference home reproduced: round sprout badge top-left (back arrow only on sub-screens); sun
glow top-right over the immersive forest photo; lush sapling emerging from a larger soil mound;
"?" anchored at the soil line; wide glass Growth card BELOW the soil (left: label + big % + bar,
right: leaf + Stage + name); FAB menu as one glass panel with divider rows (Plant a Tree /
Upload a Picture); narrow pill toolbar with highlighted active tab.
Growth: plant SVG now scales continuously with progress; time-based growth (demo-compressed,
DEMO_FULL_MS) + uploads; the plant unfurls from the soil on render (fawa-plant-grow) and a 15s
tick re-renders only when the visible % changes, so it grows live. Verified via new v2check
assertions (upload increases %, svg rendered, grow anim on) — 14/14; smoke 22/22; pytest 82.

## Rule
After each stage: IMPLEMENT → RUN → TEST → INSPECT → FIX → VERIFY. Never claim untested success.
