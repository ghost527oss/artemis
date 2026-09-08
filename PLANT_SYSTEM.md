# PLANT_SYSTEM.md — plant growth feature (redesign 2026-09-05)

## States & stages

Stages (ordered): `seed → sprout → small → growing → larger → mature` (`window.PLANT_STAGES`).
The plant is drawn as **layered procedural SVG** (`plantSVG` in `js/plant-system.js`) — stem/trunk,
leaf pairs and canopy scale continuously with stage; no image sprites, no 3D engine.

## Plant record (persisted)

`localStorage["fawa.plant.v1"]`:
```
{ species, speciesName, stage, growthProgress, plantedAt,
  uploads: [{uploadedAt,name,size}], growthHistory: [{at,event,progress}] }
```
Coexists with the legacy `banner-dismissed` key. No second storage system.

## Actions

- **Plant a Tree** (FAB): creates the record at stage `seed`; renders; persists. Refuses if one exists.
- **Upload a Picture** (FAB): appends upload metadata, recomputes growth, updates stage + visual.
  *Explicit limitation:* v1 stores **metadata only** — the image bytes are NOT uploaded to any server.
- **Info (?)**: shows one tip at a time from `plantTips` keyed by stage bucket
  (`seed/sprout/growing/mature`), cycled via a cursor.

## Growth calculation

`window.calculateGrowth(uploadHistory)` in `js/image-growth.js`: deterministic, diminishing-returns
progression (0..1). `stageForProgress(progress)` maps to a stage index. The calculation is isolated
from UI so a future AI/image-analysis module can replace `calculateGrowth` without touching rendering.

## Future backend integration

The plant record is plain JSON; a `POST/GET /plant` endpoint can later replace localStorage by
swapping the `load()/save()` pair in `plant-system.js`. Nothing else changes.
