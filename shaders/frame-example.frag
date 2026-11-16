#version 120

uniform sampler2D u_texture;
uniform vec2 u_resolution;
uniform int u_effects[2];
varying vec2 v_uv;

void main() {
    vec4 color = texture2D(u_texture, v_uv);
    // Effect 0 is GAMEBOY_EFFECTID; effect 1 is GROUND_OUTLINES_EFFECTID.
    if (u_effects[0] != 0) {
        float grey = dot(color.rgb, vec3(0.299, 0.587, 0.114));
        color.rgb = vec3(grey);
    }
    gl_FragColor = color;
}
