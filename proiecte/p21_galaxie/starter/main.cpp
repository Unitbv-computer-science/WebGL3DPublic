// Proiect 21 - Galaxie cu 1 milion de stele (cod de baza)
//
// Simularea ruleaza pe GPU, intr-un compute shader WebGPU (shaders/galaxie.wgsl); stelele stau intr-un storage
// buffer pe care il citeste direct si shaderul de desenare (shaders/stele.wgsl). Modelul fizic e in Galaxy.h.
// Gata: aplicatia WebGPU (GalaxyWebGPU.cpp) cu pipeline-urile, buffer-ele "ping-pong", camera, fundalul instelat,
// planeta cu inele din prim-plan, tone mapping-ul, interfata ImGui si sunetul.
// De facut: campul gravitational si vitezele initiale (cerinta 1, Galaxy.cpp), pasul simularii in WGSL
// (cerinta 2, galaxie.wgsl), stelele ca puncte luminoase cu blending aditiv (cerinta 3, stele.wgsl si
// GalaxyWebGPU.cpp), umbrele planetei si ale inelelor (cerintele comune).

int RunWebGPU();

int main()
{
    return RunWebGPU();
}
