# DECISIONS.md

> Record important architectural decisions here. Use the template below.

## Template

- **Decision:**
- **Problem:**
- **Options considered:**
- **Chosen solution:**
- **Reason:**
- **Consequences:**

## Decisions log

### 2026-09-04 — Tech stack

- **Decision:** Python + FastAPI + SQLite backend, with a simple HTML/JS frontend.
- **Problem:** Need a stack that supports fast, iterative, well-tested feature development (per the development protocol) without heavy infrastructure.
- **Options considered:** FastAPI + SQLite; Django + SQLite; Node.js/Express + SQLite; FastAPI API-first with frontend deferred.
- **Chosen solution:** FastAPI + SQLite, simple HTML/JS frontend served by the backend.
- **Reason:** Lightweight and fast to build; clean JSON API; pytest gives first-class test coverage (normal/invalid/boundary/integration cases are mandatory); SQLite is zero-config for local development; a plain HTML/JS frontend avoids a build step and keeps dependencies minimal.
- **Consequences:** No built-in admin UI (Django would have provided one) — an admin view can be added later if authorities/users management requires it. SQLite may be swapped for Postgres later if concurrency/scale demands it (the data layer is kept isolated to make that cheap).

### 2026-09-04 — Hackathon scope cut

- **Decision:** Build 8 features (reporting core, map, feed, dispatch, tracking, center finder, dashboard) and defer the satellite/ML/LLM features.
- **Problem:** 26 requested features; several need satellite imagery, image-classification models, LLMs, or large datasets that cannot be demonstrated reliably in one weekend.
- **Options considered:** (a) attempt everything thinly; (b) pick a coherent demo story and do it well; (c) randomly pick features.
- **Chosen solution:** (b) — one demo story: Report → Map → Dispatch → Track → Find help → Dashboard, with a unified "Incident" data model so animal-rescue and forest-fire reports share one pipeline.
- **Reason:** Maximizes the number of demonstrable, working features while keeping the codebase understandable and tested (per the protocol's "no over-engineering" and "working + understandable" rules).
- **Consequences:** Conflict alerts, roadkill, sightings can later flow through the same report stream by adding `incident_type` values. Deferred features are documented in FEATURES.md and can be added without rework.

### 2026-09-04 — Two create endpoints (JSON + multipart)

- **Decision:** `POST /reports` accepts JSON; `POST /reports/upload` accepts multipart form with an optional photo.
- **Problem:** Reports need a photo upload, but JSON bodies can't carry files; a multipart-only API is awkward for non-browser clients and tests.
- **Options considered:** multipart-only; JSON-only (photo as base64); JSON + separate photo endpoint; JSON + multipart endpoint sharing one schema.
- **Chosen solution:** Two endpoints sharing the same `ReportCreate` schema and `create_report` logic.
- **Reason:** Both paths re-use one validation schema and one storage function, so behavior cannot drift; each client type gets the natural interface.
- **Consequences:** Slightly more surface area in API.md; the frontend will use the multipart endpoint.

### 2026-09-04 — Photos on local disk (not in the DB)

- **Decision:** Store uploaded photos as files under `FAWA_PHOTOS_DIR`; keep only the filename on the incident.
- **Problem:** Where to put user-uploaded photos?
- **Options considered:** BLOB in SQLite; base64 in the DB; local filesystem; external object storage.
- **Chosen solution:** Local filesystem with a UUID filename + magic-byte type check and a 5 MB cap.
- **Reason:** Keeps the DB small and fast; trivially swappable for object storage later; zero new dependencies.
- **Consequences:** Backup must include the photos directory; a static-mount route will serve photos once the frontend lands.

### 2026-09-04 — In-memory SQLite for tests

- **Decision:** Integration tests run the real app against an in-memory SQLite DB via a `get_db` dependency override.
- **Problem:** Tests must be fast, isolated, and must not write into the project tree.
- **Options considered:** real SQLite file per test run; mocking the ORM; in-memory DB.
- **Chosen solution:** In-memory SQLite (StaticPool, check_same_thread off) + temp-dir env vars for photos.
- **Reason:** Full fidelity (real SQL, real ORM, real HTTP via TestClient) with instant setup/teardown and no cleanup.
- **Consequences:** SQLite-specific behaviour is what's tested (fine — it's the dev DB); any future Postgres swap would add a separate integration run.

### 2026-09-05 — Free-only stack (no paid APIs)

- **Decision:** Use only free/open-source components: FastAPI, SQLite, Leaflet (vendored), OpenStreetMap tiles. No paid APIs or API keys.
- **Problem:** Budget is zero; the demo must work anywhere, including with flaky/no internet at the venue.
- **Options considered:** CDN-hosted Leaflet; paid tile providers; ML/LLM SaaS features.
- **Chosen solution:** Vendor Leaflet locally under `static/vendor/`; use OSM tiles (free, attribution only); defer all paid/SaaS features.
- **Reason:** Removes network/CDN failure modes, avoids every cost, and keeps the app self-contained.
- **Consequences:** The map needs internet for the tile images only (pins, feed, forms all work offline); swapping in a different tile provider later is a one-line change.

### 2026-09-05 — Root serves the SPA

- **Decision:** `GET /` now returns the HTML frontend instead of the JSON info blob.
- **Problem:** Where should the UI live? (The old `/` returned `{name, status, version}`.)
- **Options considered:** keep JSON at `/` and put the UI at `/app`; move API under `/api/*`; serve SPA at `/`.
- **Chosen solution:** Serve the SPA at `/`; keep the JSON API at `/reports*`; `/health` stays JSON; `/docs` is the Swagger UI.
- **Reason:** Cleanest for a demo (open the app, see the map); avoids breaking the working `/reports` endpoints (no `/api` prefix churn).
- **Consequences:** The old JSON root is gone (tests updated); API info now lives at `/docs` and `/health`.

### 2026-09-05 — Demo seed data

- **Decision:** On first startup, seed 3 rescue teams, 3 rescue centers and 6 sample incidents around Rajasthan if the incidents table is empty.
- **Problem:** The map/feed look empty at a demo without data entry.
- **Options considered:** no seed (empty state only); a manual seed script; auto-seed-if-empty.
- **Chosen solution:** Auto-seed-if-empty in the lifespan, idempotent (skips when data exists).
- **Reason:** Zero setup for the demo; deleting `backend/data/` restores a clean demo state.
- **Consequences:** A fresh deployment always starts with sample data; documented in DEVELOPMENT.md ("reset demo data").

### 2026-09-05 — Dispatch = nearest available team, auto-assigned

- **Decision:** `POST /reports/{id}/dispatch` picks the closest team with `available=True` via haversine, sets the incident to `assigned`, logs a case update, and marks the team busy. One active assignment per incident.
- **Problem:** How should "assign reported incidents to the nearest available rescue team" work with no real-time positioning of teams?
- **Options considered:** manual team pick by the user; nearest team regardless of availability; nearest available with busy-flag.
- **Chosen solution:** Nearest available with a busy flag (toggled via `PATCH /teams/{id}`), single active assignment (re-dispatch → 409).
- **Reason:** Matches the feature wording exactly ("nearest available"), needs no GPS hardware, and stays explainable at a demo.
- **Consequences:** Teams have only home-base coordinates (not live positions); availability is a manual toggle; re-dispatch requires closing/releasing or a future feature.

### 2026-09-05 — Case lifecycle is a flat allowed-set, not a state machine

- **Decision:** Case updates accept any status from `reported/assigned/rescued/treatment/released/closed`; no enforced transition graph. `released`/`closed` frees the assigned team.
- **Problem:** Enforce a strict transition order, or keep it flexible?
- **Options considered:** full state-machine with allowed transitions; flat allowed-set; free-text status.
- **Chosen solution:** Flat allowed-set (validated in the schema) + the team-release rule.
- **Reason:** Real rescue workflows skip/roll back states; a rigid machine would block legitimate updates during a demo. The allowed-set still prevents garbage data.
- **Consequences:** The UI suggests "next" statuses but the API doesn't enforce order; documented as a known limitation.

### 2026-09-05 — Dashboard aggregates only (no time-series)

- **Decision:** The dashboard computes live aggregates (counts by type/severity/status + team/centre availability) rather than charting history.
- **Problem:** "Forest health dashboard" could imply historical trend charts.
- **Options considered:** store/plot time-series; aggregate only.
- **Chosen solution:** Aggregate only; "population trends" stays deferred (no historical data exists yet).
- **Reason:** With a weekend of data there is nothing meaningful to trend; aggregates are correct, fast, and cheap.
- **Consequences:** If trends are needed later, `created_at` is already stored on every row, so a time-bucketed query can be added without schema changes.
