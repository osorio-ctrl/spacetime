// Horizon-local, scene linear colour. Extinction lengths and the spectral
// fit are artistic. The local vertical is +Y, coordinates are in km.
vec3 panoramaAir(vec3 rd,vec3 sun,int profile,int kind){
    float h=max(rd.y,0.);
    float mu=clamp(dot(rd,sun),-1.,1.);
    float angle=max(0.,1.-mu);
    float day=smoothstep(.018,.32,sun.y);
    float after=smoothstep(-.125,-.018,sun.y);
    float beam=exp(-angle*1.78);
    float low=exp(-h*6.8);
    float aureole=1./(1.+angle*51.);
    vec3 air=mix(vec3(.021,.076,.194),vec3(.081,.202,.46),exp(-h*2.45));
    air+=vec3(.14,.22,.25)*low+vec3(.58,.44,.28)*aureole;
    vec3 violet=mix(vec3(.027,.042,.085),vec3(.131,.095,.151),exp(-h*4.));
    violet+=vec3(.18,.068,.053)*exp(-12.*h)*beam;
    vec3 twilight=mix(vec3(.062,.094,.173),vec3(.145,.194,.338),exp(-h*1.95));
    twilight+=vec3(.25,.101,.014)*exp(-h*6.);
    twilight+=beam*(vec3(1.83,.275,.024)*exp(-h*16.)+vec3(.39,.049,.023)*exp(-h*7.));
    twilight+=vec3(2.91,.96,.013)*exp(-h*44.)*(.14+.86*beam);
    vec3 dusk=mix(violet,twilight,after);
    dusk=mix(dusk,vec3(.109,.185,.265)+vec3(.64,.477,.20)*exp(-h*3.1)
             +vec3(2.30,.74,.097)*exp(-h*19.)*beam,smoothstep(-.02,.063,sun.y));
    if(profile==1)dusk*=vec3(1.,1.,.21+.79*smoothstep(.003,.13,h));
    if(profile==3)dusk*=vec3(1.,.88,.37+.63*smoothstep(.04,.32,h));
    air=mix(dusk,air,day);
    if(profile==4)air=mix(air,vec3(.49,.50,.52)+.52*aureole,.04+.19*beam);
    if(kind==5){
        // Martian dust warms the vault while forward scattering leaves
        // a cool aureole around the setting Sun.
        air=mix(vec3(.22,.077,.038)+vec3(.23,.152,.085)*low,
                vec3(.126,.256,.442)+.39*aureole,exp(-angle*5.));
    }
    if(kind==3)air=vec3(.39,.21,.067)*(.71+.56*low+.38*beam);
    if(kind>=6&&kind<=9)
        air*=kind<8?vec3(1.28,.88,.64):vec3(.45,1.03,1.25);
    if(kind==14)air*=vec3(.94+.28*sin(f.sky.z),.97,1.05+.24*cos(f.sky.z));
    vec3 solar=mix(vec3(1.,.47,.127),vec3(1.,.90,.79),day);
    if(kind==5)solar=vec3(.75,.87,1.);
    if(kind!=3)air+=solar*((profile==4?.025:.18)*aureole+1.45*exp(-angle*448.)+6.*exp(-angle*45100.))
                *smoothstep(-.054,.008,sun.y);
    return mix(vec3(.0009,.0016,.0047)*(1.+low*2.),air,smoothstep(-.224,-.093,sun.y));
}
