# Official Sol & Luna replacement — isolated integration

This branch is intentionally separate from main and the active planet/universe work.
The approved vector bundle is supplied separately as SPACETIME_Sol_Luna_SVG.zip.
Run `python tools/import_official_characters.py /path/SPACETIME_Sol_Luna_SVG.zip`.
The importer validates 28 SVGs and hashes before writing to app/src/main/assets/characters/official.

## Integration requirements
- Use chibi/front, side, back for live characters in the existing papercraft world, adult views for wardrobe, and dialogue/sol or dialogue/luna for RPG portraits.
- Preserve identity and use the existing world camera and simulation clock; no separate character demonstration or prerecorded movie.
- The source pack is static vector art, not a skeletal rig. Do not describe it as motion matching. Build animation from layers or authored keyframes separately. Portrait panels retain their backgrounds.
- Render SVGs at appropriate display resolution or tessellate paths and cache geometry; avoid a fixed low-resolution raster conversion.
- Audit references before removing any old assets. In the inspected main snapshot candidates include app/src/main/assets/sol.bin, luna.bin, reparto.rgba.z, ellen.bin, ellen.rgba.z, onizaki.rgba, tools/paper/ciclos, tools/lowpoly and native/atelier. Some may be shared or used by other features. Keep licenses and attribution.
- Audit the standalone PaperActivity.kt, papel/index.html, papel/escena.js and assets papel/duelo.png and modelos.png; retire only the superseded character scenes. Do not delete avenida.png or city assets indiscriminately: preserve all working world scenery.
- After import, switch real in-world character rendering and dialogue to the official assets, remove old character-only references and unreachable scenes, then remove obsolete resources. Validate Android compilation and in-world exploration, portrait selection, wardrobe, save/load, and camera behavior.
- Do not alter physics, planet/city generation, signing, application ID, shared navigation, or update channels except for a narrowly reviewed character integration point.
- Rebase or merge against the latest main only after the active Codex task has committed. Review the resulting diff and resolve conflicts before merging. No force-push.

## Status
Importer and migration notes only. Asset bytes have not been committed; no legacy resource has been removed and no APK has been built.
