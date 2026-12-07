#version 300 es
precision highp float;

#include "frame.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoords;
in vec4 vColor;

uniform sampler2D uFacade;     // o travee x un etaj: zid, ancadrament, geam
uniform float uWindowsLit;     // fractia ferestrelor aprinse (0 ziua)

out vec4 fragColor;

void main()
{
    ClipTest(vWorldPosition);
    vec3 albedo = vColor.rgb * texture(uFacade, vTexCoords).rgb;
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;
    vec3 color = Lighting(albedo, n, vWorldPosition, 24.0, 0.12);
    // TODO (cerinta 4): noaptea, o parte din geamuri sunt aprinse. Celula = floor(vTexCoords) (travee,
    // etaj); geamul e dreptunghiul din mijlocul celulei (vezi assets/fatada.png); un numar aleator din
    // celula si din vColor.a (diferit pentru fiecare cladire) decide daca e aprins (< uWindowsLit).
    color = ApplyFog(color, vWorldPosition);
    fragColor = vec4(color, 1.0);
}
