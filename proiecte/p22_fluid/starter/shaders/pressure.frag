#version 300 es
precision highp float;
precision highp sampler2D;

// O iteratie Jacobi pentru ecuatia Poisson a presiunii: laplacian(p) = divergenta. Langa un perete
// presiunea vecinului = presiunea celulei (derivata normala 0).
in vec2 vUv;
uniform sampler2D uPressure;
uniform sampler2D uDivergence;
uniform sampler2D uObstacles;
uniform vec2 uTexel;
out vec4 fragColor;

void main()
{
    // TODO (cerinta 2): p = (pL + pR + pB + pT - divergenta) / 4. Pentru un vecin in afara texturii sau pe un
    // obstacol se foloseste presiunea celulei insasi (derivata normala 0 la perete).
    fragColor = vec4(texture(uPressure, vUv).r, 0.0, 0.0, 1.0);
}
