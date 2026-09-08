# DATABASE_DESIGN.md — structured plant knowledge (redesign 2026-09-05)

## Plant data (frontend, structured)

`window.PLANTS` in `js/plant-data.js` — an array of objects, not static HTML:
```
{ id, name, scientificName, icon, description, habitat, benefits[], care{water,light,soil} }
```
The Database screen (`navigation.js renderDatabase`) renders cards from this array and supports a
live search filter. Card tap opens a detail sheet (reuses the information modal).

## Tips data

`window.plantTips` = `{ seed:[], sprout:[], growing:[], mature:[] }` — one tip surfaced at a time.

## Future backend / searchable database

Because the UI consumes a plain array, the frontend can later point at:
- a local `plants.json`, or
- a FastAPI endpoint (e.g. `GET /plants?q=`) backed by a `plants` table.
The render layer only needs its data source swapped; no markup changes required.

## Connection to the existing backend

The existing FastAPI/SQLite layer (`incidents`, `rescue_teams`, `rescue_centers`, …) is untouched.
A future `plants` table would live alongside it; the frontend would keep using `api()` for it.
