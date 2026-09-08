# FEATURES.md

> For every feature, fill in one entry of the template below.
> Update `Current status` and `Known limitations` after each change.

## Hackathon roadmap (26 requested → focused scope)

**In-scope (build order — one demo story: Report → Map → Dispatch → Track → Find help)**

1. 🐾 Animal Rescue Reporting — ✅ implemented (v0.1, shared core with #2)
2. 🔥 Forest Fire Reporting — ✅ implemented (v0.1, same pipeline + severity)
3. 🗺️ Wildlife Sightings Map — ✅ implemented (v0.2, Leaflet map of all reports)
4. 📢 Community Reporting Feed — ✅ implemented (v0.2, recent reports + photos)
5. 🚑 Rescue Team Dispatch — ✅ implemented (v0.3, nearest available auto-assign)
6. 🐾 Animal Case Tracking — ✅ implemented (v0.3, status timeline + team)
7. 🏥 Rescue Center Finder — ✅ implemented (v0.3, nearest centre by distance)
8. 📊 Forest Health Dashboard — ✅ implemented (v0.3, live stats overview)

**Stretch (partial, client-side only)**

- 🚨 Wildlife Emergency Alerts — ✅ implemented as a critical-incident banner + "nearby threats" (geofenced, client-side radius check) — no push/SMS.
- 📍 Geofenced Wildlife Warnings — ✅ basic version: warns when near high/critical active incidents (8 km).

**Deferred (not demoable reliably in a weekend — need satellite/ML/LLM APIs or large datasets)**

- 🛰️ Forest Change Detection, 📸 Species Identification, 🤖 Forest AI Assistant
- 🐅 Corridor Mapping, 📈 Population Trends, 🌱 Habitat Restoration Planner
- 🏆 Citizen Conservation Points, 👥 Volunteer Network, 🔔 Personalized Alerts
- 🚗 Roadkill Risk Zones, 🧭 Safe Wildlife Route, 💧 Water Source Monitoring
- 🐘 Human–Animal Conflict Alerts, 🏥 (see note below)

> Notes on scoping: items 1–2 share one report pipeline (unified "Incident" model) so
> there is no duplicated code. Conflict alerts and roadkill/sighting data can be fed from
> the same report stream later if a `conflict`/`roadkill` type is added. See docs/DECISIONS.md.

## Feature entries

### 1 & 2. Incident Reporting (animal rescue + forest fire)

- **Feature:** File a geo-tagged report (JSON or multipart form with optional photo).
- **Purpose:** Citizens/rangers report injured/trapped/endangered animals or forest fires; the report enters the case pipeline.
- **Inputs:** `incident_type` (`animal_in_distress` | `forest_fire`), `severity` (low/medium/high/critical, default medium), `title` (required, ≤200 chars), `description` (≤5000 chars), `species` (optional), `latitude`/`longitude` (required, valid ranges), `reported_by` (default "anonymous"), optional photo (JPEG/PNG/GIF/WEBP, ≤5 MB).
- **Outputs:** Created report (`status: reported`), list (newest first, limit/offset), detail (with status timeline).
- **Dependencies:** constants, geo validation, database, photo storage.
- **Current status:** ✅ Implemented + tested. `POST /reports` (JSON), `POST /reports/upload` (multipart), `GET /reports`, `GET /reports/{id}`.
- **Known limitations:** No authentication yet; photos served from disk (static mount comes with the frontend); `reported_by` is a free-text field (users module planned later).

### 3. Wildlife Sightings Map

- **Feature:** Interactive map showing all reports as colour-coded pins (🐾 animal / 🔥 fire), with popup details and photos.
- **Purpose:** Give forest staff, authorities and citizens one visual overview of incidents and hotspots.
- **Inputs:** Report data from `GET /reports` (already implemented).
- **Outputs:** Leaflet map (OpenStreetMap tiles, bundled locally — no paid API), popups with title/type/severity/species/photo/time.
- **Dependencies:** Leaflet (vendored), report listing endpoint.
- **Current status:** ✅ Implemented + tested. Served at `/`; tiles + library are fully local/free.
- **Known limitations:** No clustering yet; markers are simple severity-coloured pins.

### 4. Community Reporting Feed

- **Feature:** A feed of the latest verified reports with photos, severity badges and "time ago".
- **Purpose:** Give the community visibility into recent wildlife and forest incidents in the area.
- **Inputs:** Report data from `GET /reports`.
- **Outputs:** Responsive card grid, newest first.
- **Dependencies:** Report listing endpoint, `/uploads` photo serving.
- **Current status:** ✅ Implemented + tested.
- **Known limitations:** "Verified" flag not implemented yet (no moderation/users module).

### 5. Reporting UI (frontend shell)

- **Feature:** Single-page app with Map / Feed / Report tabs and a report form (geolocation, photo upload).
- **Purpose:** Let anyone file a report from the browser and see it appear on the map immediately.
- **Inputs:** Form fields mirroring `ReportCreate`; optional photo; "use my location" via browser geolocation.
- **Outputs:** `POST /reports/upload` (multipart) then refresh of map + feed.
- **Dependencies:** FastAPI static serving, reporting endpoints.
- **Current status:** ✅ Implemented + tested (manual + endpoint tests).
- **Known limitations:** Geolocation needs HTTPS + user permission (the live preview is HTTPS, so it works).

### 6. Rescue Team Dispatch

- **Feature:** Auto-assign the nearest *available* rescue team to an incident; teams toggle available/busy.
- **Purpose:** Remove manual decision-making — the system picks the closest free unit and logs the assignment.
- **Inputs:** `POST /reports/{id}/dispatch`; `PATCH /teams/{id}` `{available}`.
- **Outputs:** Assignment (team, distance_km, timestamp); incident status → `assigned`; a case-update is logged; the team is marked busy.
- **Dependencies:** geo (haversine), Incident/RescueTeam/AssignedIncident models.
- **Current status:** ✅ Implemented + tested (nearest-available, skips busy teams, 409 when none available or already assigned).
- **Known limitations:** Single active assignment per incident (re-dispatch returns 409); no shift/roster modelling.

### 7. Animal Case Tracking

- **Feature:** Status timeline on every report (`reported → assigned → rescued → treatment → released → closed`) with notes.
- **Purpose:** Track an animal through the full rescue lifecycle; give everyone visibility of progress.
- **Inputs:** `POST /reports/{id}/updates` `{status, note}`.
- **Outputs:** New `CaseUpdate` appended; incident `status` advances; closing/releasing a case frees the assigned team.
- **Dependencies:** Incident/CaseUpdate models.
- **Current status:** ✅ Implemented + tested (timeline ordering, status validation, team release on close).
- **Known limitations:** Any valid lifecycle status is accepted (no enforced transition graph — kept simple deliberately).

### 8. Rescue Center Finder

- **Feature:** List care centres; find the nearest ones to a given location.
- **Purpose:** Route rescuers/citizens to the closest wildlife hospital, vet or shelter.
- **Inputs:** `GET /centers`, `GET /centers/nearest?lat&lng&limit`.
- **Outputs:** Centre objects (name, type, phone, address, coords) with `distance_km` when coordinates are supplied.
- **Dependencies:** geo (haversine), RescueCenter model.
- **Current status:** ✅ Implemented + tested (sorted by distance, limit, coords required).
- **Known limitations:** No routing/directions (would need an external routing API — out of the free scope).

### 9. Forest Health Dashboard

- **Feature:** Live aggregate stats: totals, active fires, animals in distress, open cases, by severity/type/status, team/centre availability, recent activity.
- **Purpose:** One screen to see forest health at a glance.
- **Inputs:** `GET /dashboard`.
- **Outputs:** JSON aggregates; rendered as stat cards + severity bars + recent list.
- **Dependencies:** all models.
- **Current status:** ✅ Implemented + tested (counts, closed-case exclusion, team availability).
- **Known limitations:** Aggregates only — no time-series/charts of historical data (population trends deferred).
