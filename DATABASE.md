# DATABASE.md

> SQLite via SQLAlchemy. Connection string: `sqlite:///{DATA_DIR}/fawa.db`
> (override with `FAWA_DB_PATH`). Tables are auto-created at startup (`init_db()`).

## Tables / models

### `incidents` — the unified report record (animal rescue + forest fire)

| Column | Type | Notes |
|--------|------|-------|
| id | INTEGER PK | autoincrement |
| incident_type | VARCHAR(20), indexed | `animal_in_distress` \| `forest_fire` |
| severity | VARCHAR(20), indexed | low / medium / high / critical |
| status | VARCHAR(20), indexed | lifecycle: reported → assigned → rescued → treatment → released → closed |
| title | VARCHAR(200) | required |
| description | TEXT | |
| species | VARCHAR(100) | nullable |
| photo_filename | VARCHAR(255) | nullable; filename under `FAWA_PHOTOS_DIR` |
| latitude / longitude | FLOAT | required; validated −90..90 / −180..180 |
| reported_by | VARCHAR(100) | default "anonymous" |
| created_at | DATETIME | Python-side UTC default |

### `case_updates` — status timeline for case tracking

| Column | Type | Notes |
|--------|------|-------|
| id | INTEGER PK | |
| incident_id | INTEGER FK → incidents.id | ON DELETE CASCADE, indexed |
| status | VARCHAR(20) | |
| note | TEXT | |
| created_at | DATETIME | |

### `rescue_teams` — dispatchable rescue units

| Column | Type | Notes |
|--------|------|-------|
| id | INTEGER PK | |
| name | VARCHAR(120) | |
| specialty | VARCHAR(120) | default "general" |
| phone | VARCHAR(40) | |
| latitude / longitude | FLOAT | team's home base |
| available | BOOLEAN | default true |
| created_at | DATETIME | |

### `rescue_centers` — hospitals / vets / shelters (for the finder)

| Column | Type | Notes |
|--------|------|-------|
| id | INTEGER PK | |
| name | VARCHAR(120) | |
| center_type | VARCHAR(60) | default `wildlife_hospital` |
| phone | VARCHAR(40) | |
| address | VARCHAR(200) | |
| latitude / longitude | FLOAT | |
| created_at | DATETIME | |

### `assigned_incidents` — links an incident to its team (dispatch)

| Column | Type | Notes |
|--------|------|-------|
| id | INTEGER PK | |
| incident_id | INTEGER FK → incidents.id | ON DELETE CASCADE, indexed |
| team_id | INTEGER FK → rescue_teams.id | ON DELETE CASCADE, indexed |
| distance_km | FLOAT | distance team↔incident at assignment time |
| created_at | DATETIME | |

## Relationships

- `Incident` 1—∞ `CaseUpdate` (cascade delete)
- `Incident` 1—∞ `AssignedIncident` (cascade delete)
- `RescueTeam` 1—∞ `AssignedIncident` (cascade delete)

## Constraints

- Enforced in the application layer (pydantic): allowed `incident_type`, `severity`,
  coordinate ranges, field lengths, lifecycle `status` values for case updates.
- Business rules: dispatching requires an available team and a previously unassigned
  incident (one active assignment per incident); closing/releasing a case marks the
  assigned team available again.
- All API endpoints are live: reports, dispatch, case updates, teams, centres, dashboard.
