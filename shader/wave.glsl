#version 100

precision highp float;

#define BRIGHT 0.1
#define ITER 4.0
#define TINT vec3(0.25, 0.05, 0.8)
#define SCALE 4.0

uniform vec2 resolution;
uniform float time;

void main() {
    // Loop perfectly every 5 seconds
    float PI = 3.14159265;
    float t = time * 2.0 * PI / 5.0;  // Complete cycle in 5 seconds

    vec2 uv = (SCALE * gl_FragCoord.xy - resolution.xy)
        / min(resolution.x, resolution.y);

    for (float i = 1.0; i < ITER; ++i) {
        uv.x += 0.6 / i * cos(i * 3.0 * uv.y + t);
        uv.y += 0.8 / i * cos(i * 1.5 * uv.x + t);
    }

    vec3 color = TINT / abs(sin(t - uv.x - uv.y));

    gl_FragColor = vec4(color * BRIGHT, 0.8);
}
