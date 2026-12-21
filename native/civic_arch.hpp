#pragma once
// Included from urban.hpp after the shared Builder and its geometry tools.
namespace city::urban {
struct Civic {
    Builder& b;
    Mesh& m;
    P origin;
    static constexpr Ink pale=0xeee3cc, dark=0x263137, walnut=0x784731,
        bronze=0xbc8a49, sand=0xd5b893, copper=0x417873, lamp=0xe9c889;
    float random(float a,float c){return b.rng.between(a,c);}
    P at(float x,float y,float z)const{return origin+P{x,y,z};}
    P soil(float x,float z)const{return b.floor(origin.x+x,origin.z+z);}
    void slab(float x,float y,float z,float w,float h,float d,Ink ink,Material mat=Solid){
        m.box(at(x-w/2,y,z-d/2),at(x+w/2,y+h,z+d/2),ink,mat);
    }
    void post(float x,float y,float z,float r,float end,float h,Ink ink,Material mat=Stone,int n=16){
        b.drum(at(x,y,z),r,end,h,ink,mat,n);
    }
    // Terrain breaks are at x and z zero in each local frame.
    void pavement(float a,float c,float l,float r,Ink ink,Material mat,float h=.166f){
        if(a<0&&c>0){pavement(a,0,l,r,ink,mat,h);pavement(0,c,l,r,ink,mat,h);return;}
        if(l<0&&r>0){pavement(a,c,l,0,ink,mat,h);pavement(a,c,0,r,ink,mat,h);return;}
        b.patch(origin.x+a,origin.x+c,origin.z+l,origin.z+r,ink,mat,h);
    }
    void steps(float z,float span){
        for(int i=0;i<4;++i){
            float d=z+.19f+.38f*i;
            float y=(soil(0,d).y-origin.y+.03f)*(.25f*i);
            slab(0,-1,d,span+.39f*i,1+y,.38f,0xd9ccb5,Stone);
        }
    }
    // A frame with a real clear opening. Top spandrels are solids, not
    // dark paint on a continuous wall.
    void arch(float x,float y,float z,float r,float height,float depth,Ink ink){
        for(float s:{-1.f,1.f}){
            slab(x+s*(r+.20f),y,z,.40f,height+r+.4f,depth,ink,Stone);
            slab(x+s*(r+.20f),y+height-.14f,z,.59f,.16f,depth+.24f,pale,Stone);
        }
        auto edge=[&](int j){
            return at(x+r*std::cos(j*pi/20),y+height+r*std::sin(j*pi/20),z-depth*.5f);
        };
        for(int i=0;i<20;i++){
            P a=edge(i),c=edge(i+1),u=a,v=c;
            u.y=v.y=origin.y+y+height+r+.4f;
            m.prism(a,c,v,u,{0,0,depth},ink,Stone);
            P center=at(x,y+height,z);
            a.z=c.z=center.z;
            m.prism(a,c,center+(c-center)*(1+.26f/r),center+(a-center)*(1+.26f/r),
                    {0,0,depth*.5f+.11f},i%2?pale:sand,Stone);
        }
    }
    void cross(float x,float y,float z,float h){
        slab(x,y,z,.091f*h,h,.091f*h,bronze,Metal);
        slab(x,y+h*.636f,z,h*.64f,.094f*h,.1f*h,bronze,Metal);
    }
    void belfry(float x,bool dome){
        float top=19.f;
        slab(x,-1,-8,5,top+1,5,sand,Stone);
        for(float y:{.35f,9.f,14.f,18.57f})
            slab(x,y,-8,5.54f,.33f,5.54f,pale,Stone);
        for(float s:{-1.f,1.f}){
            slab(x+s*2.21f,0,-5.47f,.4f,18.64f,.53f,pale,Stone);
            slab(x+s*.88f,15,-5.47f,1.28f,2.62f,.12f,dark);
            for(int j=0;j<7;j++)slab(x+s*.88f,15+j*.36f,-5.35f,1.26f,.11f,.18f,walnut,Wood);
        }
        // Relief clock, twelve hour markers and tapered hands.
        P o=at(x,11.78f,-5.43f);
        for(int i=0;i<36;i++){
            auto atDial=[&](int k,float r,float z){
                return o+P{std::cos(k*pi/18)*r,std::sin(k*pi/18)*r,z};};
            m.tri(o,atDial(i,1.67f,0),atDial(i+1,1.67f,0),dark);
            m.beam(atDial(i,1.69f,0),atDial(i+1,1.69f,0),.13f,bronze);
            if(i%3==0)m.beam(atDial(i,1.24f,.06f),atDial(i,1.49f,.06f),.074f,pale);
        }
        m.beam(o+P{0,0,.09f},o+P{-.82f,.44f,.09f},.111f,pale);
        m.beam(o+P{0,0,.14f},o+P{.72f,1.06f,.14f},.09f,bronze);
        post(x,top,-8,2.52f,2.34f,1,pale,Stone,8);
        float rise=dome?4:8;
        float prev=2.4f;
        for(int i=1;i<=8;i++){
            float t=i*.125f;
            float next=dome?2.4f*std::cos(t*pi*.5f)+.54f*std::sin(t*2*pi):.11f+2.3f*(1-t)*(1-t);
            next=std::max(next,.14f);
            post(x,top+1+(i-1)*rise/8,-8,prev,next,rise/8,copper,Metal,12);prev=next;
        }
        cross(x,top+1+rise,-8,2.42f);
    }
    void chapel(){
        Ink facade=(b.style==Coastal||b.style==Tropical)?0xf1dba7:0xc69c7e;
        slab(0,-1,-17.4f,19,1,24.8f,0xc4ad92,Tile);
        steps(-5,6);
        for(float s:{-1.f,1.f}){
            slab(s*9.1f,0,-17.4f,.8f,12,24.8f,facade,Stone);
            slab(s*5.95f,0,-5.49f,6.3f,12,.98f,facade,Stone);
            for(int j=0;j<5;j++){
                float z=-12-j*4.f;
                slab(s*9.8f,-.9f,z,1,10,.87f,pale,Stone);
                slab(s*10.32f,-.9f,z,.58f,5,.99f,sand,Stone);
                slab(s*9.53f,3,z+1.8f,.23f,6,1.57f,0x31586a,Metal);
                slab(s*9.63f,5.46f,z+1.8f,.32f,.19f,1.63f,pale);
            }
            for(int j=0;j<7;j++){
                float z=-10-j*2.1f;
                slab(s*4.33f,.46f,z,5.5f,.16f,.58f,walnut,Wood);
                slab(s*4.33f,.48f,z+.27f,5.5f,.63f,.12f,walnut,Wood);
                for(float v:{-2.32f,2.32f})slab(s*4.33f+v,0,z,.18f,.46f,.51f,walnut,Wood);
            }
            // Recessed lancets and pilasters frame the west portal.
            for(float x:{3.56f,8.39f}){
                slab(s*x,0,-4.87f,.57f,11.8f,.51f,pale,Stone);
                for(float y:{.24f,5.36f,11.21f})
                    slab(s*x,y,-4.79f,.79f,.37f,.73f,sand,Stone);
            }
            slab(s*6.09f,.17f,-4.91f,4.15f,.51f,.36f,sand,Stone);
            for(float x:{5.33f,6.7f}){
                slab(s*x,2.03f,-4.963f,1.15f,6.86f,.126f,dark);
                slab(s*x,2.19f,-4.897f,.91f,6.52f,.054f,0x285873,Metal);
                slab(s*x,2.17f,-4.84f,.088f,6.56f,.084f,bronze,Metal);
                for(int j=0;j<5;++j)
                    slab(s*x,2.39f+1.41f*j,-4.83f,1.f,.076f,.072f,pale);
                slab(s*x,1.96f,-4.78f,1.25f,.19f,.47f,pale,Stone);
                m.tri(at(s*x-.59f,8.87f,-4.93f),at(s*x+.59f,8.87f,-4.93f),
                      at(s*x,10.01f,-4.93f),dark);
            }
            belfry(s*12,b.style==Desert||b.style==Tropical||b.style==Coastal);
        }
        slab(0,0,-29.51f,17.52f,12,.57f,facade,Stone);
        arch(0,0,-5.49f,2.4f,3.1f,.98f,facade);
        slab(0,5.9f,-5.49f,5.6f,6.1f,.98f,facade,Stone);
        slab(0,0,-26,6,1.08f,1.31f,pale,Stone);
        cross(0,1.08f,-26,5.3f);
        slab(0,.01f,-17,2.9f,.03f,20,0x8a3230);
        slab(0,11.81f,-17.35f,20,.38f,25.33f,pale,Stone);
        for(float s:{-1.f,1.f})
            m.quad(at(s*10,12.19f,-4.66f),at(s*10,12.19f,-30.1f),
                   at(0,17,-30.1f),at(0,17,-4.66f),0x945036,Roof);
        for(float z:{-4.74f,-30.f}){
            m.tri(at(-10,12.19f,z),at(10,12.19f,z),at(0,17,z),facade,Stone);
            for(float s:{-1.f,1.f})
                m.beam(at(s*10,12.19f,z),at(0,17,z),.33f,pale,Stone);
        }
        cross(0,17,-5,2.75f);
        P o=at(0,9,-4.91f);
        constexpr Ink hues[]={0x286588,0xb8433e,0x197a79,0xf5ad4c};
        for(int i=0;i<48;i++){
            auto v=[&](int k){return P{std::cos(k*pi/24),std::sin(k*pi/24),0};};
            m.tri(o,o+v(i)*2.38f,o+v(i+1)*2.38f,hues[i/2%4],Glow);
            for(float r:{.55f,1.41f,2.42f})
                m.beam(o+v(i)*r,o+v(i+1)*r,.16f,r>2?pale:dark,Stone);
            if(i%3==0)m.beam(o,o+v(i)*2.4f,.116f,dark);
        }
    }
    void fountain(){
        float y=soil(0,8).y-origin.y;
        post(0,y-.24f,8,4.81f,4.81f,.59f,pale,Stone,32);
        post(0,y+.35f,8,4.35f,4.35f,.067f,0x32a8ad,Water,48);
        post(0,y+.42f,8,1.32f,.39f,1.6f,sand);
        post(0,y+2.02f,8,.43f,2, .52f,pale,Stone,28);
        post(0,y+2.54f,8,.39f,.19f,1.4f,copper,Metal);
        for(int j=0;j<16;j++){
            auto jet=[&](float t){
                float a=j*pi/8,r=.09f+t*(j%2?3.4f:2.75f);
                return at(r*std::cos(a),y+3.88f+2*t-5.57f*t*t,8+r*std::sin(a));};
            for(int k=0;k<10;k++)m.beam(jet(k*.1f),jet((k+1)*.1f),.061f,0x9de1eb,Water);
        }
    }
    // Armillary monument. The rings have distinct inclinations.
    void armillary(float x,float z,float y,float scale){
        post(x,y,z,scale*.94f,scale*.48f,scale*.81f,dark,Stone,8);
        post(x,y+.81f*scale,z,.109f*scale,.09f*scale,1.48f*scale,bronze,Metal);
        P base=at(x,y+2*scale,z);
        for(int j=0;j<4;j++){
            float a=j*.84f;
            P u{std::cos(a),0,std::sin(a)},v{-u.z*.55f,.835f,u.x*.55f};
            auto arc=[&](float t){return base+(u*std::cos(t)+v*std::sin(t))*(scale*(.86f+.09f*j));};
            for(int k=0;k<36;k++)m.beam(arc(k*pi/18),arc((k+1)*pi/18),.046f*scale,j%2?bronze:copper);
        }
        b.drum(base-P{0,.21f*scale,0},.19f*scale,.34f*scale,.21f*scale,bronze,Metal,16);
        b.drum(base,.34f*scale,.19f*scale,.21f*scale,bronze,Metal,16);
    }
    // Original landscapes in low relief. Each ridge and the disk of the
    // sun are independently tessellated in the frame of the canvas.
    void canvas(float x,float y,float z,float w,float h){
        slab(x,y,z,w+.17f,h+.17f,.083f,dark,Wood);
        slab(x,y+.035f,z+.043f,w+.07f,h+.1f,.016f,bronze);
        static constexpr Ink sky[]={0xf4c881,0x9fb5cc,0xf3956a,0x8ad3c4};
        static constexpr Ink mountains[][4]={{0xae6d55,0xa03c27,0x844436,0x49263a},
            {0x637ba5,0x3e556d,0x174955,0x0e2539},{0x95707e,0x887073,0x465c54,0x1a3841}};
        auto rgb=mountains[b.rng.choose(3)];
        slab(x,y+.085f,z+.064f,w,h,.027f,b.rng.color(sky));
        auto map=[&](float a,float c,float d){return at(x+w*(a-.5f),y+.085f+h*c,z+d);};
        P o=map(random(.21f,.79f),.71f,.085f);
        for(int k=0;k<40;k++){
            auto v=[&](int i){return o+P{std::cos(i*pi/20),std::sin(i*pi/20),0}*(.161f*h);};
            m.tri(o,v(k),v(k+1),0xffe7b1);
        }
        for(int j=0;j<4;j++){
            float offset=random(0,10),d=.091f+.006f*j;
            auto height=[&](int i){
                return .57f-.13f*j+.096f*std::sin(.49f*i+offset)+random(-.06f,.07f);
            };
            float last=height(0);
            for(int k=0;k<20;k++){
                float a=k*.05f,c=a+.05f,t=height(k+1);
                m.quad(map(a,0,d),map(c,0,d),map(c,t,d),map(a,last,d),rgb[j]);last=t;
            }
        }
    }
    void plant(float x,float y,float z,float h){
        post(x,y,z,h*.15f,h*.21f,h*.35f,0xaf694a,Concrete,10);
        post(x,y+.35f*h,z,h*.18f,h*.18f,.012f,dark,Soil,10);
        P a=at(x,y+.356f*h,z);
        for(int i=0;i<14;i++){
            P u{std::cos(2.4f*i),0,std::sin(2.4f*i)},v{u.z,0,-u.x};
            P mid=a+(u*.29f+P{0,.49f,0})*h;
            P end=a+(u*random(.15f,.51f)+P{0,random(.13f,.72f),0})*h;
            m.quad(a,mid-v*(.07f*h),end,mid+v*(.07f*h),i%2?0x61933e:0x215943,Leaf);
        }
    }
    void gallery(){
        Ink stone=b.style==Pacific?0xd6cdba:0xf4ebda;
        slab(0,-1,0,27,1,22,0xc5b8a4,Tile);
        steps(11,5);
        slab(0,0,-10.8f,27,5.5f,.4f,stone);
        for(float s:{-1.f,1.f}){
            slab(7.6f*s,0,10.8f,11.6f,5.5f,.4f,stone);
            slab(13.28f*s,0,0,.44f,5.5f,21.2f,stone);
            for(int i=0;i<19;i++)
                slab(s*(2.36f+i*.59f),0,11.21f,.22f,5.51f,.65f,walnut,Wood);
            for(float z:{-5.f,2.f}){
                slab(s*7.5f,0,z,8.5f,3.65f,.32f,stone);
                for(float a:{-1.f,1.f})canvas(s*7.5f+2*a,.75f,z+.168f,3.32f,2.1f);
            }
            canvas(s*7.8f,.91f,-10.58f,4.68f,3.15f);
            for(float z:{-7.f,.2f,7.7f})plant(s*11.75f,0,z,1.58f);
            for(int k=-1;k<=1;k++){
                float x=s*6.2f,z=k*6.f+5;
                slab(x,.45f,z-3,2.91f,.11f,.8f,walnut,Wood);
                for(float d:{-1.f,1.f})slab(x+d,0,z-3,.33f,.45f,.63f,dark,Metal);
            }
        }
        canvas(0,.83f,-10.58f,6,3.65f);
        slab(0,3.9f,10.8f,3.6f,1.6f,.4f,stone);
        // Each roof panel can detach independently. The supporting
        // longitudinal joists stay with the gallery.
        for(unsigned panel=0;panel<8;panel++){
            size_t first=m.vertices.size();
            float x=(float(panel%4)-1.5f)*7,z=(float(panel/4)-.5f)*11.5f;
            slab(x,5.5f,z,7,.41f,11.5f,stone);
            m.motion(first,112+panel);
        }
        slab(0,4.29f,12.84f,7,.29f,3.89f,dark,Metal);
        for(int i=0;i<12;i++){
            float x=(i-5.5f)*2.26f;
            slab(x,5.14f,0,.18f,.36f,21.24f,walnut,Wood);
            if(i%2==0)slab(x,5.06f,0,.13f,.072f,19.2f,lamp,Glow);
        }
        armillary(0,-2.61f,0,1.28f);
        for(float s:{-1.f,1.f}){
            float x=3.14f*s;
            post(x,0,3.5f,.62f,.59f,.89f,pale,Stone,8);
            for(int j=0;j<38;j++){
                float a=s*j*.176f;
                P u{std::sin(a)*.59f,0,std::cos(a)*.59f};
                P o=at(x,.94f+j*.061f,3.5f);
                m.beam(o-u,o+u,.058f,j%4?copper:bronze);
            }
        }
    }
    void table(float x,float z,float w,float d,float h,Ink ink){
        slab(x,h-.08f,z,w,.08f,d,ink,Wood);
        for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})
            slab(x+s*(w*.5f-.072f),0,z+t*(d*.5f-.062f),.069f,h-.08f,.069f,walnut,Wood);
    }
    void home(){
        Ink accent=b.style==Alpine?0x8e3d2d:b.style==Tropical?0x286867:0x456776;
        slab(0,-1,0,18,1,14,0xad7748,Wood);
        steps(7,3.4f);
        slab(0,0,-6.88f,18,3.46f,.24f,pale);
        slab(0,0,-.92f,5.93f,3.45f,.19f,accent);
        canvas(0,.84f,-.817f,3.63f,1.97f);
        for(float s:{-1.f,1.f}){
            slab(7*s,0,-.92f,3.7f,3.46f,.19f,pale);
            slab(4.05f*s,2.63f,-.92f,2.2f,.84f,.19f,pale);
            slab(5.125f*s,0,6.88f,7.75f,3.46f,.24f,pale);
            slab(1.33f*s,0,6.86f,.2f,2.74f,.39f,walnut,Wood);
            slab(8.87f*s,0,0,.26f,.84f,13.52f,pale);
            slab(8.87f*s,2.74f,0,.26f,.72f,13.52f,pale);
            for(int k=-4;k<=4;k++)slab(8.87f*s,.84f,k*1.6f,.22f,1.9f,k%2?.12f:.32f,walnut,Wood);
            slab(8.87f*s,2.24f,0,.24f,.077f,13.52f,walnut,Wood);
            slab(8.79f*s,.78f,0,.58f,.096f,13.52f,walnut,Wood);
            plant(s*3.11f,0,.09f,1.41f);
            plant(s*7.67f,0,5.81f,1.79f);
            canvas(s*4.4f,1.31f,-6.74f,2.81f,1.56f);
            // Folded paper blinds along the side windows.
            for(int k=-3;k<=3;++k){
                float z=k*1.6f;
                m.hang(at(8.46f*s,2.71f,z-.27f),at(8.46f*s,2.71f,z+.27f),accent,Cardstock::Curtain);
            }
            // Pendant above lounge and dining table.
            post(3.45f*s,2.41f,2.56f,.027f,.027f,1.05f,dark,Metal,8);
            post(3.45f*s,2.21f,2.56f,.39f,.115f,.2f,bronze,Metal);
            post(3.45f*s,2.13f,2.56f,.23f,.24f,.079f,lamp,Glow);
        }
        slab(0,2.65f,6.88f,2.52f,.81f,.24f,pale);
        slab(0,0,-3.89f,.17f,3.46f,5.73f,pale);
        slab(0,3.46f,0,18.94f,.25f,14.83f,pale);
        Builder::Lot{m,origin.x,origin.z-7,0,1}.hip(18,14,origin.y+3.71f,random(2.1f,3.66f),3.77f,b.style==Alpine?0x545d66:0xab5740);
        // Living area, sofa, rug, shelving and books.
        slab(-1.82f,.003f,2.59f,4.73f,.014f,3.48f,0x873c32,Rug);
        for(float s:{-1.f,1.f}){
            slab(-1.82f,.017f,2.59f+s*1.61f,4.5f,.008f,.09f,sand);
            slab(-3.6f,.24f,2.59f+s*1.66f,1.12f,.44f,.21f,accent);
        }
        slab(-3.6f,.08f,2.59f,1.11f,.21f,3.41f,walnut,Wood);
        slab(-4,.18f,2.59f,.26f,.82f,3.38f,accent);
        for(int k=-1;k<=1;k++)slab(-3.49f,.29f,2.59f+k, .89f,.21f,.97f,accent);
        table(-1.81f,2.59f,.85f,1.88f,.47f,walnut);
        plant(-1.81f,.47f,2.21f,.36f);
        // Little pop-up atlas. Paired folios, lifted leaves and a folded
        // sailboat that stands up along the spine.
        slab(-1.78f,.473f,3.03f,.64f,.021f,.47f,copper);
        for(float s:{-1.f,1.f}){
            auto page=[&](float x,float y,float z){return at(-1.78f+s*x,.496f+y,3.03f+z);};
            slab(-1.78f+s*.151f,.494f,3.03f,.298f,.036f,.445f,sand);
            for(int k=0;k<3;k++){
                float h=.045f+.023f*k;
                m.quad(page(0,.036f,-.22f),page(.297f,h,-.22f),
                       page(.297f,h,.22f),page(0,.036f,.22f),pale,Page);
            }
            m.tri(page(0,.074f,.05f),page(.136f,.074f,.05f),
                  page(.013f,s<0?.274f:.204f,0),s<0?0xcc432b:0xfbb945);
            m.quad(page(0,.043f,.045f),page(.107f,.06f,.045f),
                   page(.16f,.083f,.05f),page(0,.083f,.05f),copper);
        }
        for(int i=0;i<7;i++){
            float y=i*.37f;
            slab(-6.69f,y,-.55f,3.23f,.052f,.43f,walnut,Wood);
            if(i<6)for(int j=0;j<32;j++){
                constexpr Ink books[]={0xda773c,0xf5d9aa,0x294d71,0x436b54,0x9c4432};
                slab(-8.12f+j*.092f,y+.052f,-.55f,.084f,random(.19f,.305f),.32f,b.rng.color(books));
            }
        }
        for(float x:{-8.25f,-5.13f})slab(x,0,-.55f,.09f,2.59f,.46f,walnut,Wood);
        table(3.74f,2.63f,1.38f,2.54f,.84f,walnut);
        plant(3.74f,.84f,2.63f,.52f);
        for(float s:{-1.f,1.f})for(int j=-1;j<=1;j++){
            float z=2.63f+.84f*j;
            table(3.74f+s*1.03f,z,.5f,.54f,.47f,sand);
            slab(3.74f+s*1.24f,.47f,z,.071f,.51f,.54f,walnut,Wood);
        }
        // Separate bedroom and kitchen.
        slab(-4.49f,0,-5.38f,2.7f,.34f,2.71f,walnut,Wood);
        slab(-4.49f,.34f,-5.38f,2.63f,.26f,2.64f,pale);
        slab(-4.49f,.6f,-4.89f,2.67f,.096f,1.73f,accent);
        for(float s:{-1.f,1.f}){
            slab(-4.49f+s*.67f,.6f,-6.17f,1.17f,.17f,.66f,pale);
            table(-4.49f+s*1.85f,-6.19f,.81f,.68f,.62f,walnut);
        }
        for(int k=0;k<8;k++){
            float x=1.28f+.85f*k;
            slab(x,0,-6.28f,.84f,.91f,.89f,accent);
            slab(x,.76f,-5.81f,.41f,.036f,.069f,bronze,Metal);
        }
        slab(4.26f,.91f,-6.26f,7,.09f,.96f,pale,Stone);
        for(float x:{3.56f,4.21f})post(x,1,-6.25f,.26f,.26f,.036f,dark,Metal);
        table(4.11f,-3.87f,3.71f,.93f,.97f,walnut);
    }
    // Nearby trees use a dedicated random stream so adding branches never
    // moves a building. Each frond and twig is visible in silhouette.
    void specimen(float x,float z,float h,unsigned seed){
        Dice rng{seed};
        P root=soil(x,z);
        Ink bark=0x64472f;
        bool palm=b.style==Tropical||b.style==Desert;
        constexpr Ink palette[]={0x375731,0x3d632d,0x416b36,0x52703a,0x678349,0x395f33};
        auto radial=[](float a){return P{std::cos(a),0,std::sin(a)};};
        float lean=rng.between(0,6.28f);
        auto trunk=[&](float t){return root+P{0,h*t*.73f,0}+radial(lean)*(.045f*h*t*t);};
        for(int i=0;i<7;++i){
            auto p=trunk(i/7.f),q=trunk((i+1)/7.f);
            m.beam(p,q,h*(.043f-.0028f*i),bark,Wood);
            if(palm)m.beam(p,p+(q-p)*.08f,h*(.046f-.0028f*i),0x856141,Wood);
            if(i<4)m.beam(root+P{0,.55f,0},root+radial(i*1.74f)*.66f,.14f,bark,Wood);
        }
        if(palm){
            for(int i=0;i<13;++i){
                P d=radial(i*2.39996f+lean),u={-d.z,0,d.x};
                float lift=rng.between(.20f,.38f);
                auto tip=[&](float t){
                    return trunk(1)+d*(t*h*.30f)+P{0,h*t*(lift-.35f*t),0};
                };
                for(int j=0;j<13;++j){
                    float t=(j+.5f)/13.f;
                    P a=tip(t-.03846f),c=tip(t+.03846f);
                    P span=u*.025f;
                    m.quad(a-span,a+span,c+span,c-span,0x66733b,Leaf);
                    for(float side:{-1.f,1.f}){
                        P l=tip(t)+d*(h*.054f)+u*(side*h*.076f*std::sin(t*pi))-P{0,h*.043f,0};
                        m.tri(a,c,l,rng.color(palette),Leaf);
                    }
                }
            }
        }else{
            for(int j=0;j<12;++j){
                float angle=j*2.4f+lean;
                P p=trunk(.42f+.045f*j);
                P q=p+radial(angle)*(h*rng.between(.084f,.20f))+P{0,.14f*h,0};
                m.beam(p,q,.098f,bark,Wood);
                for(int i=0;i<3;++i){
                    P r=q+radial(angle+(i-1)*1.1f)*(h*.095f)+P{0,.093f*h,0};
                    m.beam(q,r,.048f,bark,Wood);
                    for(int k=0;k<10;++k){
                        auto axis=radial(2.4f*k+angle);
                        P l=axis*rng.between(.19,.57),s={-l.z,.16f,l.x};
                        P a=r+axis*rng.between(.03f,.46f)+P{0,rng.between(-.34,.38),0};
                        m.quad(a-l,a+s*.73f,a+l,a-s*.73f,rng.color(palette),Leaf);
                    }
                }
            }
        }
    }
    void build(){
        bool square=origin.z==0, house=origin.x>0;
        if(square){
            pavement(-23,23,-31,33,0xcfb79b,Tile);
            pavement(-5,5,-4,33,0x9f7d61,Tile,.185f);
            // The chapel extends over a longer slope than the small plots.
            origin.y+=.39f;
            chapel();
            fountain();
            armillary(16,15,soil(16,15).y-origin.y,2.68f);
        }else if(house){
            pavement(-2.39f,2.39f,7,35,0xb88d60,Soil);
            pavement(-31,31,21,25,0xab8461,Soil,.187f);
            home();
        }else{
            origin.y+=.09f;
            pavement(-18,18,-16,18,0xd8c8b3,Tile);
            pavement(-4,4,18,35,0xbdafa8,Tile);
            gallery();
        }
        for(float s:{-1.f,1.f}){
            for(int j=0;j<7;j++){
                float x=s*random(25,29),z=-27+j*8.5f;
                if(house&&z>20)continue;
                float h=random(6,13);
                if(j==3||j==5)specimen(x,z,h,b.rng());
                else b.tree(origin.x+x,origin.z+z,h,true);
                for(int i=0;i<3;i++){
                    P p=soil(x+random(-2,2),z+random(-2,2));
                    float size=random(.26f,.94f);
                    P apex=p+P{size*.17f,size*.71f,-size*.24f};
                    auto flank=[&](int n){
                        float angle=n*2*pi/7;
                        return P{size*std::cos(angle),0,size*.62f*std::sin(angle)};
                    };
                    P rim[7];
                    for(int n=0;n<7;++n)rim[n]=p+flank(n)*random(.48f,.91f)+P{0,size*random(.17f,.51f),0};
                    for(int n=0;n<7;++n){
                        m.tri(rim[n],rim[(n+1)%7],apex,0x88817a,Stone);
                        m.quad(rim[n],rim[(n+1)%7],p+flank(n+1)-P{0,.25f,0},p+flank(n)-P{0,.25f,0},0x777570,Stone);
                    }
                }
            }
            for(int j=0;j<5;j++){
                float x=s*(square?18:8),z=19+3*j;
                plant(x,soil(x,z).y-origin.y,z,random(.82f,1.66f));
            }
            for(float z:{12.f,26.f}){
                float x=13*s,y=soil(x,z).y-origin.y+.019f;
                for(int j=0;j<4;j++){
                    slab(x,y+.45f,z+.16f*j,2.95f,.057f,.14f,walnut,Wood);
                    slab(x,y+.56f+j*.147f,z+.59f,2.95f,.12f,.048f,walnut,Wood);
                }
                for(float t:{-1.f,1.f}){
                    slab(x+t,-1,z+.29f,.117f,1.46f+y,.62f,dark,Metal);
                    slab(x+t,y+.36f,z+.55f,.111f,.68f,.085f,dark,Metal);
                }
            }
        }
    }
};
} // namespace city::urban
