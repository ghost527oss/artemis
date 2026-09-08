# DEVELOPMENT.md

## How to install

```bash
cd backend
python3 -m venv .venv && source .venv/bin/activate   # optional
pip install -r requirements.txt
```

Requires Python 3.11+ (developed on 3.13).

## How to run

```bash
cd backend
./run.sh                                  # or:
python3 -m uvicorn app.main:app --reload --host 0.0.0.0 --port 8000
```

- API: http://localhost:8000
- Interactive docs (Swagger): http://localhost:8000/docs

## How to test

```bash
cd backend
python3 -m pytest tests -q
```

## Environment configuration

| Variable | Default | Purpose |
|----------|---------|---------|
| `FAWA_DATA_DIR` | `backend/data` | data directory |
| `FAWA_DB_PATH` | `{DATA_DIR}/fawa.db` | SQLite file |
| `FAWA_PHOTOS_DIR` | `{DATA_DIR}/photos` | uploaded photos |
| `PORT` | `8000` | `run.sh` listen port |

The database and photos directories are created automatically on startup.

## Common errors

- **`ModuleNotFoundError: No module named 'app'`** — run uvicorn/pytest from `backend/`
  (or with `backend/` on `PYTHONPATH`).
- **422 validation error** — check the error `detail` list; unknown fields are rejected,
  and `incident_type`/`severity` must be from the allowed sets.
- **Port already in use** — set `PORT=8001 ./run.sh`.

## Demo data

On first startup the app seeds 3 rescue teams, 3 rescue centers and 7 sample incidents
(6 fresh + 1 in-progress case with a timeline) around Rajasthan if the database is empty.
To reset to a clean demo:

```bash
rm -rf backend/data && ./backend/run.sh
```

## Cost / services

Everything is free and open-source: FastAPI, SQLite, Leaflet (vendored locally),
OpenStreetMap map tiles. No API keys or paid services are used. Map tiles require an
internet connection; pins, feed and the report form work offline.
