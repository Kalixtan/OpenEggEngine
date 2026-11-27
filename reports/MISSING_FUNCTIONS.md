# Missing native binding candidates

This is a scan snapshot. Maintain the current list in [MISSING_FUNCTIONS.md](../MISSING_FUNCTIONS.md).

Compared retail symbol names with quoted names in `src` and calls in the locally available game scripts. This is a search inventory, not proof of a missing binding: aliases, macro registration, inherited methods and script loading can produce false positives. A script definition does not prove it replaces retail native behavior. Trace registration and behavior before changes.

143 candidate names. Script calls may occur in block comments or unreachable code. The local game-data set may differ from other releases.

The two `Video.getNumCells*` rows below were misclassified: retail registers
them on `Platformer_Main`. They are now implemented and tested; see
[PROCESS.md](PROCESS.md).

| Retail symbol | PS3 wrapper | Script definition found | Script call matches |
| --- | --- | --- | ---: |
| `AIHelper.face` | `0x0009e000` | not found | 0 |
| `AIHelper.facePos` | `0x0009e124` | not found | 0 |
| `AIHelper.faceTarget` | `0x0009e0b0` | not found | 2 |
| `AIHelper.findClosestEntity` | `0x0009e474` | not found | 0 |
| `AIHelper.leadTarget` | `0x0009e198` | not found | 0 |
| `Colour.COLOUR_MakeInterpolatedColour` | `0x000a757c` | not found | 0 |
| `ColourScheme.COLOURSCHEME_CopyColoursToActiveColours` | `0x001d3404` | not found | 1 |
| `ColourScheme.COLOURSCHEME_GetColour` | `0x001d20c4` | not found | 7 |
| `ColourScheme.COLOURSCHEME_SetTexturePaletteAlpha` | `0x001d2ea8` | not found | 0 |
| `ColourScheme.COLOURSCHEME_SetTexturePaletteColour` | `0x001d2e34` | not found | 1 |
| `ColourScheme.COLOURSCHEME_SetTransitionTime` | `0x001d1f80` | not found | 0 |
| `Debug.forAllProcesses` | `0x001af5bc` | not found | 0 |
| `Entity.freeze` | `0x0009a6d8` | partial: body reset and scheduling | 1 |
| `Particle.getLifePercentage` | `0x0009cb90` | not found | 0 |
| `Particle.getMaxTimeToLive` | `0x0009ce08` | not found | 0 |
| `Particle.getTimeToLive` | `0x0009cccc` | not found | 0 |
| `ColourManager.isDoneTransitioning` | `0x0009f094` | not found | 0 |
| `ColourManager.setExponentialTransition` | `0x0009f004` | not found | 0 |
| `ColourManager.setLinearTransition` | `0x0009ef74` | not found | 0 |
| `Particle.setMaxTimeToLive` | `0x0009cd78` | not found | 0 |
| `Particle.setTimeToLive` | `0x0009cc3c` | not found | 0 |
| `EntityBase.ENTITYBASE_GetMixerChannelIDList` | `0x001c5144` | not found | 2 |
| `EntityBase.ENTITYBASE_GetMixerIDList` | `0x001c52c4` | not found | 1 |
| `EntityBase.getStepHeight` | `0x001c5b3c` | not found | 0 |
| `EntityBase.getStepWidth` | `0x001c5adc` | not found | 0 |
| `EntityRegistration.isAnimating` | `0x001d0848` | not found | 0 |
| `EntityRegistration.registerGrounds` | `0x001d04b4` | not found | 0 |
| `EntityRegistration.setIsAnimating` | `0x001d08d4` | not found | 0 |
| `Float.Float` | `0x000e4af0` | string method; retail conversion probes pass | 1 |
| `Game.GAME_GetNoteGotCircleGraphicShader` | `0x001ae2a8` | handle and parameter probes pass; rendering unverified | 0 |
| `Game.GAME_IsEffectOn` | `0x001adfbc` | not found | 4 |
| `Game.GAME_SetIsEffectOn` | `0x001ae070` | not found | 1 |
| `Game.GAME_hack_isPlayerFingers` | `0x001ae68c` | implemented; retail flag probes pass | 2 |
| `Game.GAME_hack_setIsPlayerFingers` | `0x001ae71c` | implemented; retail flag probes pass | 1 |
| `GameMonkeyScript.PS3ReloadAnims` | `0x0006ffd4` | not found | 1 |
| `GameMonkeyScript.check` | `0x0006ffec` | not found | 2 |
| `GameMonkeyScript.clearErrorFileStuff` | `0x0006f510` | not found | 1 |
| `GameMonkeyScript.closeConsole` | `0x00070040` | not found | 0 |
| `GameMonkeyScript.enableGC` | `0x0006f730` | not found | 0 |
| `GameMonkeyScript.format` | `0x000e4110` | not found | 0 |
| `GameMonkeyScript.getChangeID` | `0x0006ff2c` | not found | 4 |
| `GameMonkeyScript.getErrorFileCol` | `0x0006f490` | not found | 1 |
| `GameMonkeyScript.getErrorFileLine` | `0x0006f410` | not found | 1 |
| `GameMonkeyScript.getErrorFilename` | `0x0006f354` | not found | 1 |
| `GameMonkeyScript.getOutput` | `0x0006fd50` | not found | 9 |
| `GameMonkeyScript.globals` | `0x000e3d80` | not found | 10 |
| `GameMonkeyScript.gmVersion` | `0x000e3624` | not found | 0 |
| `GameMonkeyScript.isConsoleOpen` | `0x0007008c` | not found | 0 |
| `GameMonkeyScript.isShouldPauseOnTaskSwitch` | `0x00070290` | not found | 0 |
| `GameMonkeyScript.logText` | `0x0006fcb4` | not found | 0 |
| `GameMonkeyScript.outputToFile` | `0x0006fed0` | not found | 0 |
| `GameMonkeyScript.saveTableToCompressedJsonFile` | `0x0006eeb0` | not found | 0 |
| `GameMonkeyScript.saveTableToJsonFile` | `0x0006dda8` | not found | 0 |
| `GameMonkeyScript.setAlwaysReloadScript` | `0x0006cc08` | not found | 0 |
| `GameMonkeyScript.setShouldPauseOnTaskSwitch` | `0x00070344` | not found | 0 |
| `GameMonkeyScript.sysCollectGarbage` | `0x000e39e0` | not found | 0 |
| `GameMonkeyScript.sysGetDesiredMemoryUsageHard` | `0x000e3adc` | not found | 0 |
| `GameMonkeyScript.sysGetDesiredMemoryUsageSoft` | `0x000e3b3c` | not found | 1 |
| `GameMonkeyScript.sysGetMemoryUsage` | `0x000e3a14` | not found | 0 |
| `GameMonkeyScript.sysGetStatsGCNumFullCollects` | `0x000e3bd8` | not found | 0 |
| `GameMonkeyScript.sysGetStatsGCNumIncCollects` | `0x000e3c38` | not found | 0 |
| `GameMonkeyScript.sysGetStatsGCNumWarnings` | `0x000e3c98` | not found | 0 |
| `GameMonkeyScript.sysIsGCRunning` | `0x000e3cf8` | not found | 0 |
| `GameMonkeyScript.sysSetDesiredMemoryUsageAuto` | `0x000e3b9c` | not found | 0 |
| `GameMonkeyScript.sysSetDesiredMemoryUsageHard` | `0x000e3a7c` | not found | 0 |
| `GameMonkeyScript.sysSetDesiredMemoryUsageSoft` | `0x000e3aac` | not found | 2 |
| `GameMonkeyScript.sysTime` | `0x000e3de0` | not found | 0 |
| `GameMonkeyScript.tableClear` | `0x000e3f68` | not found | 0 |
| `GameMonkeyScript.tableCount` | `0x000e3e40` | not found | 949 |
| `GameMonkeyScript.tableDuplicate` | `0x000e3ebc` | not found | 9 |
| `GameMonkeyScript.traceInfo` | `0x0006f774` | not found | 0 |
| `GameMonkeyScript.typeName` | `0x000e3740` | not found | 44 |
| `Input.setLightBar` | `0x00074580` | bound; device behavior unverified | 0 |
| `Input.setMousePos` | `0x000732e4` | bound; device behavior unverified | 0 |
| `Input.translateString` | `0x00072560` | bound; not registered by tested PS3 build | 0 |
| `MathUtil.MATHUTIL_ConvertAngleToTWOPIDomain` | `0x000a52b8` | not found | 0 |
| `MathUtil.MATHUTIL_GetAngleDeg` | `0x000a3d50` | not found | 0 |
| `MathUtil.MATHUTIL_GetAngleDeg360` | `0x000a3e24` | not found | 0 |
| `MathUtil.MATHUTIL_GetContouredPercentage` | `0x000a4ae8` | not found | 0 |
| `MathUtil.MATHUTIL_GetDegreesBetween` | `0x000a42dc` | not found | 0 |
| `MathUtil.MATHUTIL_GetDigitValue` | `0x000a4e3c` | not found | 0 |
| `MathUtil.MATHUTIL_GetNumDigits` | `0x000a4d68` | not found | 0 |
| `MathUtil.MATHUTIL_GetValueInRange` | `0x000a3c0c` | not found | 0 |
| `MathUtil.MATHUTIL_IsAngleBetween` | `0x000a5168` | not found | 0 |
| `MathUtil.MATHUTIL_RADTODEG` | `0x000a3930` | not found | 0 |
| `MusicTheory.getCurrentTransposeIndex` | `0x001a44fc` | yes | 0 |
| `MusicTheory.getModeIndex` | `0x001a4f04` | not found | 2 |
| `MusicTheory.getNoteIndexWithPositionAndOffset` | `0x001a5048` | yes | 1 |
| `MusicTheory.getNumNotesPerOctave` | `0x001a4ab4` | yes | 1 |
| `MusicTheory.getRootNote` | `0x001a4f84` | not found | 1 |
| `MusicTheory.getTransposeBottom` | `0x001a47c0` | yes | 1 |
| `MusicTheory.getTransposeIndex` | `0x001a45a8` | yes | 0 |
| `MusicTheory.getTransposeTop` | `0x001a4910` | yes | 0 |
| `MusicTheory.setModeIndex` | `0x001a4e90` | not found | 2 |
| `Physics.getEntitiesJoinedToMe` | `0x000958ec` | not found | 0 |
| `Physics.getNearestCollidingEntity` | `0x0008bf04` | not found | 0 |
| `PhysicsBody.getBodyBBox` | `0x00092fe4` | not found | 0 |
| `PhysicsBody.getBodyIndex` | `0x00093408` | not found | 0 |
| `Random.RANDOM_GetRandomSign` | `0x000a3618` | not found | 0 |
| `Random.getNext` | `0x00064918` | not found | 0 |
| `Random.getNextGaussian` | `0x00064a6c` | not found | 0 |
| `Random.getNextInt` | `0x00064b8c` | not found | 0 |
| `Random.getOriginalSeed` | `0x0006486c` | not found | 0 |
| `RealPoint.REALPOINT_MakeRandomDir` | `0x00064ce8` | not found | 0 |
| `RealPoint.divideEquals` | `0x0006510c` | not found | 0 |
| `RealPoint.getRef` | `0x00065e00` | not found | 0 |
| `RealPoint.minusEquals` | `0x000650a0` | not found | 0 |
| `RealPoint.plusEquals` | `0x00065068` | not found | 0 |
| `RealPoint.timesEquals` | `0x000650d8` | yes | 2 |
| `SHADER.getFragmentShaderParamIndex` | `0x0006b588` | not found | 0 |
| `SaveData.SAVEDATA_addTicketReq` | `0x000ae028` | not found | 0 |
| `String.AppendPath` | `0x000efb68` | not found | 0 |
| `String.Compare` | `0x000ef340` | not found | 0 |
| `String.CompareNoCase` | `0x000ef440` | not found | 0 |
| `String.Find` | `0x000f01e0` | not found | 0 |
| `String.GetAt` | `0x000f07c4` | not found | 4 |
| `String.GetExtension` | `0x000f1068` | not found | 0 |
| `String.GetFilename` | `0x000f0f80` | not found | 0 |
| `String.GetFilenameNoExt` | `0x000f0df4` | not found | 0 |
| `String.GetPath` | `0x000f1450` | not found | 0 |
| `String.Lower` | `0x000ef540` | not found | 0 |
| `String.ReplaceCharsInSet` | `0x000efe24` | not found | 0 |
| `String.Reverse` | `0x000f0400` | not found | 0 |
| `String.ReverseFind` | `0x000f056c` | not found | 0 |
| `String.Right` | `0x000eed64` | not found | 0 |
| `String.RightAt` | `0x000eeecc` | not found | 0 |
| `String.SetAt` | `0x000f087c` | not found | 0 |
| `String.SetExtension` | `0x000f1200` | not found | 0 |
| `String.SpanExcluding` | `0x000ef9d4` | not found | 0 |
| `String.SpanIncluding` | `0x000ef840` | not found | 0 |
| `String.String` | `0x000e4910` | not found | 0 |
| `String.TrimLeft` | `0x000f0a2c` | not found | 0 |
| `String.TrimRight` | `0x000f0be8` | not found | 0 |
| `String.Upper` | `0x000ef6c0` | not found | 0 |
| `Video.getNumCellsX` | `0x0019f368` | yes | 9 |
| `Video.getNumCellsY` | `0x0019f3e8` | yes | 9 |
| `VideoHelper.VIDEOHELPER_DrawLine` | `0x001b3f88` | partial | 29 |
| `VideoHelper.VIDEOHELPER_DrawPolygon` | `0x001b62c0` | partial | 0 |
| `VideoHelper.VIDEOHELPER_DrawThickRect` | `0x001b5450` | partial | 7 |
| `VideoHelper.VIDEOHELPER_DrawThickRectCentered` | `0x001b5860` | partial | 0 |

`Entity.isCanCollideWith` is implemented; six collision-filter scenarios matched retail. The particle lifetime and colour-manager transition entries were previously labelled as Entity methods; their PS3 registration tables identify their actual types.

`Entity.forceDraw` invokes the entity draw callback. Consecutive calls and an invisible entity matched PS3 callback counts. A two-shape nested draw-list scene renders on both engines, with edge differences documented in [DRAWLIST.md](DRAWLIST.md); broader coverage remains.

`Entity.freeze` clears body motion, suspends entity updates and owned animations, and retains the enabled flag. Calling `setIsEnabled(1)` resumes updates and animations. Immediate, multi-frame and animation probes match retail. Other associated objects and manager interactions need further coverage, so the function stays on the missing list. The available scripts call it from the editor movement-sync path while moving or copying entities. No direct script calls to `forceDraw` or `isCanCollideWith` were found in the available game data.

The PS3 safe-area helper calls an immediate return and is now bound. The line, polygon and thick-rectangle helpers have native implementations; the tested return values and vertex counts match retail. They remain partial: a textured unequal-depth line now preserves vertex depth and shows the same half-line occlusion as retail, but its line width and sampled colours differ. Polygon and thick-rectangle cached overflow report the retail error and preserve the exposed vertex count, but the out-of-bounds draw result is not reproduced. The visual comparisons in [DRAWLIST.md](DRAWLIST.md) show differences.

A separate retail probe covers 12 existing shape helpers and nine cached forms. Filled-circle and filled-donut cached calls returned a shape locally but null on retail; both now return null and preserve the cached primitive. Quality 0 and 1 counts also match the tested retail cases. These probes check return values and counts, not complete geometry parity.
