#version 330 core

in vec3 cameraPosition;
in vec3 cameraNormal;
in vec3 surfaceColor;
out vec4 color;

uniform vec3 lightPosition; //Point light in camera coordinates
uniform float ambientLight;
uniform float diffuseLight;

void main() {
    vec3 lightDirection = normalize(lightPosition - cameraPosition);
    // Surfaces facing the light are brighter.
    float angleFactor = max(dot(normalize(cameraNormal), lightDirection), 0.0);
    float intensity = clamp(ambientLight + diffuseLight * angleFactor, 0.0, 1.0);
    color = vec4(surfaceColor * intensity, 1.0);
}
