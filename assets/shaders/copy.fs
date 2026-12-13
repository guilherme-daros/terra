#version 330
// Every pass writes opaque pixels: translucent drawing leaves alpha below one in
// an off-screen buffer, which would darken the picture when composited.
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;

void main() {
    finalColor = vec4(texture(texture0, fragTexCoord).rgb, 1.0);
}
