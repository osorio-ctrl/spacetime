// A walkable row of individually folded townhouses, including a split-level
// studio. Foundations vary with the local grade. Keep the front court clear.
void terrace(){
    constexpr Ink plaster[]={0xb44839,0xe5ad44,0x4288a8,0x76a482,0xe28c65,0xf1cd95,0x936280};
    constexpr Ink tiles[]={0x394559,0xbb4928,0x435e55,0x7a342d};
    const int palette=b.rng.choose(7);
    pavement(-30,30,7,24,0xcdb699,Tile,.152f);
    for(int n=-2;n<=2;n++){
        P save=origin;
        float x=11.37f*n,v=7+random(-.55f,.55f);
        origin=soil(x,v)+P{0,.29f,0};
        float peak=n==0?6.63f:6.32f+b.rng.choose(2)*2.93f;
        Ink wall=plaster[(palette+n+7)%7],roof=tiles[(palette+n+4)%4];
        bool timber=(n+palette)%3==0;
        auto front=[&](float u,float y,float z,float a,float h,float d,Ink rgb,Material mat=Solid){
            slab(u,y,z,a,h,d,rgb,mat);
        };
        slab(0,-1,-7,10.6f,1,14,0xc99968,Wood);
        if(n!=0){
            Builder::Lot lot{m,origin.x,origin.z,0,-1};
            b.fitOut(lot,10.6f,14,origin.y,wall,pale,Dice{b.rng()},true);
            slab(0,3.2f,-7,10.6f,peak-3.2f,14,wall);
        }else loft(wall);
        m.floors.push_back({origin.x-5.3f,origin.x+5.3f,origin.z-14,origin.z,origin.y});
        for(int i=0;i<2;i++)slab(0,-.56f,.27f+.42f*i,2.68f+.46f*i,.51f-.13f*i,.43f,sand,Stone);
        for(float s:{-1.f,1.f}){
            auto e=at(5.58f*s,peak,-14.38f),f=at(5.58f*s,peak,.5f);
            auto g=at(0,peak+3.2f,.5f),h=at(0,peak+3.2f,-14.38f);
            m.prism(e,f,g,h,{0,.16f,0},roof,Roof);
            m.beam(f,g,.19f,pale,Wood);
            slab(s*5.06f,0,.1f,.18f,peak,.22f,timber?walnut:pale,Wood);
            // Folded dormers on both faces of the roof.
            for(int k=0;k<2;k++){
                float z=-3.14f-6.5f*k,u=s*4.39f;
                slab(u,peak+.49f,z,1.47f,1.63f,1.64f,wall);
                slab(u+s*.75f,peak+.97f,z,.05f,.99f,.97f,dark);
                slab(u+s*.81f,peak+.94f,z,.06f,1.08f,.068f,pale);
                slab(u+s*.81f,peak+1.48f,z,.06f,.067f,1.08f,pale);
                slab(u,peak+2.12f,z,1.86f,.14f,1.98f,roof,Roof);
            }
        }
        for(float z:{0.f,-14.f})
            m.tri(at(-5.3f,peak,z),at(5.3f,peak,z),at(0,peak+3.2f,z),wall);
        for(float y:{3.2f,peak})slab(0,y,.09f,10.75f,.16f,.27f,timber?walnut:pale,Wood);
        if(timber)for(int i=-3;i<=3;i++){
            slab(i*1.43f,3.32f,.057f,.11f,peak-3.32f,.13f,walnut,Wood);
            if(std::abs(i)==3)m.beam(at(i*1.43f,3.37f,.13f),at(i*1.7f,peak,.13f),.108f,walnut,Wood);
        }
        auto sash=[&](float a,float y){
            front(a,y,.08f,1.36f,1.8f,.15f,pale);
            front(a,y+.11f,.18f,1.14f,1.56f,.08f,0x354755);
            front(a,y+.12f,.24f,.069f,1.56f,.06f,pale);
            front(a,y+.88f,.24f,1.18f,.067f,.06f,pale);
            front(a,y-.07f,.19f,1.64f,.15f,.50f,pale);
            if(b.rng.choose(3)==0){
                front(a,y,.42f,1.31f,.21f,.27f,walnut,Wood);
                for(int i=-2;i<=2;i++)front(a+.24f*i,y+.21f,.4f,.22f,random(.11f,.36f),.26f,i%2?0x638137:0xa4b759);
            }
        };
        if(n!=0)for(float y=4;y<peak-1.92f;y+=2.93f)for(int i=-1;i<=1;i++)sash(i*3.36f,y);
        sash(0,peak+.45f);
        slab(2,peak+1.41f,-9,.96f,2.62f,.96f,0xb37254,Stone);
        slab(2,peak+4,-9,1.13f,.16f,1.13f,sand,Stone);
        for(int k=0;k<3;k++)for(int j=-1;j<=1;j++)
            slab(j*.81f,-.21f,1.58f+k*.78f,.77f,.095f,.74f,0xe5c7a7,Stone);
        for(float s:{-1.f,1.f}){
            plant(1.93f*s,-.20f,.94f,1.12f);
            for(int i=0;i<10;i++)slab(s*(2.1f+i*.33f),-.69f,3.9f,.21f,1.23f,.13f,pale,Wood);
            slab(s*3.61f,.21f,3.85f,3.24f,.086f,.15f,walnut,Wood);
        }
        origin=save;
    }
    for(int i=-2;i<=2;i++)b.tree(origin.x+i*11.37f,origin.z-18,random(6,10),true);
}
void loft(Ink paint){
    if(origin.x>0)m.loftZ=origin.z;
    slab(0,0,-13.87f,10.6f,6.63f,.26f,pale);
    for(float s:{-1.f,1.f}){
        slab(5.18f*s,0,-7,.24f,6.63f,13.74f,pale);
        slab(1.22f*s,0,-.09f,.24f,6.63f,.2f,paint);
        slab(3.27f*s,0,-.09f,3.97f,.72f,.2f,paint);
        for(int i=0;i<5;i++)slab((1.46f+i*.9f)*s,.72f,-.09f,.09f,5.77f,.19f,walnut,Wood);
    }
    slab(0,2.71f,-.09f,10.6f,.38f,.2f,paint);
    slab(0,6.34f,-.09f,10.6f,.29f,.2f,paint);
    slab(0,6.6f,-7,10.6f,.09f,14,pale);
    // Stair treads precede the ground slab in the pedestrian height lookup.
    for(int i=0;i<18;i++){
        float z=-1.68f-.34f*i,h=(i+1)*.17f;
        slab(4.08f,h-.14f,z,1.69f,.14f,.34f,walnut,Wood);
        slab(3.29f,h,z,.054f,.95f,.062f,dark,Metal);
        m.floors.push_back({origin.x+3.24f,origin.x+4.92f,origin.z+z-.171f,origin.z+z+.171f,origin.y+h});
    }
    m.beam(at(3.29f,1.12f,-1.68f),at(3.29f,4.01f,-7.46f),.093f,bronze);
    slab(0,2.87f,-10.7f,10.11f,.19f,6.14f,walnut,Wood);
    m.floors.push_back({origin.x-5.05f,origin.x+5.05f,origin.z-13.77f,origin.z-7.629f,origin.y+3.06f});
    slab(-1,4,-7.7f,8,.096f,.11f,walnut,Wood);
    for(int j=-10;j<=6;j++)slab(j*.5f,3.06f,-7.7f,.069f,.94f,.071f,bronze,Metal);
    slab(-1,3.06f,-13.16f,7.5f,2.78f,.54f,walnut,Shelves);
    for(float x:{-2.3f,1.74f}){
        slab(x,3.89f,-4.84f,.042f,2.71f,.042f,bronze,Metal);
        post(x,3.56f,-4.84f,.5f,.19f,.36f,copper,Metal,10);
        post(x,3.5f,-4.84f,.43f,.43f,.06f,lamp,Glow,10);
    }
    for(int i=-1;i<=1;i++){
        slab(-2.53f,3.06f,-10.67f+i*.88f,1.34f,.52f,.85f,copper);
        slab(-3.12f,3.54f,-10.67f+i*.88f,.17f,.66f,.85f,copper);
    }
    slab(0,3.06f,-10.72f,1.56f,.45f,1.19f,walnut,Wood);
    for(int i=0;i<3;i++)slab(-.16f,.082f*i+3.51f,-10.69f,.53f,.082f,.36f,sand,Page);
    // The lower bay is a display cabinet beneath the raised office.
    slab(0,0,-7.82f,10.08f,2.87f,.38f,sand);
    canvas(0,.88f,-7.61f,3.66f,1.71f);
    slab(-1,.01f,-4.25f,5.7f,.043f,4.62f,copper,Rug);
    slab(-3.79f,.08f,-3.92f,1.25f,.47f,3.39f,0xc87a46);
    slab(-4.26f,.52f,-3.92f,.28f,.76f,3.38f,0xc87a46);
    for(int i=-1;i<=1;i++)slab(-3.67f,.53f,-3.92f+i,1,.16f,.94f,pale);
    table(-1.55f,-4.3f,1.4f,2.53f,.51f,walnut);
    slab(-1.45f,.51f,-4.3f,.61f,.038f,.46f,dark);
    slab(-1.45f,.548f,-4.53f,.61f,.4f,.043f,dark);
    slab(-1.45f,.57f,-4.49f,.56f,.32f,.019f,copper);
    plant(2.51f,0,-6.8f,2.25f);
    plant(-4.33f,0,-6.51f,1.94f);
}
