# Game effect flags

Headless PS3 retail and OpenEgg ran the same scripts. Both tests use the two registered effect IDs only.

| Test | Matched | Coverage |
| --- | ---: | --- |
| Flag constants and state | 12/12 | Defaults, both IDs, independent enable and disable |
| Setter values | 10/10 | Integers, floats, positive and negative zero, null, independent state |

These results cover flag values only. The Game Boy and ground-outline visuals have not been compared; no visual parity score is available. Invalid IDs are outside the registered range and have not been compared.

The probes and saved retail logs are in the ignored local test workspace. Re-run with `networking/agent-work/middleware/compare_game_effects_valid.py` and `networking/agent-work/middleware/compare_game_effects_values.py`.

## Tutorial visual check

Captured the campaign tutorial at tick 90 with neither flag, Game Boy enabled, and ground outlines enabled before render initialization. Retail ran headlessly in RPCS3; OpenEgg used the same resolution (1920×1080), software rendering and MSAA disabled. State markers confirmed the requested flags at capture.

OpenEgg's three frames were identical. The retail frames looked the same in this view; small pixel differences remain, largely at the image boundary, and do not establish an effect. This scene does not prove that other levels or effect-specific render paths match. Captures and the comparison image are kept in ignored `networking/agent-work/effect-visual/` and `networking/agent-work/graphics-parity/captures/effects-*` because they contain game visuals.

## Effect path investigation

The retail tutorial executes the outline flag's `preDraw` branch. That branch writes a separate named colour, but the immediately following drawing code still selects the normal clear colour. The tutorial's ground is drawn by `GroundProcessNEW`'s native path; the alternative `PORTED_TO_CPP` script body is not its active implementation. A separate older `CurveGround` script contains outline-specific drawing, but its use in the tested tutorial was not established.

The Game Boy toggle asks for `initRenderStuff` and `killRenderStuff`; a runtime probe reported both members absent in both engines in the tested tutorial. A Ghidra reference scan of the two flag bytes found the native getter and setter but no other direct references. Indirect references and other levels are not ruled out. These observations do not prove the effects were intentionally removed or that all retail paths are inert.

The retail base archive contains `Platformer/Shaders/FrameShaderF.cg`. Its source includes a Game Boy branch and colour and death adjustments. No direct references to the filename or its Game Boy uniform were found in the available scripts or PS3 executable strings. The archive's inclusion does not establish that the PS3 loads this source or executes an equivalent compiled shader; that remains unverified. The screenshot capture may also occur before final post-processing.

The PS3 initializes a separate compiled `PostProcess` program. Its fragment descriptor points to a single named parameter, `aTexture`; the embedded compiled fragment program also names `vTexCord`, `vColor` and `aTexture`. It does not contain the archived shader's effect-uniform names. The script-facing post-process texture and draw-list APIs are inactive on PS3. This is evidence of a different post-process interface, not proof that every native render path or compiled shader instruction has been understood.

`Video.destroyAllShaders` appears in the level initialization script, but its name does not appear in the PS3 executable's strings. OpenEgg currently implements it as a no-op; a connection to the PS3 `PostProcess` program is not established. The archived vertex shader transforms a frame quad, while `AntiAliasFrameShaderF.cg` samples neighbouring pixels for antialiasing and does not contain the Game Boy switch. Their presence does not establish execution order or which version is newer.

Experimentally restoring the archived effects would require a frame texture, a full-screen pass, equivalent shader code and values for its uniforms. OpenEgg's display-gamma presentation pass is a possible insertion point, but its ordering relative to letterboxing, screenshot capture, gamma and antialiasing would need tests. The retail PS3 trace does not currently justify enabling this pass by default.

The colour editor adjusts `g_ColourShiftData.hueShift` and `saturationShift` when that table exists. `FrameShaderF.cg` declares matching uniforms, suggesting they were intended to control its colour shift. The table's creation and the uniform updates have not been found, so the connection is unverified. The local experimental port uses fixed values and does not read the table. Its `deathPerc` is also fixed; the available `Main.gm` death-fade references are commented out.

The investigation found a separate colour-manager mismatch: after setting a named colour, OpenEgg returned a scheme fallback instead of the manager's stored value. The lookup now checks the stored value first, including black. Retail comparisons match 7/7 named-colour readings and 7/7 black/copy-lifetime readings. The tutorial smoke test still passes. This does not establish full colour-manager or graphics parity.
