# API.md

> Document every endpoint/interface here. Base URL: `http://localhost:8000`

## Endpoints

| Endpoint | Method | Purpose | Input | Output | Errors | Authentication |
|----------|--------|---------|-------|--------|--------|----------------|
| `/` | GET | Frontend SPA (Map / Feed / Report) | — | 200 → HTML | — | none |
| `/docs` | GET | Interactive Swagger UI | — | HTML | — | none |
| `/health` | GET | Liveness check | — | `{"status":"ok"}` | — | none |
| `/static/*` | GET | Static assets (CSS/JS/Leaflet) | — | files | 404 | none |
| `/uploads/{filename}` | GET | Uploaded report photos | path `filename` | image file | 404 | none |
| `/reports` | POST | Create report (JSON body) | `ReportCreate` JSON (see below) | 201 → report object | 422 validation | none |
| `/reports/upload` | POST | Create report (multipart form) + optional photo | form fields (same as ReportCreate) + `photo` file | 201 → report object | 422 validation | none |
| `/reports` | GET | List reports, newest first | query `limit` (1–500, default 100), `offset` (≥0, default 0) | 200 → array of report objects | 422 invalid query | none |
| `/reports/{id}` | GET | Single report + status timeline | path `id` | 200 → report object with `updates[]` | 404 not found | none |
| `/reports/{id}/dispatch` | POST | Auto-assign nearest available team | path `id` | 200 → `{assignment_id, incident_id, team, distance_km, assigned_at, incident_status}` | 404 report · 409 already assigned / none available | none |
| `/reports/{id}/updates` | POST | Add a case status update | JSON `{status, note}` | 201 → case update object | 404 report · 422 invalid status | none |
| `/teams` | GET | List rescue teams | query `lat`,`lng` (optional, must be together) | 200 → team objects (+`distance_km`) | 422 coords mismatch | none |
| `/teams/{id}` | PATCH | Toggle team availability | JSON `{available: bool}` | 200 → team object | 404 team · 422 invalid body | none |
| `/centers` | GET | List rescue centres | query `lat`,`lng` (optional, must be together) | 200 → centre objects (+`distance_km`) | 422 coords mismatch | none |
| `/centers/nearest` | GET | Nearest centres to a point | query `lat`,`lng` (required), `limit` (1–50, default 5) | 200 → centres sorted by `distance_km` | 422 missing coords | none |
| `/dashboard` | GET | Aggregated forest-health stats | — | 200 → stats JSON | — | none |

## `ReportCreate` fields

| Field | Type | Required | Rules |
|-------|------|----------|-------|
| `incident_type` | string | yes | one of `animal_in_distress`, `forest_fire` |
| `severity` | string | no | `low` \| `medium` \| `high` \| `critical`; default `medium` |
| `title` | string | yes | non-blank, ≤ 200 chars |
| `description` | string | no | ≤ 5000 chars |
| `species` | string | no | ≤ 100 chars; empty → null |
| `latitude` | float | yes | −90 … 90 |
| `longitude` | float | yes | −180 … 180 |
| `reported_by` | string | no | ≤ 100 chars; default `anonymous` |
| `photo` | file | no | multipart only; JPEG/PNG/GIF/WEBP, ≤ 5 MB |

Unknown/extra fields are rejected (422).

## Example

```bash
curl -X POST http://localhost:8000/reports \
  -H 'Content-Type: application/json' \
  -d '{"incident_type":"animal_in_distress","severity":"high",
       "title":"Leopard trapped in snare","species":"Leopard",
       "latitude":26.9124,"longitude":75.7873}'
```

## Errors

- `422` — validation failed; body contains a list of `{loc, msg, type}` (pydantic format).
- `404` — `{"detail": "report not found"}`.

## Authentication

- None yet. Planned with the users/authorities module.
