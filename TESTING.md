# TESTING.md

## How to run tests

```bash
cd backend
python3 -m pytest tests -q          # all tests
python3 -m pytest tests -v          # verbose
python3 -m pytest tests/test_reporting.py   # one module
```

## Test structure

```
backend/tests/
├── conftest.py                     # in-memory SQLite fixtures + TestClient
├── test_geo.py                     # coordinate validation + haversine (unit)
├── test_reporting.py               # report business logic (normal / invalid / boundary)
├── test_api_reporting.py           # report HTTP integration (happy path + 404s)
├── test_api_reporting_bounds.py    # report HTTP invalid inputs + photo upload
├── test_static.py                  # SPA + static + photo round-trip
├── test_seed.py                    # demo seed (idempotent, demo case timeline)
├── test_dispatch.py                # nearest-available assignment (logic + API)
├── test_cases.py                   # status updates / timeline / team release
├── test_centers.py                 # centre finder (sorted, limit, coords required)
└── test_dashboard.py               # aggregate stats + API
```

## Fixtures

- `db_engine` — a fresh in-memory SQLite database per test (tables created/dropped around each test).
- `db_session` — a direct session for business-logic tests.
- `client` — `TestClient` with the `get_db` dependency overridden to the in-memory DB.
  Test artifacts (DB file, photos) are redirected to a temp dir via `FAWA_*` env vars in `conftest.py`,
  so tests never write into the project tree.

## Important test cases

- **Normal:** valid report → stored → correct response (fields, `status`, `created_at`).
- **Invalid:** missing/blank title, unknown `incident_type`, unknown `severity`,
  out-of-range latitude/longitude, unknown fields, oversized title/description → rejected with 422.
- **Boundary:** coordinate range limits (±90/±180), NaN, non-numeric, title length limit,
  `limit=0` on listing, photo with non-image bytes, empty-string `species` → null.
- **Dispatch:** nearest available team chosen, busy teams skipped, 409 when none available
  or already assigned, team marked busy, distance computed correctly.
- **Cases:** status advance + timeline order, invalid status rejected, closing/releasing frees the team.
- **Centres:** sorted by distance, limit respected, coords required for `/nearest`.
- **Dashboard:** counts correct, closed cases excluded, team availability reflected.
- **Integration:** full flow through the HTTP layer — request → validation → DB → response
  (create, list newest-first, detail with `updates`+`assignments`, dispatch, update, 404s).

## How integration tests work

`TestClient` exercises the real FastAPI app; the only substitution is the database:
the app's `get_db` dependency is overridden to point at the in-memory engine. Everything
else (routers, pydantic validation, business logic, storage) runs unchanged.
