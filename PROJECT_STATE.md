# PROJECT_STATE.md

> The application's current memory. Update this file after every significant development step.

## PROJECT STATUS

**Completed:**
- Project initialization: documentation scaffold + tech-stack decision.
- Backend foundation: FastAPI app, SQLAlchemy data model, config, CORS, health endpoints.
- Features 1&2 — Incident Reporting (animal rescue + forest fire): create (JSON + multipart/photo),
  list, detail. Validated + tested.
- Features 3&4 — Wildlife Sightings Map + Community Reporting Feed (Leaflet map, feed, report form).
- Feature 5 — Rescue Team Dispatch: nearest available team auto-assign.
- Feature 6 — Animal Case Tracking: status timeline + team release on close.
- Feature 7 — Rescue Center Finder: nearest centre by distance.
- Feature 8 — Forest Health Dashboard: live aggregate stats.
- Stretch: critical-incident alert banner + client-side geofence "nearby threats" warning.
- Elegant single-page UI (Overview / Map / Feed / Rescue / Report + case-detail modal).

**Currently working on:**
- Optional polish (marker clustering, report filters, demo script) — nothing in progress right now.

**Next:**
- Polish, or begin deferred features (see docs/FEATURES.md).

**Known issues:**
- None. Known limitations (docs/AI_LOG.md): teams have home-base coords only; no live GPS;
  no enforced status-transition graph; no push/SMS; map tiles need internet.

**Important decisions:**
- Tech stack: Python + FastAPI + SQLite + simple HTML/JS frontend.
- Free-only stack: vendored Leaflet + OSM tiles, no paid APIs/keys.
- Hackathon scope cut: 8 in-scope features; satellite/ML/LLM features deferred.
- Dispatch = nearest available team (haversine); case lifecycle = flat allowed-set.

**Recent changes:**
- 2026-09-04: Created scaffold; chose stack; logged decisions.
- 2026-09-05: Implemented reporting core + tests (46). Verified live.
- 2026-09-05: Added frontend shell (map/feed/report), static serving, demo seed. 53 tests.
- 2026-09-05: Added dispatch, case tracking, centre finder, dashboard + UI redesign. 82 tests.
  App running as live preview on port 8000.

**Last verification:**
- 2026-09-05: `python3 -m pytest backend/tests -q` → 82 passed, 0 failed.
- 2026-09-05: Live boot check — /dashboard, /teams, /centers/nearest, dispatch (200 then 409),
  case update (201), invalid status (422), PATCH team (200) all verified over HTTP.

**Test status:**
- 82 tests passing. Run: `cd backend && python3 -m pytest tests -q`.

---

## REDESIGN 2026-09-05 — frontend shell + plant system (per docs/REDESIGN_NOTES.md)

**Completed (this pass):**
- Authored `backend/requirements.txt`, `backend/run.sh`, `backend/.gitignore`.
- New application shell: glass bottom toolbar (Progress/Database/Tools/Settings), top identity bar
  (SVG tree + sun), full-screen mobile-first layout (`100dvh`, safe areas).
- Progress screen: layered-SVG plant + organic soil, growth card, Plant/Upload FAB (Progress only),
  stage tips info control. Plant persists in `localStorage["fawa.plant.v1"]`.
- Database screen: structured `window.PLANTS` cards + live search + detail sheet.
- Design system: `static/design/{variables,animations}.css`, `themes/forest-theme.css`,
  `components/*.css`, `js/{icons,plant-data,image-growth,plant-system,navigation}.js`.
- **All emoji removed** from the UI and replaced with custom stroke SVG (`js/icons.js`).
- Legacy views (Overview/Map/Feed/Rescue/Report) preserved intact, now under **Tools**.

**Files modified:** `static/index.html` (shell + de-emoji; legacy sections preserved),
`static/app.js` (logic unchanged; glyphs swapped to SVG; exposes `window.map`; shell-reveal hook).

**Files unchanged (protected):** all `backend/app/**/*.py` and `backend/tests/**`.

**Tests performed:**
- `python3 -m pytest tests -q` → **82 passed** (existing functionality intact).
- jsdom runtime smoke (20 checks) → **ALL PASS** (shell, FAB gating, plant persist/growth, tips,
  legacy render, no-emoji).
- Live boot: `/` 200 with "Forest" + new shell markers; all new + legacy static assets 200;
  `/dashboard` pristine seed (7/3/3).

**Docs added:** FRONTEND_DESIGN.md, PLANT_SYSTEM.md, DATABASE_DESIGN.md, FRONTEND_ANALYSIS.md,
REDESIGN_NOTES.md.

**Known issues / limits:** no real-browser visual QA available in this sandbox (DOM/HTTP checks
only); plant photo upload is local-metadata-only (no server storage) by design; map tiles need internet.
**Next:** visual QA on device; optional plant backend endpoint; retire legacy light-theme remnants.
