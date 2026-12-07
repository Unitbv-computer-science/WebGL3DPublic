#version 300 es
precision highp float;
precision highp sampler2D;

// Advectia semi-Lagrange: valoarea din celula = valoarea din punctul de unde a plecat fluidul acum dt secunde.
// Mergem inapoi pe viteza (cu un pas intermediar, RK2) si citim acolo cu interpolare biliniara.
in vec2 vUv;

uniform sampler2D uVelocity;  // xy = viteza (m/s)
uniform sampler2D uSource;    // marimea transportata (viteza insasi sau cerneala)
uniform sampler2D uObstacles; // r = 1 solid
uniform float uDt;
uniform float uDomain;        // latura domeniului (m): viteza / uDomain = viteza in coordonate uv
uniform float uDissipation;   // 1/s
uniform vec2 uForce;          // acceleratie uniforma (vantul), doar pentru viteza

out vec4 fragColor;

void main()
{
    // TODO (cerinta 1): advectia semi-Lagrange.
    //  - pe obstacole (texture(uObstacles, vUv).r > 0.5) rezultatul e 0;
    //  - viteza in punct: v = texture(uVelocity, vUv).xy (m/s); in coordonate uv se deplaseaza cu v / uDomain;
    //  - punctul de plecare: back = vUv - uDt * v / uDomain (mai precis: cu viteza citita la jumatatea drumului,
    //    in vUv - 0.5 * uDt * v / uDomain - Runge-Kutta 2);
    //  - q = texture(uSource, back), impartit la (1 + uDissipation * uDt), plus uForce * uDt pe xy (vantul).
    fragColor = texture(uSource, vUv);
}
