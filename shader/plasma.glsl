#version 100

/** Classic plasma effect */

precision highp float;

uniform vec2 resolution;
uniform float time;

void main() {
    vec2 uv = gl_FragCoord.xy / resolution.xy;

    // Loop every 2*PI seconds (wrap time for perfect loop)
    float PI = 3.14159265;
    float t = time * 2.0 * PI / 5.0;  // Complete cycle in 5 seconds

    // Multiple sine wave interference patterns
    float v1 = sin(uv.x * 10.0 + t);
    float v2 = sin(10.0 * (uv.x * sin(t * 0.5) + uv.y * cos(t * 0.3)) + t);

    // Distance from center
    vec2 center = uv - vec2(0.5, 0.5);
    float dist = center.x * center.x + center.y * center.y;
    float v3 = sin(sqrt(100.0 * dist + 1.0) + t);

    float vfinal = v1 + v2 + v3;

    // Color mapping
    vec3 col = vec3(
        0.5 + 0.5 * sin(vfinal * 3.14159 + t),
        0.5 + 0.5 * sin(vfinal * 3.14159 + t + 2.0),
        0.5 + 0.5 * sin(vfinal * 3.14159 + t + 4.0)
    );

    gl_FragColor = vec4(col, 0.9);
}

/** SHADERDATA
{
    "title": "Plasma",
    "description": "Classic plasma effect with interference patterns"
}
*/
