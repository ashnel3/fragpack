#version 100

/** Tunnel effect */

precision highp float;

uniform vec2 resolution;
uniform float time;

float length2(vec2 v) {
    return sqrt(v.x * v.x + v.y * v.y);
}

void main() {
    vec2 uv = (gl_FragCoord.xy * 2.0 - resolution.xy) / min(resolution.x, resolution.y);

    float radius = length2(uv);
    float angle = atan(uv.y / uv.x);
    if (uv.x < 0.0) angle = angle + 3.14159;

    // Tunnel coordinates - loop every 2*PI seconds
    float PI = 3.14159265;
    float t = time * 2.0 * PI / 5.0;  // Complete cycle in 5 seconds
    float depth = 1.0 / (radius + 0.1);
    float tunnelU = depth + t;
    float tunnelV = angle / PI;

    // Stripes
    float stripes = sin(tunnelU * 5.0) * sin(tunnelV * 10.0);

    // Rotating colors
    vec3 col = vec3(
        0.5 + 0.5 * sin(tunnelU + t),
        0.5 + 0.5 * sin(tunnelU + t + 2.0),
        0.5 + 0.5 * sin(tunnelU + t + 4.0)
    );

    col = col * (0.5 + 0.5 * stripes);

    // Fade at edges (manual smoothstep)
    float fade = 1.0 - min(1.0, max(0.0, (radius - 0.5) / 1.5));
    col = col * fade;

    gl_FragColor = vec4(col, 0.9);
}

/** SHADERDATA
{
    "title": "Tunnel",
    "description": "Flying through a colorful tunnel"
}
*/
