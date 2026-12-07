#include "Ephemeris.h"

#include <cmath>
#include <cstdio>

namespace sky {

double JulianDate(int year, int month, int day, double hoursUt)
{
    // Meeus, cap. 7 (calendarul gregorian)
    if (month <= 2) {
        year -= 1;
        month += 12;
    }
    const int a = year / 100;
    const int b = 2 - a + a / 4;
    return std::floor(365.25 * (year + 4716)) + std::floor(30.6001 * (month + 1)) + day + b - 1524.5 + hoursUt / 24.0;
}

void CalendarDate(double jd, int& year, int& month, int& day, int& hour, int& minute)
{
    const double j = jd + 0.5;
    const double z = std::floor(j);
    double f = j - z;
    double a = z;
    if (z >= 2299161.0) {
        const double alpha = std::floor((z - 1867216.25) / 36524.25);
        a = z + 1 + alpha - std::floor(alpha / 4.0);
    }
    const double b = a + 1524;
    const double c = std::floor((b - 122.1) / 365.25);
    const double d = std::floor(365.25 * c);
    const double e = std::floor((b - d) / 30.6001);
    day = static_cast<int>(b - d - std::floor(30.6001 * e));
    month = static_cast<int>(e < 14 ? e - 1 : e - 13);
    year = static_cast<int>(month > 2 ? c - 4716 : c - 4715);
    f *= 24.0;
    hour = static_cast<int>(f);
    minute = static_cast<int>((f - hour) * 60.0);
}

std::string FormatDate(double jd)
{
    int y, m, d, h, mi;
    CalendarDate(jd, y, m, d, h, mi);
    char text[48];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d UT", y, m, d, h, mi);
    return text;
}

glm::dvec3 EquatorialToEcliptic(const glm::dvec3& q)
{
    const double e = kObliquityDeg * kDeg;
    return {q.x, q.y * std::cos(e) + q.z * std::sin(e), -q.y * std::sin(e) + q.z * std::cos(e)};
}

glm::dvec3 RaDec(double raDeg, double decDeg)
{
    const double ra = raDeg * kDeg, dec = decDeg * kDeg;
    return {std::cos(dec) * std::cos(ra), std::cos(dec) * std::sin(ra), std::sin(dec)};
}

double SolveKepler(double meanAnomaly, double eccentricity)
{
    // TODO (cerinta 1): ecuatia lui Kepler M = E - e sin E nu se poate rezolva direct. Metoda lui Newton:
    // f(E) = E - e sin E - M, f'(E) = 1 - e cos E, E <- E - f(E) / f'(E), pornind de la E = M (sau M + e sin M),
    // pana cand corectia scade sub 1e-12 (cateva iteratii). Aduceti intai M in [-pi, pi] (std::remainder).
    // Acum: orbita circulara (E = M), planetele merg cu viteza constanta.
    (void)eccentricity;
    return meanAnomaly;
}

glm::dvec3 HeliocentricEcliptic(const OrbitElements& el, double jd)
{
    const double t = (jd - kJ2000) / 36525.0; // secole iuliene de la J2000
    const double a = el.a + el.da * t;
    const double e = el.e + el.de * t;
    const double i = (el.i + el.di * t) * kDeg;
    const double l = (el.L + el.dL * t) * kDeg;
    const double peri = (el.peri + el.dperi * t) * kDeg;
    const double node = (el.node + el.dnode * t) * kDeg;
    const double w = peri - node;   // argumentul periheliului
    const double big = SolveKepler(l - peri, e);
    // TODO (cerinta 1): pozitia in planul orbitei, din anomalia excentrica E: x spre periheliu,
    // x = a (cos E - e), y = a sqrt(1 - e^2) sin E (centrul elipsei e la distanta a e de Soare, in focar).
    const double xp = a * std::cos(big);
    const double yp = a * std::sin(big);
    // rotatiile: argumentul periheliului (in planul orbitei), inclinatia, longitudinea nodului
    const double cw = std::cos(w), sw = std::sin(w), cn = std::cos(node), sn = std::sin(node), ci = std::cos(i), si = std::sin(i);
    return {(cw * cn - sw * sn * ci) * xp + (-sw * cn - cw * sn * ci) * yp,
            (cw * sn + sw * cn * ci) * xp + (-sw * sn + cw * cn * ci) * yp,
            (sw * si) * xp + (cw * si) * yp};
}

glm::dvec3 MoonGeocentricEcliptic(double jd)
{
    const double d = jd - kJ2000;
    auto rad = [](double deg) { return std::remainder(deg, 360.0) * kDeg; };
    const double l = rad(218.316 + 13.176396 * d);  // longitudinea medie
    const double m = rad(134.963 + 13.064993 * d);  // anomalia medie
    const double f = rad(93.272 + 13.229350 * d);   // argumentul latitudinii
    const double dd = rad(297.850 + 12.190749 * d); // elongatia medie fata de Soare
    const double ms = rad(357.529 + 0.98560028 * d); // anomalia medie a Soarelui
    const double lon = l + kDeg * (6.289 * std::sin(m) + 1.274 * std::sin(2 * dd - m) + 0.658 * std::sin(2 * dd) +
                                   0.214 * std::sin(2 * m) - 0.186 * std::sin(ms) - 0.114 * std::sin(2 * f));
    const double lat = kDeg * (5.128 * std::sin(f) + 0.281 * std::sin(m + f) + 0.278 * std::sin(m - f) + 0.173 * std::sin(2 * dd - f));
    const double km = 385001.0 - 20905.0 * std::cos(m) - 3699.0 * std::cos(2 * dd - m) - 2956.0 * std::cos(2 * dd);
    const double r = km / 1000.0;
    return {r * std::cos(lat) * std::cos(lon), r * std::cos(lat) * std::sin(lon), r * std::sin(lat)};
}

glm::dmat3 BodyFrame(double poleRaDeg, double poleDecDeg, double wDeg)
{
    // TODO (cerinta 2): orientarea corpului (vezi Ephemeris.h si README):
    //  - polul nord: directia RaDec(poleRaDeg, poleDecDeg) (coordonate ecuatoriale)
    //  - nodul ascendent al ecuatorului corpului pe ecuatorul ceresc: directia de ascensie dreapta poleRa + 90 grade,
    //    adica (-sin ra, cos ra, 0)
    //  - meridianul zero: nodul rotit cu W in jurul polului: cos W * nod + sin W * (pol x nod)
    //  - estul: pol x meridian
    // Coloanele matricei, trecute in sistemul scenei (EclipticToScene(EquatorialToEcliptic(...))): meridianul (X-ul
    // mesh-ului), polul (Y) si -estul (Z; longitudinea estica creste spre -Z).
    // Acum: toate corpurile cu polul spre polul eclipticii si fara rotatie.
    (void)poleRaDeg;
    (void)poleDecDeg;
    (void)wDeg;
    return glm::dmat3(1.0);
}

double LocalSiderealDegrees(double jd, double longitudeDeg)
{
    const double d = jd - kJ2000;
    const double v = std::fmod(280.46061837 + 360.98564736629 * d + longitudeDeg, 360.0);
    return v < 0.0 ? v + 360.0 : v;
}

} // namespace sky
