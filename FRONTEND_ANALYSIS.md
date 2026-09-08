# FRONTEND_ANALYSIS.md — PHASE 1: inspect before touching anything

_Written 2026-09-05 per `REDESIGN_NOTES.md` §1. Every statement was read from the actual files
(`backend/app/static/{index.html,style.css,app.js}`), not guessed. Baseline verified green:
`python3 -m pytest tests -q` → **82 passed** before any redesign work._

## 1. Existing architecture

- **Delivery:** FastAPI serves the SPA. `GET /` → `FileResponse(static/index.html)` (`main.py`).
  `GET /static/*` → `StaticFiles(directory=static)`; `GET /uploads/*` → photos.
- **No build step, no framework, no modules.** One global script `app.js`; one stylesheet `style.css`;
  vendored Leaflet at `/static/vendor/leaflet/`. Order in `index.html`: `leaflet.css`, `style.css`,
  then `leaflet.js`, `app.js` (both before `</body>`).
- **State:** a single global `state = {reports, teams, centers, dashboard, userLoc, openCaseId}`.
- **Data loading:** `loadAll()` = `Promise.all` of `/reports?limit=500`, `/teams`, `/centers`,
  `/dashboard`, then `renderAll()`.
- **HTTP helper:** `api(path, options)` (relative URLs, JSON, throws on `!res.ok`), `formatErrors`.
- **Inline handlers:** generated HTML embeds `onclick="openCase(id)"`, `toggleTeam(id, bool)`,
  `dispatchCase(id)`, `onsubmit="submitUpdate(event, id)"` — these are **global functions**, so any
  rewrite must keep them global or the inline handlers break.

## 2. Existing frontend components (5 views + chrome)

Navigation is a **top bar** of 5 tabs; `showView(name)` toggles `.view.active` + `.nav-btn.active`
and calls `map.invalidateSize()` when entering `map`.

| View (`#view-*`) | Renders | Key DOM ids |
|---|---|---|
| overview | stat grid, severity bar chart, recent list, nearby-geofence warning | `stat-grid`, `severity-chart`, `recent-list`, `nearby-warning`, `locate-overview` |
| map | Leaflet map + 3 toggleable layer groups | `map`, `layer-reports/teams/centers`, `.map-panel` |
| feed | report cards w/ photo, badges, time-ago | `feed`, `refresh-btn` |
| rescue | team cards (toggle busy/available, distance) + centre list (sorted by distance) | `team-grid`, `center-list`, `team-count`, `center-count`, `locate-rescue` |
| report | multipart form + geolocation + photo | `report-form`, `lat`, `lng`, `locate-btn`, `form-status` |

Plus chrome: `#alert-banner` (critical incidents, `localStorage["banner-dismissed"]`), `#modal`
(case detail: timeline, dispatch button, status-update form), `.footer`.

## 3. Functionality that MUST be preserved (REDESIGN_NOTES §2, §19)

1. Report create (JSON + multipart/photo) & the report form with geolocation.
2. Map with severity pins, layer toggles, popups, photo popups.
3. Feed; Overview dashboard (stats, severity chart, recent); nearby-threat geofence warning.
4. Rescue network: team availability toggle, centre finder with distances.
5. Case modal: timeline, dispatch nearest team, status update.
6. Critical alert banner + its `localStorage` dismissal.
7. `state`, `api()`, `loadAll()`, the global inline-handler functions, and `showView`.
8. All backend endpoints remain the single source of truth (no duplicate data in the UI).

## 4. Files that should NOT be unnecessarily modified

- `backend/app/**` (all Python) — the redesign is frontend-only; **do not touch** unless a phase proves
  a backend need (e.g. a future plant API). The 82 tests pin this layer.
- `backend/tests/**` — `test_static.py` asserts: `/` returns HTML containing the word **"Forest"**,
  and `/static/app.js`, `/static/style.css`, `/static/vendor/leaflet/leaflet.js|css` return **200**.
  ⇒ The redesign must keep the string "Forest" in `index.html` and those four asset paths alive.
- `app.js` core logic (data loading, API, map, modal, inline-handler globals) — keep working; only
  extend, don't gut.
- `style.css` — keep as the base/component layer; add the new design system as **separate** files.

## 5. New files to create (REDESIGN_NOTES §3, adapted to this project)

Under `backend/app/static/` (so they are served by the existing `/static` mount — no backend change):

```
static/
├── design/            # tokens + motion only; safe to edit without touching logic
│   ├── variables.css      # color/typography/spacing/shadow/glass/neumorphic tokens
│   └── animations.css     # keyframes + reduced-motion guards
├── themes/
│   └── forest-theme.css   # applies tokens to the app shell (green, leafy, depth)
├── components/
│   ├── app-shell.css      # full-screen shell, safe areas, 100dvh
│   ├── bottom-toolbar.css # glass 4-tab bar (Progress/Database/Tools/Settings)
│   ├── progress-screen.css
│   ├── plant-view.css     # soil + layered plant + sun
│   ├── plant-action-menu.css  # FAB + 2-action expansion
│   ├── database-screen.css
│   ├── tools-screen.css
│   ├── settings-screen.css
│   └── information-modal.css
└── js/
    ├── navigation.js      # new 4-tab shell, maps Tools→existing views
    ├── plant-system.js    # plant state, stages, persistence, tips (modular, no UI strings inlined)
    └── image-growth.js    # calculateGrowth(uploadHistory) — isolated, replaceable later
```

## 6. How to integrate safely (REDESIGN_NOTES §6, §25)

1. **Additive first:** create the design/components/js files and link them; existing views keep working.
2. **Keep `index.html` changes minimal and justified:** wrap existing `<section class="view">` blocks and
   the new screens in the new shell; add the bottom toolbar. The old top-bar tabs remain (or are mapped
   into **Tools**) so nothing is deleted. Explain any substantial `index.html` edit in this doc.
3. **Separate concerns:** visual = new CSS; plant logic = `js/plant-system.js` (+ `image-growth.js`);
   shell/nav = `js/navigation.js`. `app.js` only gains a thin hook (e.g. expose renderers), never a rewrite.
4. **Persistence:** plant state uses `localStorage` under one namespaced key (e.g. `fawa.plant.v1`),
   coexisting with the existing `banner-dismissed` key — no second incompatible storage system.
5. **No emojis** anywhere in the new UI (REDESIGN_NOTES §4): replace with inline SVG / CSS shapes.
6. **Test after each phase** (REDESIGN_NOTES §23/§24): run the 82 tests + boot + a rendered-DOM check.
   If any existing selector/string a test relies on must change, update this doc first and get confirmation.

## 7. Known constraints & open questions

- **Visual QA:** no real browser/screenshot tool is available in this sandbox. I can run the server and
  assert DOM/HTTP facts, but true pixel inspection is not possible here — I will say so, not pretend.
- The notes' "3D plant" must stay lightweight: **layered SVG/CSS**, no Three.js (§8, §29-§33).
- The existing app has **no** plant feature and **no** per-user identity; the plant is a local
  (localStorage) feature for now, designed so a backend endpoint can replace it later (§12, §18).
- Open: whether existing 5 tabs collapse fully into **Tools** now, or stay visible during transition.
  Recommendation: keep them reachable under **Tools** immediately (nothing hidden), retire the top bar
  only once the shell is verified.
