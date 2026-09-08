# AI DEVELOPMENT LOG

> One entry per meaningful task, per the development protocol. Newest last.

---

FEATURE: Project initialization + backend foundation + Incident Reporting core

IMPLEMENTED:
- Documentation scaffold (PROJECT_STATE.md + docs/) and decisions log.
- FastAPI app with lifespan-based DB bootstrap, CORS, / and /health endpoints.
- SQLAlchemy data model: Incident, CaseUpdate, RescueTeam, RescueCenter, AssignedIncident.
- Reporting module: pydantic validation (types, severities, coordinates, lengths,
  extra-field rejection), JSON + multipart create endpoints, list (newest-first,
  limit/offset), detail endpoint, photo upload (magic-byte check + 5 MB cap).

FILES CHANGED:
- backend/app/{__init__,main,config,constants,database,deps,geo,models,schemas,
  reporting,storage,validation_errors}.py
- backend/app/routers/{__init__,reporting}.py
- backend/tests/{conftest,test_geo,test_reporting,test_api_reporting,
  test_api_reporting_bounds}.py
- backend/{requirements.txt,run.sh,README.md}, .gitignore
- docs/{ARCHITECTURE,FEATURES,API,DATABASE,TESTING,DEVELOPMENT,DECISIONS}.md, docs/AI_LOG.md
- PROJECT_STATE.md

TESTS:
- test_geo.py (7), test_reporting.py (17), test_api_reporting.py (7),
  test_api_reporting_bounds.py (15)

TEST RESULT:
PASS — 46 passed, 0 failed (pytest, 0.47s)

ERRORS FOUND:
- None blocking. One third-party deprecation warning (starlette TestClient + httpx) — not our code.

FIXES:
- None required.

DOCUMENTATION UPDATED:
- All docs/ files written; PROJECT_STATE.md updated; DECISIONS.md records 5 decisions.

KNOWN LIMITATIONS:
- No authentication yet; photos not yet served via static route; only reporting endpoints live.

NEXT STEP:
- Wildlife Sightings Map + Community Feed (frontend shell + static serving + seed data),
  OR Rescue Team Dispatch. Continue with the next feature spec.

---

FEATURE: Frontend shell (Map + Feed + Report form) + static serving + demo seed data

IMPLEMENTED:
- Single-page frontend (vanilla HTML/CSS/JS, no build step): Leaflet map with
  severity-coloured pins and photo popups, community feed, report form with
  geolocation + photo upload.
- Leaflet 1.9.4 vendored locally (JS/CSS/marker images) — no CDN dependency.
- FastAPI static mounts: /static (assets), /uploads (photos); / now serves the SPA.
- Demo seed: 3 rescue teams, 3 rescue centers, 6 sample incidents around Rajasthan,
  seeded once on first startup (idempotent).
- All free & open-source: OpenStreetMap tiles, no API keys.

FILES CHANGED:
- backend/app/main.py (SPA + static mounts + seed in lifespan, v0.2.0)
- backend/app/seed.py (new)
- backend/app/static/{index.html, style.css, app.js, vendor/leaflet/*} (new)
- backend/tests/{test_static.py, test_seed.py} (new)
- backend/tests/test_api_reporting.py (root-endpoint test updated for HTML)
- docs/{ARCHITECTURE, FEATURES, API, DECISIONS}.md

TESTS:
- 53 total (46 previous + 4 static + 4 seed − 1 replaced root test)

TEST RESULT:
PASS — 53 passed, 0 failed (pytest, 0.41s)

ERRORS FOUND:
- None.

FIXES:
- None.

DOCUMENTATION UPDATED:
- FEATURES.md (map/feed/report-UI marked implemented), API.md (/, /static, /uploads, /docs),
  ARCHITECTURE.md (frontend + seed), DECISIONS.md (4 new decisions).

KNOWN LIMITATIONS:
- Map tiles require internet (pins/feed/forms work offline).
- No clustering, no moderation/"verified" flag, no auth yet.

NEXT STEP:
- Rescue Team Dispatch (nearest available team auto-assign), or Case Tracking.

---

FEATURE: Rescue Dispatch + Case Tracking + Center Finder + Dashboard + UI redesign

IMPLEMENTED:
- Dispatch: GET /teams (+distance), PATCH /teams/{id} (availability), POST /reports/{id}/dispatch
  (nearest available team via haversine, status→assigned, case update logged, team marked busy).
- Case tracking: POST /reports/{id}/updates (status+note) with timeline; released/closed frees the team.
- Center finder: GET /centers (+distance), GET /centers/nearest (sorted, limit).
- Dashboard: GET /dashboard (totals, active fires/animal cases, by severity/type/status,
  team availability, centres, recent activity).
- UI redesign: Overview dashboard (stat cards, severity bars, recent list), Rescue view,
  case-detail modal (timeline + dispatch + status update), map layer toggles (reports/teams/centres),
  critical-incident alert banner, client-side geofence "nearby threats" warning.
- Seed: added an in-progress demo case (timeline + assignment) to showcase tracking on load.

FILES CHANGED:
- backend/app/{dispatch,cases,centers,dashboard}.py (new)
- backend/app/routers/{dispatch,cases,centers,dashboard}.py (new)
- backend/app/{schemas,models,main,seed}.py
- backend/app/static/{index.html,style.css,app.js} (rewritten)
- backend/tests/{test_dispatch,test_cases,test_centers,test_dashboard,test_seed}.py
- docs/{FEATURES,API,DATABASE,ARCHITECTURE,TESTING,DECISIONS}.md

TESTS:
- 82 total (53 previous + 11 dispatch + 8 cases + 6 centres + 6 dashboard, seed updated)

TEST RESULT:
PASS — 82 passed, 0 failed (pytest, 0.85s)

ERRORS FOUND:
- None.

FIXES:
- None.

DOCUMENTATION UPDATED:
- FEATURES.md (5–9 implemented), API.md (8 new endpoints), DATABASE.md (distance_km, rules),
  ARCHITECTURE.md (new modules), TESTING.md (structure + cases), DECISIONS.md (3 new decisions).

KNOWN LIMITATIONS:
- Teams have home-base coordinates only (no live GPS). Availability is a manual toggle.
- No enforced status-transition graph (any lifecycle status accepted). No push/SMS alerts.
- No routing/directions to centres (would need an external routing API).

NEXT STEP:
- Optional polish: marker clustering, report filters, README/demo script for judges.
- Or begin deferred features (e.g. wildlife sighting/species log as a new incident type).

