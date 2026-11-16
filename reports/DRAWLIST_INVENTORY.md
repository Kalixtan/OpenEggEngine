# DrawList function inventory

61 registered bindings. Registration does not establish implementation or parity.
The traced PS3 DrawList table contains 57 entries; local-only bindings are identified below.
Unassessed functions have no parity claim. Scores in linked reports cover only captured cases.
Retail probe startup logs contain missing game-script warnings; reaching the capture marker does not establish full game initialization.

| Function | OpenEgg handler | Retail entry | Evidence and open work |
| --- | --- | --- | --- |
| `reset` | `gmf_reset` | `0x0007bd00` | Native reset traced; one recorded-draw discard and its visible control match retail in the interior. Reference and ordering cases remain open. |
| `releaseReference` | `gmf_releaseReference` | `0x0007bd54` | Native reference release traced; one retail nested-list lifetime case matches in the interior. |
| `nop` | `gmf_nop` | `0x0007be30` | Native opcode 0 traced; one retail no-op capture is identical to its control and matches OpenEgg in the interior. |
| `setDebugID` | `gmf_setDebugID` | `0x0007be9c` | Retail entry returns immediately; zero-, one- and two-argument visual probe matches control in the interior. |
| `callDrawList` | `gmf_callDrawList` | `0x00080788` | Native buffer retention traced; one retail release-and-replay visual case matches in the interior. |
| `drawStaticSurface` | `gmf_drawStaticSurface` | `0x000801cc` | Retail visual cases; shared depth and sample layout remain incomplete. |
| `drawShape` | `DC_gmf_drawShape` | `0x0007bfe0` | Retail screenshot and bulk smoke cases; untested geometry remains. |
| `setVertexShaderParam` | `gmf_setVertexShaderParam` | `0x000809d8` | Focused local wrapper check; shader effects remain unverified. |
| `setFragmentShaderParam` | `gmf_setFragmentShaderParam` | `0x00081088` | Focused local wrapper and invalid-arity checks; shader effects remain unverified. |
| `hack_setFragmentShaderParam` | `gmf_hackSetFragmentShaderParam` | `0x00080e68` | Wrapper traced; rendered effects remain unverified. |
| `drawShapeWithTexture` | `DC_gmf_drawShapeWithTexture` | `0x0007c1a0` | Native bind, shader setup, draw and clear traced; matched-renderer texture probe has 3,905 unexplained pixel differences. |
| `beginShape` | `gmf_Shape_beginShape` | Not in PS3 DrawList table | Not yet assessed. |
| `plotVertex` | `gmf_Shape_plotVertexCurrent` | Not in PS3 DrawList table | Not yet assessed. |
| `endShape` | `gmf_Shape_endShapeCurrent` | Not in PS3 DrawList table | Not yet assessed. |
| `setupWorldView` | `DC_gmf_setupWorldView` | `0x0007f874` | Retail world screenshot case; display geometry remains unresolved. |
| `setupOrthoView` | `DC_gmf_setupOrthoView` | `0x00081338` | Retail direct and transform screenshot cases; not exhaustive. |
| `setupAspectRatioOrthoView` | `DC_gmf_setupAspectRatioOrthoView` | `0x000814b0` | Native helper traced; one matched-renderer aspect view probe matches in the interior. Further view and display cases remain unverified. |
| `pushAttributes` | `DC_gmf_pushAttributes` | `0x0007e434` | Retail state-restoration cases; stack coverage incomplete. |
| `popAttributes` | `DC_gmf_popAttributes` | `0x0007e4a4` | Retail state-restoration cases; underflow not verified. |
| `setAttrDepthTest` | `DC_gmf_setAttrDepthTest` | `0x0007e514` | Retail depth and bulk smoke cases; not exhaustive. |
| `setAttrDepthWrite` | `DC_gmf_setAttrDepthWrite` | `0x0007e5b0` | Retail depth cases; shared static depth layout remains partial. |
| `setAttrAlphaBlend` | `gmf_setAttrAlphaBlend` | `0x0007e644` | Retail wrapper returns an error; local error check passes. |
| `setStencil` | `gmf_invalidStencilSetter` | `0x000804c8` | Retail wrapper returns an error; local error check passes. |
| `setDefaultStencil` | `gmf_invalidStencilSetter` | `0x00080710` | Retail wrapper returns an error; local error check passes. |
| `setColourMask` | `DC_gmf_setColourMask` | `0x0008023c` | Retail attribute restoration case; not exhaustive. |
| `setAttrStencil` | `DC_gmf_setAttrStencil` | `0x000804d0` | Native payload traced; local arity/payload and retail clear cases. |
| `setAttrDefaultStencil` | `DC_gmf_setAttrDefaultStencil` | `0x00080718` | Retail bulk smoke case; state coverage incomplete. |
| `setAttrCulling` | `DC_gmf_setAttrCulling` | `0x0007e64c` | Retail culling and bulk smoke cases; not exhaustive. |
| `setOrderTransparent` | `DC_gmf_setOrderTransparent` | `0x00082b0c` | Native key traced; six local checks pass; process overlap cases match in the interior. |
| `setOrderAlphaTest` | `DC_gmf_setOrderAlphaTest` | `0x00082b64` | Native key traced; five local checks pass; runtime edge cases unverified. |
| `setOrderLast` | `DC_gmf_setOrderLast` | `0x00082bbc` | Native key mask traced; one local check passes. |
| `setDistanceTextureRenderAttributes` | `DC_gmf_setDistanceTextureRenderAttributes` | `0x000815b8` | Native helper writes the same shader parameters as font attributes; cross-setter values connected locally, rendering not yet compared. |
| `setColour` | `gmf_DC_setColour_drawList` | `0x0007e6c8` | Retail colour and bulk smoke cases; not exhaustive. |
| `setColourHSL` | `DrawList_SetColourHSL` | `0x0007f420` | Native wrapper traced; numeric and named-colour interiors match one retail case each; edges differ from strict capture model. |
| `setColourWithLightnessShift` | `DrawList_SetColourWithLightnessShift` | `0x0007f6a0` | Native colour-first argument order and helper traced; object and missing-name interiors match; one edge model differs. |
| `setInterpolatedColour` | `DrawList_SetInterpolatedColour` | `0x0007f238` | Native wrapper and HSL helper traced; named, missing and terminated object-name cases match in visual interiors; unterminated object case mismatches. |
| `setColourRef` | `gmf_DC_setColourRef` | `0x0007ebac` | Native live RGB pointer traced; one post-recording colour mutation matches retail interior; manager lifetime remains unverified. |
| `drawModTexture` | `DC_gmf_drawModTexture` | `0x0007bea4` | Native retains the texture and records opcode 10; one retail texture probe is pixel-identical to its no-call control and matches locally in the interior. Lifetime and other inputs remain unverified. |
| `drawTextureByHandle` | `DC_gmf_drawTextureByHandle` | `0x0007d510` | Local arity checks; matched retail texture probe has 4,250 unexplained pixels in its half-frame region. |
| `setTexture` | `DC_gmf_setTexture` | `0x0007c2f4` | Native wrapper and cache helper traced; mode 1 and retained texture; retail rendering unverified. |
| `setTextureByHandle` | `DC_gmf_setTextureByHandle` | `0x0007c368` | The binding exists; texture-handle behavior remains unverified. |
| `clearTexture` | `DC_gmf_clearTexture` | `0x0007c484` | Native records clear-texture opcode 14; runtime behavior unverified. |
| `setTextureSubImg` | `DC_gmf_setTextureSubImg` | `0x0007c4f4` | Native opcode 15 updates the palette reference without changing the bound texture; binding control now matches. Pixel cases still fail. |
| `drawTexture` | `DC_gmf_drawTexture` | `0x0007c6d0` | Local arity checks; matched retail texture probe has 4,250 unexplained pixels in its half-frame region. |
| `drawAnimation` | `DC_gmf_drawAnimation` | `0x00082974` | Native wrapper, palette setter and replay traced; palette is read at replay. Animation state changes still need a retail probe. |
| `setFontRenderAttributes` | `DC_gmf_setFontRenderAttributes` | `0x00081500` | Native helper writes shared shader parameters 2 and 3; cross-setter values connected locally, rendering not yet compared. |
| `resetFontRenderAttributes` | `DC_gmf_resetFontRenderAttributes` | `0x00081674` | Native helper writes shared shader parameters 2 and 3 to defaults; rendering not yet compared. |
| `print` | `DC_gmf_print` | `0x00081cdc` | Native helpers traced; 14 matched-font measurement cases agree within 0.00001. Visual text output and wider inputs remain unverified. |
| `printTranslated` | `DC_gmf_printTranslated` | `0x00081b80` | Native wrapper traced and shares the print translation helper; text output has not been compared with retail. |
| `printUntranslated` | `DC_gmf_printUntranslated` | `0x000819cc` | Native wrapper traced and uses a separate helper; text output has not been compared with retail. |
| `printArray` | `DC_gmf_printArray` | `0x00082580` | Native wrapper traced; array text output has not been compared with retail. |
| `splitString` | `gmf_splitStringRetail` | `0x00081e38` | Native shared helper traced; matched-font probe agrees on 20 cases. Further edge cases remain unverified. |
| `splitStringMidWord` | `gmf_splitStringRetail` | `0x000821e0` | Native shared helper traced; matched-font probe agrees on 20 cases. Further edge cases remain unverified. |
| `pushMatrix` | `gmf_DC_pushMatrix` | `0x0007f920` | Retail matrix stack case; not exhaustive. |
| `popMatrix` | `gmf_DC_popMatrix` | `0x0007f990` | Retail matrix stack case; underflow behavior not verified. |
| `translate` | `gmf_DC_translate` | `0x0007fa30` | Native wrapper and retail transform case; 1-LSB bulk edges need review. |
| `rotate` | `gmf_DC_rotate` | Not in PS3 DrawList table | Not yet assessed. |
| `rotateZ` | `gmf_DC_rotate` | `0x0007ff30` | Native wrapper, eight local checks and one retail visual case; exact math remains open. |
| `scale` | `gmf_DC_scale` | `0x000802d8` | Local identity/payload checks and retail transform case; not exhaustive. |
| `multMatrix` | `gmf_DC_multMatrix` | `0x00080958` | Native opcode stores a live pointer; one post-recording mutation matches retail interior; lifetime and invalid inputs remain unverified. |
| `clear` | `DC_gmf_clear` | `0x000800e0` | Retail colour/depth/stencil clear cases; not exhaustive. |

See [DRAWLIST.md](DRAWLIST.md), [DRAWLIST_BULK.md](DRAWLIST_BULK.md) and [GRAPHICS.md](GRAPHICS.md).
