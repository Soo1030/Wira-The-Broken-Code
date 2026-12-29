# Wira project instructions

- The active project is this directory's `Wira.uproject`. It targets Unreal Engine 5.7; the installed editor and latest local Unreal log identify as 5.7.4.
- Read `Docs/WIRA_PROJECT_STATUS.md`, `Docs/WIRA_BUGS.md`, and `Docs/WIRA_NEXT_TASKS.md` at the start of a work session, then verify them against the current source, config, maps, and logs.
- Preserve the current C++ and serialized project work. Before changing an existing source or config file, make a timestamped copy under `WiraPatchBackups/`.
- Treat `Wira_Hints_07/`, earlier patch directories, and `WiraPatchBackups/` as reference/history. Do not install or overwrite them wholesale.
- Never edit `.uasset` or `.umap` bytes directly. Use Unreal Editor, Unreal Python, Editor Utility tools, or supported Unreal APIs for asset and map changes.
- Do not rerun legacy map setup/content-copy tools until their target map and replacement behavior have been inspected. In particular, `Tools/clean_maps.py` can replace gameplay actors in a map.
- Prefer fixes to the existing C++ systems. Keep PC gameplay ahead of VR work and update all `Docs/WIRA_*.md` records after each development session.
- Report static inspection, independent logic tests, Unreal compilation, Unreal Editor Play testing, and packaged-build testing as separate results. Never claim a check passed unless it ran successfully.
