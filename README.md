# Magical Counter (Geode SDK v6.1.0)

Full-featured Geometry Dash mod built for **Geode SDK v6.1.0** with all features unlocked out of the box and GitHub Actions CI enabled.

## Features
- **Record & Import**: Record inputs in real time at configurable TPS (`10` – `100000`) or open/import macro JSON files directly.
- **Analyze**: Compute hold frames, gaps, CBF timing offsets, and move-linked click metrics using customizable **Scan** (`Classic`, `Strict`, `Loose`) and **Analysis** (`Balanced`, `Precision`, `Fast`) modes.
- **Watch**: Replay recorded/imported macros with live on-screen frame counters and circular click markers.
- **Edit Clicks**: Add, shift, toggle press/release, or remove individual click events.
- **Counts**: Automatic frame-interval distribution (`1`, `2`, `3`, `4`, `5-6`, `7-8`, `9-12`, `13+`), plus **Count with moves**, **CBF measurement**, and **Subframe testing**.
- **HUD / Macro / Settings Tabs**: Dedicated 3-tab popup interface.

## Settings (`mod.json`)
- `fps`: Recording TPS (10 – 100000, default `240`).
- `legacy-count-fps`: Virtual tick vs real TPS counting at 60/120 TPS.
- `gd21-physics`: GD 2.1 bot macro compatibility (`zBot`, `ReplayBot`, `TASBot`).
- `markers`: Display circular markers at click positions.
- `counters`: Display live frame counter on screen.
- `hide-other-labels`: Hide other mod labels while counter display is active.
