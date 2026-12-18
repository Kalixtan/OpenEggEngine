# Level data audit

Files scanned: 237. Files with review findings: 38. Files with point-defined triangle ground: 99.
Parse/compression errors: 0. Explicit date fields inspected: 0; old explicit dates: 0 files.
Explicit dates before 2012-01-01 are flagged. The level `version` field is a save revision counter, not assumed to be a date.
XML fragments are accepted. Numbered `.z_N` snapshots are checked too; normal level loading does not select those filenames. Both entity arrays are checked independently; the game prefers `entitiesB` when present. Counts sum both arrays and may count the same object twice. Rectangle point, bounds and old rotation fields are converted by the current rectangle-ground code; normal point-defined triangles are also supported. The old XML writer can duplicate `customSequence`, so that is listed separately. Unknown keys are absent from a broad static scan of script assignments and may still be created dynamically or preserved by the writer; they are review candidates, not proof of invalidity. Missing references mean no matching factory or script was found in the supplied data; dynamic and native registrations are not ruled out. Each file variant is checked separately.

## Object reference not found (15 files)

- **demoNoSineTrees.xml.z** — Platformer_EntityPacks_DSGround [entities] (12), Platformer_EntityPacks_FoliageFluffy [entities] (7), Platformer_EntityPacks_PlanetStem [entities] (15)
- **editplay001.xml.z** — Platformer_EntityPacks_FoliageFluffy [entities] (5), Platformer_EntityPacks_SineTree [entities] (5)
- **everything.xml.z** — Platformer_EntityPacks_BouncyBombSpawner [entities] (1), Platformer_EntityPacks_FluffFlower [entities] (1), Platformer_EntityPacks_GiantGoombaCritter [entities] (1), Platformer_EntityPacks_GoombaSquare [entities] (1), Platformer_EntityPacks_HillsTexturalHack [entities] (1), Platformer_EntityPacks_LineTree [entities] (1), Platformer_EntityPacks_RotatingRect [entities] (1), Platformer_EntityPacks_Scribbles_Windmill [entities] (1), Platformer_EntityPacks_SineTree [entities] (1), Platformer_EntityPacks_SpeedJuice [entities] (1), SchemeMockUp_AnimTestEntityA [entities] (1), SchemeMockUp_AnimTestEntityB [entities] (1), SchemeMockUp_AnimTestEntityC [entities] (1), SchemeMockUp_AnimTestEntityF [entities] (1), SchemeMockUp_AnimTestEntityG [entities] (1)
- **gamescom_master_8.xml.z** — Platformer_EntityPacks_DSGround [entities] (12), Platformer_EntityPacks_FoliageFluffy [entities] (11), Platformer_EntityPacks_PlanetStem [entities] (16), Platformer_EntityPacks_SineTree [entities] (23)
- **goombatest2.xml.z** — Platformer_EntityPacks_GoombaCritterBass [entities] (1), Platformer_EntityPacks_GoombaCritterDrum [entities] (3), Platformer_EntityPacks_GoombaSquare [entities] (2), Platformer_EntityPacks_UnmuteBulletSpawner [entities] (11)
- **indahouse-shawhan-pass1.xml.z** — Platformer_EntityPacks_FoliageFluffy [entities] (2)
- **indahouse-shawhan-pass1.xml.z_111** — Platformer_EntityPacks_FoliageFluffy [entities] (2)
- **indahouse.xml.z** — Platformer_EntityPacks_FoliageFluffy [entities] (2)
- **market1-7.xml.z** — Platformer_EntityPacks_Bricks [entities] (1), Platformer_EntityPacks_GiantGoombaCritter [entities] (2), Platformer_EntityPacks_GoombaSquare [entities] (5), Platformer_EntityPacks_HillsTexturalHack [entities] (4), Platformer_EntityPacks_LineTree [entities] (3), Platformer_EntityPacks_RotatingRect [entities] (1), Platformer_EntityPacks_Scribbles_Windmill [entities] (1), Platformer_EntityPacks_SineTree [entities] (8), Platformer_EntityPacks_Speaker [entities] (2), Platformer_EntityPacks_StevieRotatingRect [entities] (2)
- **moverMerged_laserD.xml.z** — Platformer_EntityPacks_Eye [entities] (1), Platformer_EntityPacks_GoombaSquare [entities] (1)
- **sewerRat.xml.z** — Platformer_EntityPacks_Buttons_ToggleButton [entities] (7)
- **temp/strums.1.xml** — Platformer_EntityPacks_DirectionalThingSelector [entities] (34), Platformer_EntityPacks_Experimental_Lava [entities] (17), Platformer_EntityPacks_Experimental_NewChain [entities] (1), Platformer_EntityPacks_Ground [entities] (1), Platformer_EntityPacks_Kicker [entities] (12), Platformer_EntityPacks_Scribbles_StillGround [entities] (31), Platformer_EntityPacks_TripleLaserThing [entities] (2), Platformer_EntityPacks_VerticalMover [entities] (1), Platformer_EntityPacks_VerticalMovingPlatform [entities] (15)
- **testTube.xml.z** — Platformer_EntityPacks_Buttons_ToggleButton [entities] (3), Platformer_EntityPacks_DSGround2 [entities] (1), Platformer_EntityPacks_DSGround3 [entities] (1)
- **the_bloods_and_the_drips.xml.z** — Platformer_EntityPacks_GoombaSquare [entities] (1)
- **vic5.xml.z** — Platformer_EntityPacks_SineTree [entities] (1)

## Duplicate entity IDs in selected collection (4 files)

- **Trophy_colinUFO_getNote3.json.z** — entities: 9686 (2), entities: 9739 (2), entities: 9779 (2), entities: 9903 (2), entities: 11411 (2), entities: 11916 (2)
- **Trophy_vic4_getNote2.json.z** — entities: 10323 (2)
- **Trophy_vic4_getNote_runAround.json.z** — entities: 10323 (2)
- **temp/strums.1.xml** — entities: 30 (2), entities: 62 (2)

## Keys not found in script writes (review) (34 files)

- **Trophy_colinUFO_getNote3.json.z** — entities[].tut (1)
- **Trophy_colinUnderwater_getNote.json.z** — entities[].tut (1)
- **burgermanTests.xml.z** — defaultVibeID (1)
- **colin_craig.xml.z** — defaultVibeID (1)
- **desertWaterTest.xml.z** — defaultVibeID (1)
- **editplay001.xml.z** — defaultVibeID (1)
- **editplay002.xml.z** — defaultVibeID (1)
- **editplay003.xml.z** — defaultVibeID (1)
- **editplay004.xml.z** — defaultVibeID (1)
- **editplay005.xml.z** — defaultVibeID (1)
- **editplay006.xml.z** — defaultVibeID (1)
- **editplay007.xml.z** — defaultVibeID (1)
- **everything.xml.z** — defaultVibeID (1)
- **gamescom_master_8.xml.z** — defaultVibeID (1), entities[].numAttachments (14)
- **goombatest2.xml.z** — defaultVibeID (1)
- **indahouse-shawhan-pass1.xml.z** — defaultVibeID (1)
- **indahouse-shawhan-pass1.xml.z_111** — defaultVibeID (1)
- **indahouse.xml.z** — defaultVibeID (1)
- **market1-7.xml.z** — defaultVibeID (1), entities[].bodySize (5), entities[].numGroups (2), entities[].onPlaceStep (297), entities[].windmillSize (1)
- **moverMerged_laserD.xml.z** — defaultVibeID (1)
- **rich_craig.xml.z** — defaultVibeID (1)
- **sewerRat.xml.z** — defaultVibeID (1)
- **sh-guitartest.xml.z** — defaultVibeID (1)
- **square_running.xml.z** — defaultVibeID (1)
- **temp/strums.1.xml** — colourFile (1), entities[].customPieces (1), entities[].isGroundPiece (11), entities[].onPlaceStep (102), entities[].valueA (31), entities[].valueB (31), entities[].valueC (31), entities[].valueD (31), guidelines (1), lastEditAuthor (1)
- **testTube.xml.z** — defaultVibeID (1)
- **the_bloods_and_the_drips.xml.z** — defaultVibeID (1)
- **the_movers.xml.z** — defaultVibeID (1)
- **touchPeopleTest.xml.z_52** — defaultVibeID (1)
- **touchPeopleTest.xml.z_53** — defaultVibeID (1)
- **trophy_colinUFO_getNote.json.z** — entities[].tut (1)
- **trophy_colinUFO_getNote2.json.z** — entities[].tut (1)
- **trophy_colinUnderwater_getNote_busted.json.z** — entities[].tut (1)
- **tutorial.xml.z** — defaultVibeID (1)

## Repeated customSequence in XML (legacy writer) (34 files)

- **beckThePeople.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinDesert.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinFactory-sh.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinFactory.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinIce.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinIceTest.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinUFO.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinUnderwater-sh.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **colinUnderwater.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **craig1.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **craig2.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **craig3.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **craig4.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1599** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1600** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1601** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1602** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1603** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo-sh.xml.z_1604** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demo.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **demoNoSineTrees.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **gamescom_master_8.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **hotwheels.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **pixeljam2.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **pixeljam3.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **pixeljam4.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **testTube.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic2.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic3.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic3c.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic4_master.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic5.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review
- **vic5_ideas.xml.z** — The old XML writer can append this field after copying configureData; loader behavior needs review

## Rectangle ground with older geometry (conversion supported) (28 files)

- **burgermanTests.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (12)
- **colin_craig.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (74)
- **desertWaterTest.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (37)
- **editplay001.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (18)
- **editplay002.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (72)
- **editplay003.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (26)
- **editplay004.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (30)
- **editplay005.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (12)
- **editplay006.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (45)
- **editplay007.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (1)
- **everything.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (1)
- **gamescom_master_8.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (2488)
- **goombatest2.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (17)
- **indahouse-shawhan-pass1.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (238)
- **indahouse-shawhan-pass1.xml.z_111** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (238)
- **indahouse.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (236)
- **market1-7.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (123)
- **moverMerged_laserD.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (198)
- **rich_craig.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (57)
- **sewerRat.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (388)
- **sh-guitartest.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (12)
- **square_running.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (321)
- **testTube.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (422)
- **the_bloods_and_the_drips.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (424)
- **the_movers.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (9)
- **touchPeopleTest.xml.z_52** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (1)
- **touchPeopleTest.xml.z_53** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (1)
- **tutorial.xml.z** — ax, ay, bx, by, cx, cy, dx, dy, rotationx, rotationy (1)

## Point-defined triangle ground (supported) (99 files)

- **2s.xml.z** — 130 entries; current TriangleGround uses point fields
- **Trophy_beckCities_getNote.json.z** — 21 entries; current TriangleGround uses point fields
- **Trophy_beckThePeople_getNote.json.z** — 40 entries; current TriangleGround uses point fields
- **Trophy_beckThePeople_getNote2.json.z** — 29 entries; current TriangleGround uses point fields
- **Trophy_beckThePeople_getNote3.json.z** — 7 entries; current TriangleGround uses point fields
- **Trophy_beckThePeople_getNote3_singleMC.json.z** — 107 entries; current TriangleGround uses point fields
- **Trophy_colinDesert_getNote.json.z** — 125 entries; current TriangleGround uses point fields
- **Trophy_colinDesert_getNote2.json.z** — 199 entries; current TriangleGround uses point fields
- **Trophy_colinFactory_with_bomb.json.z** — 117 entries; current TriangleGround uses point fields
- **Trophy_colinIce_getNote2.json.z** — 128 entries; current TriangleGround uses point fields
- **Trophy_colinUFO_getNote3.json.z** — 21 entries; current TriangleGround uses point fields
- **Trophy_colinUFO_getNote4.json.z** — 21 entries; current TriangleGround uses point fields
- **Trophy_colinUnderwater_getNote.json.z** — 89 entries; current TriangleGround uses point fields
- **Trophy_colinUnderwater_getNote2.json.z** — 190 entries; current TriangleGround uses point fields
- **Trophy_craig2_bounceAll.json.z** — 11 entries; current TriangleGround uses point fields
- **Trophy_craig4_getNote2.json.z** — 1 entries; current TriangleGround uses point fields
- **Trophy_pixeljam1_FastOrbit.json.z** — 87 entries; current TriangleGround uses point fields
- **Trophy_pixeljam2_beatUsingUFO.json.z** — 3 entries; current TriangleGround uses point fields
- **Trophy_pixeljam4_getNote.json.z** — 45 entries; current TriangleGround uses point fields
- **Trophy_vic2_infiniteSlimes.json.z** — 3 entries; current TriangleGround uses point fields
- **Trophy_vic2_limitJumps.json.z** — 771 entries; current TriangleGround uses point fields
- **Trophy_vic3_getNote.json.z** — 163 entries; current TriangleGround uses point fields
- **Trophy_vic3_limitJumps.json.z** — 1009 entries; current TriangleGround uses point fields
- **beckCities.json.z** — 1152 entries; current TriangleGround uses point fields
- **beckCities.xml.z** — 26 entries; current TriangleGround uses point fields
- **beckSpiralStaircase.json.z** — 3 entries; current TriangleGround uses point fields
- **beckSpiralStaircase.xml.z** — 6 entries; current TriangleGround uses point fields
- **beckThePeople.json.z** — 84 entries; current TriangleGround uses point fields
- **beckThePeople.xml.z** — 1001 entries; current TriangleGround uses point fields
- **campaignTutorial.json.z** — 8 entries; current TriangleGround uses point fields
- **campaignTutorial.xml.z** — 34 entries; current TriangleGround uses point fields
- **campaignTutorial.xml.z_100** — 57 entries; current TriangleGround uses point fields
- **campaignTutorialDanWIP.xml.z** — 34 entries; current TriangleGround uses point fields
- **campaignTutorial_edit.json.z** — 7 entries; current TriangleGround uses point fields
- **carDLC.json.z** — 1669 entries; current TriangleGround uses point fields
- **carDLC_funtimes.json.z** — 7 entries; current TriangleGround uses point fields
- **carDLC_metal.json.z** — 2419 entries; current TriangleGround uses point fields
- **carTutorial.json.z** — 27 entries; current TriangleGround uses point fields
- **colinDesert.json.z** — 1218 entries; current TriangleGround uses point fields
- **colinDesert.xml.z** — 692 entries; current TriangleGround uses point fields
- **colinFactory-sh.xml.z** — 19 entries; current TriangleGround uses point fields
- **colinFactory.json.z** — 739 entries; current TriangleGround uses point fields
- **colinIce-sh-test.json.z** — 611 entries; current TriangleGround uses point fields
- **colinIce.json.z** — 1494 entries; current TriangleGround uses point fields
- **colinIce.xml.z** — 621 entries; current TriangleGround uses point fields
- **colinUFO.json.z** — 1005 entries; current TriangleGround uses point fields
- **colinUnderwater-sh.xml.z** — 1515 entries; current TriangleGround uses point fields
- **colinUnderwater.json.z** — 1908 entries; current TriangleGround uses point fields
- **colinUnderwater.xml.z** — 1587 entries; current TriangleGround uses point fields
- **craig1.json.z** — 9 entries; current TriangleGround uses point fields
- **craig1.xml.z** — 5 entries; current TriangleGround uses point fields
- **craig2.json.z** — 2 entries; current TriangleGround uses point fields
- **craig2.xml.z** — 24 entries; current TriangleGround uses point fields
- **craig2_craig.json.z** — 22 entries; current TriangleGround uses point fields
- **craig3.json.z** — 6 entries; current TriangleGround uses point fields
- **craig3.xml.z** — 1 entries; current TriangleGround uses point fields
- **craig3_style.json.z** — 12 entries; current TriangleGround uses point fields
- **craig3june1.json.z** — 3 entries; current TriangleGround uses point fields
- **craig4.json.z** — 94 entries; current TriangleGround uses point fields
- **craig4.xml.z** — 98 entries; current TriangleGround uses point fields
- **craig4_old.json.z** — 152 entries; current TriangleGround uses point fields
- **craig4_old2.json.z** — 161 entries; current TriangleGround uses point fields
- **demo-sh.xml.z** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1599** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1600** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1601** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1602** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1603** — 112 entries; current TriangleGround uses point fields
- **demo-sh.xml.z_1604** — 112 entries; current TriangleGround uses point fields
- **demo.xml.z** — 107 entries; current TriangleGround uses point fields
- **demoNoSineTrees.xml.z** — 112 entries; current TriangleGround uses point fields
- **hotwheels.xml.z** — 48 entries; current TriangleGround uses point fields
- **mrwTest01.json.z** — 2 entries; current TriangleGround uses point fields
- **mrwTest02.json.z** — 1005 entries; current TriangleGround uses point fields
- **mrwTest03.json.z** — 1005 entries; current TriangleGround uses point fields
- **pixeljam1.json.z** — 92 entries; current TriangleGround uses point fields
- **pixeljam1.xml.z** — 4 entries; current TriangleGround uses point fields
- **pixeljam2.json.z** — 3 entries; current TriangleGround uses point fields
- **pixeljam3.json.z** — 31 entries; current TriangleGround uses point fields
- **pixeljam4.json.z** — 415 entries; current TriangleGround uses point fields
- **pixeljam4.xml.z** — 24 entries; current TriangleGround uses point fields
- **temp/carDLC_easy.json.z** — 129 entries; current TriangleGround uses point fields
- **temp/carDLC_for_playtest.json.z** — 127 entries; current TriangleGround uses point fields
- **temp/carDLC_funtimes_just_music.json.z** — 2 entries; current TriangleGround uses point fields
- **trophy_colinDesert_getNote_broken.json.z** — 420 entries; current TriangleGround uses point fields
- **trophy_colinIce_getNote.json.z** — 181 entries; current TriangleGround uses point fields
- **trophy_colinUFO_getNote.json.z** — 101 entries; current TriangleGround uses point fields
- **trophy_colinUFO_getNote2.json.z** — 129 entries; current TriangleGround uses point fields
- **trophy_colinUnderwater_getNote_busted.json.z** — 160 entries; current TriangleGround uses point fields
- **vic1_ver2.json.z** — 3 entries; current TriangleGround uses point fields
- **vic1_ver2.xml.z** — 2 entries; current TriangleGround uses point fields
- **vic1_ver2_sh.json.z** — 3 entries; current TriangleGround uses point fields
- **vic2.json.z** — 2952 entries; current TriangleGround uses point fields
- **vic2.xml.z** — 759 entries; current TriangleGround uses point fields
- **vic3.json.z** — 762 entries; current TriangleGround uses point fields
- **vic3.xml.z** — 751 entries; current TriangleGround uses point fields
- **vic3c.xml.z** — 78 entries; current TriangleGround uses point fields
- **vic5.xml.z** — 4 entries; current TriangleGround uses point fields
- **vic5_ideas.xml.z** — 4 entries; current TriangleGround uses point fields
