# Test Report — 2026-09-08 (home-screen restore round)

Reference: `uploads/TESTING.md` (owner-provided). Scope of this round:
restore the home growth imagery to 800 px-wide frames and re-verify the
whole app without changing anything else.

## 1. Backend suite (per TESTING.md "How to run tests")

Command: `cd backend && python3 -m pytest tests -q`
Result: **82 passed, 1 warning** (deprecation notice only).

Modules covered (as listed in TESTING.md): test_geo, test_reporting,
test_api_reporting, test_api_reporting_bounds, test_static, test_seed,
test_dispatch, test_cases, test_centers, test_dashboard — i.e. coordinate
validation, report normal/invalid/boundary cases, photo round-trip, SPA
static serving, nearest-team dispatch, case timelines, centre finder and
dashboard aggregates.

## 2. Frontend offline checks (scratch/dom_check)

`v2check.js` (27 checks) and `errcheck.js` run against BOTH
`fawa/preview.html` and `fawa/dist/index.html`:
- Result: **V2 OFFLINE: ALL PASS** on both; **no runtime JS errors** on both.
- Checks include: 7 stage layers, band crossfade, 7 uploads → 100% → final
  stage, FAB open/retract on second tap, restart archives + clears plant,
  history overlay lists past plants, community chat open/send/close,
  theme/language/notifications/profile settings, alert hidden on home,
  non-scroll home, no emoji.
- Data-URI integrity: 0 corrupted embedded URIs in preview (regression from
  the ?v-suffix bug, now guarded).

## 3. Imagery restore (the only change this round)

`assets/stage-0..6.jpg` regenerated at **800 px wide** from the enhanced
masters (`stage-N-hd.jpg`), quality 85 + light sharpen:
stage-0 800x1071 257KB · stage-1 800x1192 203KB · stage-2 800x1192 209KB ·
stage-3 800x1192 247KB · stage-4 800x1071 237KB · stage-5 800x1192 264KB ·
stage-6 800x1192 267KB.
Offline preview embeds (`stg-N.jpg`) rebuilt at 240 px (146 KB total) to stay
under the viewer size limit. `fawa/dist/assets/` refreshed with the 800 px
files for Vercel/Render.

## 4. Nothing else touched

No JS/CSS/markup changes this round; backend untouched (82/82 unchanged).
