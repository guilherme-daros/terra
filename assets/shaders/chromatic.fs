#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform float amount;
out vec4 finalColor;

void main() {
    vec2 offset = (fragTexCoord - 0.5) * amount;
    float r = texture(texture0, fragTexCoord + offset).r;
    float g = texture(texture0, fragTexCoord).g;
    float b = texture(texture0, fragTexCoord - offset).b;
    finalColor = vec4(r, g, b, 1.0);
}
