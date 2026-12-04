#version 300 es
precision mediump float;

in vec3 vWorldPosition;
in vec3 vNormal;

uniform vec3 uColor;
uniform vec3 uCameraPosition;
uniform bool uEmissive;   // lampile: culoare fara iluminare (vor straluci la bloom)
uniform bool uHighlight;  // obiectul selectat cu click (cerinta 3)

out vec4 fragColor;

void main()
{
    if (uEmissive) {
        fragColor = vec4(uColor, 1.0);
        return;
    }
    vec3 n = normalize(vNormal);
    vec3 l = normalize(vec3(0.5, 1.0, 0.3));
    vec3 v = normalize(uCameraPosition - vWorldPosition);
    float diffuse = max(dot(n, l), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(n, normalize(l + v)), 0.0), 48.0) : 0.0;
    vec3 color = uColor * (0.15 + 0.85 * diffuse) + vec3(0.4) * specular;
    if (uHighlight) {
        color = mix(color, vec3(1.0, 0.85, 0.2), 0.45);
    }
    fragColor = vec4(color, 1.0);
}
