// Adancimea logaritmica: in loc de z/w (aproape toata precizia langa planul apropiat), adancimea scrisa este
// log2(1 + w) / log2(1 + far). Precizia relativa e aceeasi la orice distanta: de la 1 km la miliarde de km.
// uLogDepth = 2 / log2(far + 1); 0 = adancimea obisnuita.
uniform float uLogDepth;

void WriteDepth(float logz)
{
    gl_FragDepth = uLogDepth > 0.0 ? log2(logz) * uLogDepth * 0.5 : gl_FragCoord.z;
}
