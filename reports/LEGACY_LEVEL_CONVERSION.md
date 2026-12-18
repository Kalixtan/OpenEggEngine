# Legacy rectangle level conversion

Twenty-five supplied levels were converted to separate compressed JSON copies. Fourteen passed brief OpenEgg play and editor load checks and were added to the local user level list. Existing entries were preserved; a backup of the previous TOC was kept locally. These checks are not full playthroughs.

The conversion uses the rectangle ground script’s point-to-width/height and rotation-field conversion. A sampled original and converted `rich_craig` frame was identical in OpenEgg. The imported levels have thumbnails, but no pre-recorded `.jef` menu-audio previews were available.

For the separate `Imported: 2s` level, the imported data matched the parsed original (458 entities, no rectangle conversion). Its sampled original and imported play-mode frames also matched in OpenEgg. This does not verify its whole playthrough or establish how it should look in retail.

## Imported

- burgermanTests
- colin_craig
- desertWaterTest
- editplay002
- editplay003
- editplay004
- editplay005
- editplay006
- editplay007
- rich_craig
- sh-guitartest
- square_running
- the_movers
- tutorial

## Not imported

- editplay001 — missing Platformer/EntityPacks/FoliageFluffy.gm
- everything — missing Platformer/EntityPacks/Scribbles/Windmill.gm
- gamescom_master_8 — missing Platformer/EntityPacks/PlanetStem.gm
- goombatest2 — missing Platformer/EntityPacks/GoombaCritterBass.gm
- indahouse — missing Platformer/EntityPacks/FoliageFluffy.gm
- indahouse-shawhan-pass1 — missing Platformer/EntityPacks/FoliageFluffy.gm
- market1-7 — missing Platformer/EntityPacks/Speaker.gm
- moverMerged_laserD — missing Platformer/EntityPacks/Eye.gm
- sewerRat — missing Platformer/EntityPacks/Buttons/ToggleButton.gm
- testTube — missing Platformer/EntityPacks/Buttons/ToggleButton.gm
- the_bloods_and_the_drips — missing Platformer/EntityPacks/GoombaSquare.gm

Run `tools/convert_legacy_levels.py --help` for the converter. Source game data and local save files are not included.
