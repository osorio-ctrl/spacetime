// Reading hall. Local +z points at the street entrance.
void library(){
    auto level=[&](float x,float z,float w,float d,float y){
        m.floors.push_back({origin.x+x-w/2,origin.x+x+w/2,origin.z+z-d/2,origin.z+z+d/2,origin.y+y});
    };
    constexpr float deck=4.8f;
    Ink timber=b.style==Pacific?0x944228:0x694331;
    Ink cloth=b.style==Atlantic?0x90363e:0x22685d;
    slab(0,-1,0,22,1,26,0xe3c59e,Tile);
    slab(0,.004f,0,3.18f,.022f,25.4f,cloth,Rug);
    for(int i=0;i<4;i++){
        float z=13.25f+.5f*i,h=-i*.13f;
        slab(0,-1,z,6+.37f*i,1+h,.5f,sand,Stone);
        level(0,z,6,.5f,h);
    }
    // A tall arched opening with a fanlight, mullions and a radial surround.
    slab(0,0,-12.76f,22,.85f,.46f,sand);
    arch(0,.85f,-12.73f,4,4.31f,.48f,pale);
    for(int i=-6;i<=6;i++){
        float x=i*.615f;
        slab(x,.85f,-12.54f,.086f,4.31f,.17f,timber,Wood);
        float angle=i*pi/13;
        m.beam(at(0,5.16f,-12.54f),at(3.99f*std::sin(angle),5.16f+3.99f*std::cos(angle),-12.54f),.09f,timber,Wood);
    }
    for(int i=0;i<=5;i++)slab(0,.85f+i*.862f,-12.54f,8,.097f,.18f,timber,Wood);
    slab(0,9.56f,-12.76f,22,1.04f,.45f,pale);
    slab(0,3.65f,12.81f,4.1f,6.95f,.38f,pale);
    for(float s:{-1.f,1.f}){
        slab(6.5f*s,0,12.81f,9,10.6f,.38f,pale);
        slab(7.7f*s,.85f,-12.76f,6.6f,8.71f,.45f,pale);
        slab(10.85f*s,0,0,.30f,10.6f,25.15f,0xe6b685);
        slab(7.5f*s,10.32f,0,.55f,.39f,25.6f,timber,Wood);
        for(int i=-2;i<=3;i++){
            float z=i*5-2.5f;
            m.beam(at(0,13.91f,z),at(11.45f*s,10.41f,z),.24f,timber,Wood);
            m.beam(at(7.5f*s,10.45f,z),at(7.5f*s,11.69f,z),.27f,timber,Wood);
            m.beam(at(7.5f*s,9.04f,z),at(4.55f*s,10.55f,z),.18f,bronze,Metal);
        }
        slab(9.06f*s,4.55f,0,3.39f,.25f,25.24f,timber,Wood);
        slab(7.38f*s,deck,0,.12f,.095f,25.17f,bronze,Metal);
        slab(7.38f*s,5.78f,0,.16f,.12f,25.17f,timber,Wood);
        for(int i=-37;i<=37;i++){
            float z=i*.33f;
            slab(7.38f*s,deck,z,.064f,.98f,.072f,timber,Wood);
            slab(7.38f*s,5.24f,z,.10f,.17f,.11f,bronze);
        }
        for(int i=-2;i<=2;i++){
            float z=i*5;
            for(float y:{0.f,deck}){
                slab(10.47f*s,y,z,.37f,4.4f,4.93f,timber,Shelves);
                for(int k=0;k<=11;k++)slab(10.42f*s,y+.4f*k,z,.49f,.048f,4.96f,timber,Wood);
                for(int k=-1;k<=1;k++)slab(10.38f*s,y,z+1.63f*k,.55f,4.47f,.095f,timber,Wood);
            }
            // Rotate a complete arch around its own axis into the side nave.
            auto start=m.vertices.size();
            arch(0,0,0,2.1f,2.25f,.47f,sand);
            for(auto j=start;j<m.vertices.size();++j){
                auto& p=m.vertices[j].pos;
                p=at(s*7.52f-(p.z-origin.z),p.y-origin.y,z+p.x-origin.x);
            }
        }
        for(int i=-2;i<=3;i++){
            float z=i*5-2.5f;
            post(s*7.5f,.21f,z,.34f,.26f,4.21f,pale,Stone,10);
            post(s*7.5f,0,z,.46f,.42f,.25f,bronze,Metal,10);
            post(s*7.5f,deck,z,.25f,.20f,5.62f,pale,Stone,10);
            slab(s*6.2f,0,z,.48f,1.15f,.46f,bronze,Metal);
            slab(s*6.2f,1.15f,z,.32f,.45f,.32f,lamp,Glow);
        }
        for(float z:{-7.f,-1.25f,4.5f}){
            float x=3.57f*s;
            table(x,z,2.82f,1.56f,.84f,timber);
            for(float dir:{-1.f,1.f}){
                float a=z+dir*1.36f;
                table(x,a,.64f,.56f,.48f,timber);
                slab(x,.48f,a+.25f*dir,.63f,.62f,.087f,cloth);
                slab(x-.42f,.846f,z+dir*.44f,.63f,.057f,.42f,pale,Page);
                for(int i=0;i<3;i++)
                    slab(x+.83f,.846f+i*.077f,z+dir*(.41f+i*.036f),.39f,.076f,.42f,i==1?cloth:0x984734,Page);
            }
            post(x,.84f,z,.059f,.048f,.49f,bronze);
            post(x,1.31f,z,.30f,.16f,.24f,0xf5bb62,Glow,10);
        }
        // Exterior buttresses and folded clerestory.
        for(int i=-2;i<=2;i++){
            slab(11.22f*s,0,i*5,.6f,9.58f,.8f,sand,Stone);
            if(i==0)slab(6.74f*s,1,13.05f,5.5f,7.31f,.19f,timber,Wood);
            slab(s*(6.74f+i*.99f),1.36f,13.17f,.84f,6.58f,.12f,0x416275,Windshield);
        }
        m.quad(at(11.68f*s,10.5f,-13.68f),at(11.68f*s,10.5f,13.68f),
               at(0,14,13.68f),at(0,14,-13.68f),copper,Roof);
        m.tri(at(-11,10.5f,13*s),at(11,10.5f,13*s),at(0,14,13*s),pale);
        plant(5.5f*s,0,-10.8f,2.18f);
        plant(4.4f*s,0,10.22f,2.56f);
    }
    for(int i=-2;i<=3;i++)slab(0,10.47f,i*5-2.5f,15,.19f,.24f,timber,Wood);
    for(float z:{-6.f,3.f}){
        post(0,6.51f,z,.06f,.06f,7.5f,bronze);
        post(0,6.1f,z,.29f,.44f,.46f,bronze,Metal);
        for(int i=0;i<10;i++){
            float a=i*pi/5;
            P arm{1.73f*std::cos(a),0,1.73f*std::sin(a)};
            m.beam(at(0,6.35f,z),at(0,6.09f,z)+arm,.084f,bronze);
            post(arm.x,6.09f,z+arm.z,.135f,.175f,.52f,lamp,Glow,8);
        }
    }
    level(0,0,22,26,0);
}
