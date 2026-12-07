#pragma once

// Pozitiile si orientarile corpurilor Sistemului Solar (aproximari, fara biblioteci de astronomie):
//   - planetele: elementele orbitale kepleriene J2000 si variatia lor pe secol (E. M. Standish, JPL, "Approximate
//     Positions of the Planets", valabile 1800-2050), ecuatia lui Kepler rezolvata cu Newton
//   - Luna: teoria simplificata (termenii principali din Meeus, "Astronomical Algorithms"), precizie ~0,3 grade
//   - orientarea: polul nord (RA, Dec) si unghiul meridianului zero W = W0 + W' * zile (IAU WGCCRE 2015)
// Unitatea de lungime in scena: 1 = 1000 km. Pozitiile se tin in double (Neptun e la 4,5 miliarde de km); la desenare
// se scade pozitia camerei ("relativ la camera"), iar diferenta, mica, incape fara pierderi intr-un float.
// Sistemul scenei: planul eclipticii J2000 = XZ, Y = polul nord al eclipticii; X = directia punctului vernal.

#include <glm/glm.hpp>

#include <string>

namespace sky {

constexpr double kAu = 149597.870700;          // unitati (1000 km)
constexpr double kJ2000 = 2451545.0;           // 1 ianuarie 2000, 12:00 TT
constexpr double kObliquityDeg = 23.43928;     // inclinarea eclipticii fata de ecuator
constexpr double kPi = 3.14159265358979323846;
constexpr double kDeg = kPi / 180.0;

double JulianDate(int year, int month, int day, double hoursUt);
void CalendarDate(double jd, int& year, int& month, int& day, int& hour, int& minute);
std::string FormatDate(double jd); // "2026-12-07 14:05 UT"

// Ecliptica (x spre punctul vernal, z spre polul eclipticii) -> sistemul scenei (Y in sus).
inline glm::dvec3 EclipticToScene(const glm::dvec3& e) { return {e.x, e.z, -e.y}; }
// Ecuatorial (x spre punctul vernal, z spre polul nord ceresc) -> ecliptic.
glm::dvec3 EquatorialToEcliptic(const glm::dvec3& q);
// Directia (unitara, ecuatoriala) data de ascensia dreapta si declinatie, in grade.
glm::dvec3 RaDec(double raDeg, double decDeg);
inline glm::dvec3 RaDecToScene(double raDeg, double decDeg) { return EclipticToScene(EquatorialToEcliptic(RaDec(raDeg, decDeg))); }

struct OrbitElements {
    double a, e, i, L, peri, node;       // UA, -, grade, grade (longitudinea medie), grade (long. periheliului), grade
    double da, de, di, dL, dperi, dnode; // pe secol iulian
};

// Ecuatia lui Kepler: M = E - e sin E (radiani). Intoarce anomalia excentrica E.
double SolveKepler(double meanAnomaly, double eccentricity);
// Pozitia heliocentrica in planul eclipticii J2000 (UA) la data jd.
glm::dvec3 HeliocentricEcliptic(const OrbitElements& el, double jd);
// Pozitia Lunii fata de Pamant, ecliptica (unitati: 1000 km).
glm::dvec3 MoonGeocentricEcliptic(double jd);

// Orientarea unui corp: matricea care duce din sistemul mesh-ului (Y = polul nord, X = meridianul zero, longitudinea
// estica creste spre -Z) in sistemul scenei. poleRa/poleDec: polul nord in coordonate ecuatoriale; w: unghiul
// meridianului zero, masurat pe ecuator de la nodul ascendent al ecuatorului corpului pe ecuatorul ceresc.
glm::dmat3 BodyFrame(double poleRaDeg, double poleDecDeg, double wDeg);

// Ora siderala locala (grade) la longitudinea data (est pozitiv).
double LocalSiderealDegrees(double jd, double longitudeDeg);

} // namespace sky
