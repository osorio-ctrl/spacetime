#pragma once

#include "math3.hpp"
#include <array>
#include <cmath>
#include <numbers>

// Catalog::solar index, with the five shepherds appended.
// See docs/rotacion-datos.md for sources, approximations and frame conventions.
namespace rotation {
namespace detail {
struct Spin {
    double sidereal;  // signed days, right-handed about the supplied north pole
    double phase;     // prime meridian in radians at JD 2461041.5 TDB
    Vec3 north;       // ecliptic, Y up
    double year;      // signed mean heliocentric orbit, in Earth days
};

constexpr double earthYear = 365.25636;
constexpr double mercury = 58.64614590235795;
// JPL pck00011.tpc at the catalog epoch. Rows 3 and 13 use the exceptions
// described in the notes. Moons use their planet's heliocentric orbit.
inline constexpr std::array<Spin,19> spins{{
    {  25.37999492400101,  2.81181460332186, { .122353493472,.992001145788, .031037870247}, earthYear}, // Sun as seen from Earth
    {             mercury,-.80128944080799,  { .091311640263,.992470672208, .081634240112}, 1.5*mercury},
    {-243.01848398589195,  2.35468366319825, { .018690814169,.999766193523,-.010872522860}, .61519726*365.25},
    {             .99727,  1.754,            {0,.917482,-.397777}, earthYear},
    {   1.02595675596029, -.95782509566230,  { .446124578360,.893222167540, .055919763936}, 1.8808476*365.25},
    {    .41353832581306, -1.25156008447435, {-.014593067752,.999252809776, .035789167744}, 11.862615*365.25},
    {    .44400925923885, -2.94281669566529, { .085504493145,.882518737836,-.462438816515}, 29.447498*365.25},
    {   -.71833333334398,  1.45868557447575, {-.211999581538,.134363200568, .967989001880}, 84.016846*365.25},
    {    .66526249994157, -2.58012967767056, { .360357974257,.878621364070, .313315542208}, 164.79132*365.25},
    {  27.32166171424234, -1.96180504328086, { .008239412092,.999649826985,-.025146281993}, earthYear}, // Moon
    {  -6.38722299911258,  .06702577208623,  { .677967909917,.387765829615, .624497537630}, 247.92065*365.25},
    {    .37809041654221, -2.91300953369175, { .144066338434,.989156244701,-.028544941741}, 1680.},
    {    .22258867699606, -1.31882173209416, { .466256371811,.845485063415, .260307516772}, 1330.},
    { -3.7, 0., {-.482153782420,.822605808521,-.301409047452}, -27700.}, // Halley, precession proxy
    {    .29477879686126, -2.27168464424842, {-.014671672157,.999248047493, .035889853968}, 11.862615*365.25}, // Metis
    {    .57503945409588,  .06696894502805,  { .085977681027,.882279250850,-.462807910352}, 29.447498*365.25}, // Pan
    {    .61298611075637,  2.34417340369178, { .085608208189,.882480048686,-.462493457641}, 29.447498*365.25}, // Prometheus
    {   -.33503313854187,  1.57043086247396, {-.212728444698,.136566967925, .967520579672}, 84.016846*365.25}, // Cordelia
    {    .42874508635830,  2.01412535098653, { .360487503666,.878115318480, .314582655515}, 164.79132*365.25} // Galatea
}};
inline constexpr Spin unknown{1.,0.,{0.,1.,0.},0.};
inline constexpr const Spin& data(int key) {
    return key>=0 && key<int(spins.size()) ? spins[key] : unknown;
}
} // namespace detail

inline double period(int key) { return detail::data(key).sidereal; }

inline double solarDay(int key) {
    const auto& spin=detail::data(key);
    if (key==3 || spin.year==0.) return 1.;
    return 1./(1./spin.sidereal - 1./spin.year);
}

inline Vec3 pole(int key) { return detail::data(key).north; }

// Longitude zero is cos(angle)*e + sin(angle)*b, where
// e = normalized(cross(pole,Z)) and b = cross(pole,e).
inline double angle(int key,double days) {
    constexpr double tau = 2.*std::numbers::pi;
    const auto& spin=detail::data(key);
    if (!std::isfinite(days)) return spin.phase;
    const double turns=std::remainder(days,spin.sidereal)/spin.sidereal;
    return std::remainder(spin.phase + tau*turns,tau);
}
} // namespace rotation
