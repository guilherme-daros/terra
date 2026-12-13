#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 screen_size;
out vec4 finalColor;

void main() {
    vec2 o = 1.6 / screen_size;
    vec2 uv = fragTexCoord;
    vec4 sum = vec4(0.0);

    sum += texture(texture0, uv + vec2(-o.x, -o.y)) * 0.08;
    sum += texture(texture0, uv + vec2(0.0, -o.y)) * 0.12;
    sum += texture(texture0, uv + vec2(o.x, -o.y)) * 0.08;
    sum += texture(texture0, uv + vec2(-o.x, 0.0)) * 0.12;
    sum += texture(texture0, uv) * 0.20;
    sum += texture(texture0, uv + vec2(o.x, 0.0)) * 0.12;
    sum += texture(texture0, uv + vec2(-o.x, o.y)) * 0.08;
    sum += texture(texture0, uv + vec2(0.0, o.y)) * 0.12;
    sum += texture(texture0, uv + vec2(o.x, o.y)) * 0.08;

    vec3 glow = max(sum.rgb - 0.12, vec3(0.0)) * 1.5;
    finalColor = vec4(texture(texture0, uv).rgb + glow, 1.0);
}
