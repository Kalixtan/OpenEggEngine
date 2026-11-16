# Frame shaders

Set `frame_shader` in `[system]` to a GLSL 1.20 fragment shader path. Paths are relative to the INI file. Leave it empty for normal rendering. Changes to the selected file reload while OpenEgg runs; check the console for compilation errors. An empty, missing or invalid shader falls back to normal rendering and logs an error.

The frame is sampled with `uniform sampler2D u_texture` and `varying vec2 v_uv`. `uniform vec2 u_resolution` is the window size in pixels. `uniform int u_effects[2]` contains the script effect flags: index 0 is `GAMEBOY_EFFECTID`, index 1 is `GROUND_OUTLINES_EFFECTID`. These are flags, not shader IDs. The example is a simple demonstration, not a retail effect.

The pass runs at presentation, after letterbox bars and before display gamma when gamma is enabled. Game screenshots read the original render buffer, not necessarily the displayed effect. For PS3 comparisons, leave `frame_shader` empty and set `msaa = false`.

Start with an alternate configuration using `OpenEgg --ini autotest.ini`. Relative INI paths use the current directory; shader paths use the INI's directory. Alternate configurations use a separate login file named after the INI, such as `autotest.login.ini`.

Shaders use GLSL rather than Cg; the archived retail `.cg` files cannot be loaded directly. They must be ported to this interface before use.
