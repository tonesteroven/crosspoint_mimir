# Readest plugin (Mimir V1)

Staged for SD deployment at `/.crosspoint/plugins/readest/` so firmware
discovery and the on-device Plugins list pick it up as soon as it's copied
onto the card. See `docs/sd-plugins.md` in the firmware repo for the full
SD-plugin contract this folder follows.

## Current state: informational only

This folder currently ships only `manifest.json` and this `README.md` — no
`plugin.js` or `device.json`. That means:

- **Settings → Connectivity → Plugins** must be set to **Enabled** for this
  folder to be discovered at all.
- **Home → Plugins** lists it with the title/description from
  `manifest.json` and opens this README (as plain paged text) when selected.
  It has no catalog or browser action yet.
- `GET /api/plugins` reports `hasPluginJs: false` for it, so it shows as
  "No browser settings for this plugin" on the web Plugins page.

## Enabling the real reading UI

To make Readest's actual web UI load (in the File Manager page, per this
manifest's `"mount": "files"`), add a `plugin.js` here that calls
`CrossPoint.registerPlugin(renderFn)` per the browser plugin contract in
`docs/sd-plugins.md` (Surface 1) and `src/network/html/js/plugin-host.js`.
Any additional bundled assets (HTML/JS/CSS) it needs are served from this
same folder via `GET /plugin?name=readest&file=<asset>`.

## Books

There is no special `books_dir` in the SD-plugin contract — CrossPoint's
own library index scans the whole card. Keep EPUBs wherever the device's
Library already finds them; Readest's own `plugin.js` (once added) decides
how it locates and opens them, independent of this manifest.
