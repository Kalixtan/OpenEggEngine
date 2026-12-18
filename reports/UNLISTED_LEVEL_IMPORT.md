# Additional level checks

Candidates come from level files not found in the active record list or literal script references, plus numbered compressed snapshots. This is a conservative search: dynamically constructed references may be missed. Previously imported levels were excluded.

JSON and XML, plain and zlib-compressed, were checked; numbered snapshots were converted to regular compressed JSON. Associated script files are not standalone serialized levels. Checks use OpenEgg with the supplied retail archives, in isolated headless play and editor sessions. Passing checks cover initial loading and a short run, not a complete playthrough.

Completed checks: 142/142.

| Level | Play | Editor | In user list |
| --- | --- | --- | --- |
| 2s | PASS | PASS | yes |
| Trophy_ListenAndMakeABeat_chords1 | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_chords2_ascending | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_melody | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_melody1 | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_melody2_ascending | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_melody3_descendAndAscend | LOAD NOT CONFIRMED | PASS | no |
| Trophy_ListenAndMakeABeat_test | LOAD NOT CONFIRMED | PASS | no |
| Trophy_beckThePeople_getNote | PASS | PASS | yes |
| Trophy_beckThePeople_getNote2 | PASS | PASS | yes |
| Trophy_beckThePeople_getNote3_singleMC | PASS | PASS | yes |
| Trophy_colinIce_getNote2 | PASS | PASS | yes |
| Trophy_colinUnderwater_getNote | PASS | PASS | yes |
| Trophy_craig2_bounceAll | PASS | PASS | yes |
| Trophy_craig2_bounce_for_a_time | PASS | PASS | yes |
| Trophy_pixeljam1_FastOrbit | PASS | PASS | yes |
| Trophy_pixeljam2_beatUsingUFO | PASS | PASS | yes |
| Trophy_pixeljam2_getNote_invaders | PASS | PASS | yes |
| Trophy_pixeljam3_getNote_old | PASS | PASS | yes |
| Trophy_pixeljam3_test | PASS | PASS | yes |
| Trophy_vic2_infiniteSlimes | PASS | PASS | yes |
| Trophy_vic2_limitJumps | PASS | PASS | yes |
| Trophy_vic3_limitJumps | PASS | PASS | yes |
| Trophy_vic4_getNote | PASS | PASS | yes |
| Trophy_vic4_getNote3 | PASS | PASS | yes |
| Trophy_vic4_getNote_easier | PASS | PASS | yes |
| beckTest | PASS | PASS | yes |
| campaignTutorialDanWIP | PASS | PASS | yes |
| campaignTutorial_edit | PASS | PASS | yes |
| carDLC_funtimes | PASS | PASS | yes |
| colinFactory-sh | PASS | PASS | yes |
| colinIce-sh-test | PASS | PASS | yes |
| colinIceTest | PASS | PASS | yes |
| colinUnderwater-sh | PASS | PASS | yes |
| craig2_craig | PASS | PASS | yes |
| craig3_style | PASS | PASS | yes |
| craig3june1 | PASS | PASS | yes |
| craig4_old | PASS | PASS | yes |
| craig4_old2 | PASS | PASS | yes |
| deadmau5Test | PASS | PASS | yes |
| deadmau5_notetest | PASS | PASS | yes |
| demo | PASS | TIMEOUT | no |
| demo-sh | PASS | PASS | yes |
| editPlayScreen | PASS | PASS | yes |
| hotwheels | PASS | PASS | yes |
| mrwTest01 | PASS | PASS | yes |
| mrwTest02 | PASS | PASS | yes |
| mrwTest03 | PASS | PASS | yes |
| pixeljam3BACKUP28_04_12 | PASS | PASS | yes |
| spiderTest | PASS | PASS | yes |
| temp/carDLC_easy | PENDING | PENDING | no |
| temp/carDLC_for_playtest | PENDING | PENDING | no |
| temp/carDLC_funtimes_just_music | PENDING | PENDING | no |
| touchPeopleTest | PASS | LOAD NOT CONFIRMED | no |
| trophy_colinDesert_getNote_broken | PASS | PASS | yes |
| trophy_colinIce_getNote | PASS | PASS | yes |
| trophy_colinUFO_getNote | PASS | PASS | yes |
| trophy_colinUFO_getNote2 | PASS | PASS | yes |
| trophy_colinUnderwater_getNote_busted | PASS | PASS | yes |
| vic1_ver2_sh | PASS | PASS | yes |
| vic5_ideas | PASS | PASS | yes |
| campaignTutorial__snapshot_100 | PASS | PASS | yes |
| demo-sh__snapshot_1599 | PASS | PASS | yes |
| demo-sh__snapshot_1600 | PASS | PASS | yes |
| demo-sh__snapshot_1601 | PASS | TIMEOUT | no |
| demo-sh__snapshot_1602 | PASS | PASS | yes |
| demo-sh__snapshot_1603 | PASS | TIMEOUT | no |
| demo-sh__snapshot_1604 | PASS | TIMEOUT | no |
| indahouse-shawhan-pass1__snapshot_111 | LOAD NOT CONFIRMED | LOAD NOT CONFIRMED | no |
| touchPeopleTest__snapshot_52 | DIAGNOSTIC | DIAGNOSTIC | no |
| touchPeopleTest__snapshot_53 | DIAGNOSTIC | DIAGNOSTIC | no |

## Excluded before conversion

- Trophy_colinUFO_getNote3: baseline did not pass
- Trophy_vic4_getNote2: baseline did not pass
- Trophy_vic4_getNote_runAround: baseline did not pass
- burgermanTests: already imported
- colin_craig: already imported
- demoNoSineTrees: baseline did not pass
- desertWaterTest: already imported
- editplay001: baseline did not pass
- editplay002: already imported
- editplay003: already imported
- editplay004: already imported
- editplay005: already imported
- editplay006: already imported
- editplay007: already imported
- everything: baseline did not pass
- gamescom_master_8: baseline did not pass
- goombatest2: baseline did not pass
- indahouse: baseline did not pass
- indahouse-shawhan-pass1: baseline did not pass
- market1-7: baseline did not pass
- moverMerged_laserD: baseline did not pass
- rich_craig: already imported
- sewerRat: baseline did not pass
- sh-guitartest: already imported
- square_running: already imported
- temp/strums.1: baseline did not pass
- testTube: baseline did not pass
- the_bloods_and_the_drips: baseline did not pass
- the_movers: already imported
- tutorial: already imported
- vic5: baseline did not pass

Existing thumbnails are copied where available. Imported levels do not include audio-preview files. Originals are unchanged, and the user level list is backed up before each import.
