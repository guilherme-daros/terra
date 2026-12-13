#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 screen_size;
uniform float time;
out vec4 finalColor;

// Keep in step with PostFx::unwarp, which maps the mouse the same way.
vec2 curve(vec2 uv) {
    uv = (uv - 0.5) * 2.0;
    uv.x *= 1.0 + pow((abs(uv.y) / 5.0), 2.0);
    uv.y *= 1.0 + pow((abs(uv.x) / 4.0), 2.0);
    return (uv / 2.0) + 0.5;
}

void main() {
    vec2 uv = curve(fragTexCoord);
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        finalColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    vec3 color = texture(texture0, uv).rgb;
    color -= sin(uv.y * screen_size.y * 3.14159) * 0.08;  // scanlines
    color *= 1.0 - 0.015 * sin(time * 12.0);              // flicker
    float vignette = 16.0 * uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
    color *= clamp(pow(vignette, 0.22), 0.0, 1.0);
    finalColor = vec4(color, 1.0);
}
