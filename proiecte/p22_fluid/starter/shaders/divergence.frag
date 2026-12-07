#version 300 es
precision highp float;
precision highp sampler2D;

// Divergenta vitezei (cat fluid "iese" din celula). Peretii (obstacolele si marginea domeniului) au viteza 0:
// fluidul nu trece prin ei.
in vec2 vUv;
uniform sampler2D uVelocity;
uniform sampler2D uObstacles;
uniform vec2 uTexel;
out vec4 fragColor;

void main()
{
    // TODO (cerinta 2): divergenta = 0.5 * (R.x - L.x + T.y - B.y), cu vitezele celor 4 vecini (la distanta
    // uTexel). Un vecin aflat in afara texturii sau pe un obstacol (uObstacles.r > 0.5) are viteza 0 (perete).
    fragColor = vec4(0.0, 0.0, 0.0, 1.0);
}
