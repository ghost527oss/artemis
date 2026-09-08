# Round 7 — FAB fix, Restart & History, Community chat, working Settings

Date: 2026-09-08. All changes are additive; nothing earlier was deleted.

## 1. FAB (bottom-right) — toggle fix
- **Bug addressed:** second tap on the FAB did not retract the menu when the
  `fab.open` / `menu.open` classes ever desynchronised (once desynced, every
  tap re-opened it).
- **Fix (js/plant-system.js):** the *menu* class is now the single source of
  truth — `fab click → setFabOpen(!menu.classList.contains("open"))` — so any
  state always closes on the next tap. Tapping anywhere outside the FAB/menu
  also retracts the menu. `aria-expanded` is kept in sync.

## 2. FAB menu — two new actions
- **Restart Growth** (`#fab-restart`, js/plant-history.js): confirms, archives
  the current plant (species, final %, photo count, planted/archived dates)
  into `localStorage["fawa.history.v1"]`, then clears `fawa.plant.v1` so the
  home returns to the seed scene and a brand-new cycle can start
  (Plant a Tree / Upload a Picture).
- **History** (`#fab-history`): bottom-sheet list of archived plants, newest
  first (name, final %, care photos, planted/archived dates).

## 3. Tools → Community (chat)
- New Tools row (`#tool-community`, chat icon). navigation.js routes
  `data-view="community"` to `window.openCommunity()` (no legacy view change).
- js/community.js: local-first demo chat in `localStorage["fawa.chat.v1"]`,
  seeded with three member messages; your messages persist; a simulated member
  reply arrives ~0.9 s later. Input is HTML-escaped (XSS-safe).

## 4. Settings — every row now works (js/settings-system.js)
Preferences persist in `localStorage["fawa.prefs.v1"]`.
- **Profile:** set display name → home greeting becomes "Hello, <name>".
- **Notifications:** On/Off. Off adds `body.no-notify` → the emergency alert
  banner is hidden on every screen (`components/v4.css`). Push delivery is
  staged for a later release (documented in the modal note).
- **Privacy:** explains local-only storage; **Clear local data** removes all
  `fawa.*` keys and reloads (with confirm).
- **Theme:** Forest (default) / Night / Dawn — `body[data-theme=…]` variable
  overrides in `components/v4.css`, applied instantly, persisted.
- **Language:** English / हिन्दी — partial i18n: bottom tab labels + home
  greeting/subtitle (dictionary in settings-system.js). Full translation staged.
- **About:** version + attribution (Wikimedia Commons species photos with
  per-species attribution in Database, OSM map data, FastAPI + Leaflet).

## 5. Files
- **New:** `components/v4.css`, `js/plant-history.js`, `js/community.js`,
  `js/settings-system.js`, this document.
- **Modified (additive):** `index.html` (2 FAB buttons, Community row,
  `data-setting` attributes, 3 overlays, v4.css + 3 script tags, ?v=6),
  `js/icons.js` (+restart/history/chat glyphs), `js/plant-system.js`
  (FAB toggle fix), `js/navigation.js` (community routing).
- **Unchanged:** backend, species data, growth mapping, stage imagery.

## 6. Verification
`scratch/dom_check/v2check.js` extended to 27 checks (FAB open/retract,
restart archives+clears, history lists, community open/send/close, theme,
language, notifications, profile). ALL PASS on both `fawa/preview.html` and
`fawa/dist/index.html`; `errcheck.js` reports no runtime JS errors on either.

## 7. Round 8 addendum (2026-09-08, evening)

- **Sharper sequence:** stages 1-6 regenerated as ultra-sharp frames
  (843-848 x 1264, saved q90, mild sharpen) from new AI enhancements of the
  owner's photos; stage-0 (empty path) unchanged. Live/deploy uses these
  native >800 px files; offline preview embeds rebuilt at 240 px.
- **Less crossfade "bleed":** each image now holds fully until 85% of its
  band (was 70%) and the CSS opacity fade is 0.6 s (was 0.9 s) - transitions
  read as a clean quick dissolve instead of a long double-exposure.
  (js/plant-system.js blend window; components/v3.css transition.)
- **FAB detectability:** white 2 px ring + dark halo shadow on the green
  button so it stands out on any background (components/v4.css). Toggle
  behaviour unchanged: click opens the four options, second click retracts.
- Verified: v2check ALL PASS + errcheck clean on preview and dist builds;
  0 corrupted embedded URIs.
