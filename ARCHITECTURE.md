# ARCHITECTURE.md

> Forest & Animal Welfare Application — architecture overview.
> Keep this consistent with the actual code.

## Major components

- **Backend:** Python + FastAPI (REST/JSON API), SQLAlchemy ORM, SQLite storage.
- **Frontend:** single-page app (vanilla HTML/CSS/JS) served by the backend — no build step.
  Map uses Leaflet (vendored locally) + OpenStreetMap tiles (free, no API key).
- **Tests:** pytest with an in-memory SQLite database.

## Module layout (backend)

```
app/
├── main.py            # FastAPI app, lifespan (init_db + seed), CORS, static mounts, /
├── config.py          # paths (env-overridable)
├── constants.py       # allowed incident types / severities / lifecycle statuses
├── database.py        # engine + session factory + schema bootstrap
├── deps.py            # get_db dependency
├── geo.py             # coordinate validation + haversine distance
├── models.py          # SQLAlchemy models
├── schemas.py         # pydantic request/response + validation
├── reporting.py       # business logic (create / read / list)
├── dispatch.py        # business logic (nearest available team auto-assign)
├── cases.py           # business logic (status updates / timeline)
├── centers.py         # business logic (centre finder / nearest)
├── dashboard.py       # business logic (aggregate stats)
├── storage.py         # photo validation + disk storage
├── seed.py            # demo data (teams, centers, incidents + an in-progress case)
├── validation_errors.py
├── static/            # frontend (index.html, style.css, app.js, vendored Leaflet)
└── routers/           # reporting, dispatch, cases, centers, dashboard
```

## How they communicate

- **HTTP layer** (`routers/`) → **business logic** (`reporting.py`) → **ORM** (`models.py`) → **SQLite**.
- Validation happens at the schema layer (pydantic) before business logic runs; the
  same schema is reused by both the JSON and multipart endpoints, so the two input paths
  cannot drift.

## Data flow (report creation)

```
Browser SPA ──POST /reports/upload (multipart)──▶ FastAPI router
                                                    │ 1. pydantic ReportCreate validation
                                                    │ 2. storage.save_photo (magic bytes, 5 MB cap)
                                                    ▼
                                               reporting.create_report
                                                    │ 3. build Incident(status="reported")
                                                    ▼
                                               SQLite
                                                    │
                                                    ▼
                                          ReportOut response (JSON)
                                                    │
                          ┌─────────────────────────┴─────────────────────────┐
                          ▼                                                   ▼
                 SPA refreshes map markers                         SPA refreshes feed
```

Reading: `GET /reports` → SPA renders markers (`/uploads/{photo}` serves photos) and the feed.
The `/` route serves the SPA; `/static` serves assets; `/docs` is the Swagger UI.

## Important dependencies

- fastapi, uvicorn, sqlalchemy, pydantic v2, python-multipart (form/file parsing),
  pytest + httpx (tests). Deliberately no other libraries yet.
