// Approximate J2000 spin vectors in the catalogue's Y-up ecliptic basis.
vec3 ringPole(int kind) {
    if (kind==6) return vec3(-.01460214,.99925182,.03581310);
    if (kind==8) return vec3(.21199958,-.13436320,-.96798900);
    if (kind==9) return vec3(.35588326,.88273130,.30681030);
    return vec3(.08547883,.88251972,-.46244168);
}
float ringExtent(int kind) {
    return kind==6?2.59:kind==8?2.05:kind==9?2.59:2.425;
}
float ringBand(float r,float a,float b,float edge) {
    return smoothstep(a-edge,a+edge,r)*(1.-smoothstep(b-edge,b+edge,r));
}
// Radii in mean planetary radii. Thin strands are broadened for mobile LOD.
float ringOpacity(int kind,float r) {
    if (r<1.12 || r>ringExtent(kind)) return 0.;
    if (kind==6) return .055*ringBand(r,1.32,1.75,.09)+.18*ringBand(r,1.75,1.85,.014)
                       +.024*ringBand(r,1.85,2.54,.06);
    if (kind==8) return .16*ringBand(r,1.647,1.68,.011)+.21*ringBand(r,1.764,1.807,.008)
                       +.24*ringBand(r,1.859,1.907,.009)+.47*ringBand(r,2.005,2.025,.007);
    if (kind==9) return .09*ringBand(r,1.70,2.15,.033)+.22*ringBand(r,2.15,2.18,.009)
                       +.13*ringBand(r,2.30,2.33,.007)+.26*ringBand(r,2.536,2.565,.008);
    float base=.09*ringBand(r,1.15,1.28,.026)+.32*ringBand(r,1.28,1.58,.013)
              +.81*ringBand(r,1.58,2.019,.009)+.60*ringBand(r,2.098,2.349,.008)
              +.22*ringBand(r,2.401,2.414,.006);
    float gaps=1.-.82*ringBand(r,2.289,2.298,.003)-.43*ringBand(r,2.34,2.345,.002);
    return base*gaps*(.94+.108*sin(89.*r)*cos(38.*r)+.083*sin(356.*r)+.054*sin(878.*r));
}
