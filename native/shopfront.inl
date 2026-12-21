// Local u is across the shop, v runs inward from the real door.
// Keep a central lane through both rooms even in the narrowest parcel.
inline void Builder::fitOut(Lot lot,float w,float d,float base,Ink paint,Ink trim,Dice plan,bool rich){
    constexpr Ink wood=0x955536, ebony=0x372e36, ivory=0xffebcd, brass=0xd59d51;
    constexpr Ink dyes[]={0x126563,0x963d37,0x284065,0xc05b37,0x45573c,0x88607a};
    const float r=w*.5f, side=plan.choose(2)?1.f:-1.f;
    const float split=d*plan.between(.54f,.67f), bay=std::clamp(r*plan.between(.47f,.59f),2.55f,r-2.25f), x=side*bay;
    int type=plan.choose(8);
    if(rich){
        unsigned seen=0;
        for(auto& s:m.shops)if(s.rich)seen|=1u<<s.kind;
        while(seen!=255u && (seen&(1u<<type)))type=(type+1)%8;
    }
    Ink accent=plan.color(dyes),plaster=plan.choose(2)?0xeee1c9:0xf1d9bd;
    auto pt=[&](float u,float y,float z){return lot.at(u,base+y,z);};
    auto part=[&](float u,float y,float z,float a,float h,float c,Ink rgb,Material mat=Solid){
        lot.block(u,base+y,z-c*.5f,a,h,c,rgb,mat);
    };
    auto shelf=[&](float u,float z,float width,float height){
        part(u,0,z,width,height,.34f,wood,Shelves);
        for(float y=0;y<height+.02f;y+=.4f)part(u,y,z-.035f,width+.08f,.048f,.45f,wood,Wood);
        for(float s:{-1.f,1.f})part(u+s*width*.5f,0,z,.081f,height,.42f,wood,Wood);
    };
    auto table=[&](float u,float z,float a,float b,float h){
        part(u,h-.09f,z,a,.09f,b,wood,Wood);
        for(float s:{-1.f,1.f})part(u+s*a*.39f,0,z,.081f,h-.09f,b*.83f,ebony);
    };
    auto chair=[&](float u,float z,float dir){
        table(u,z,.56f,.5f,.47f);
        part(u,.46f,z+.22f*dir,.56f,.54f,.065f,accent);
    };
    auto sprig=[&](float u,float z,float y){
        part(u,y,z,.34f,.36f,.34f,0xca6944);
        for(int i=-2;i<=2;i++){
            P a=pt(u,y+.35f,z),b=pt(u+i*.22f,y+1.25f-.19f*std::abs(i),z+.13f*(i%2));
            P e{.09f,.022f,.08f};
            m.tri(a,b+e,b-e,i%2?0x428063:0x809c47,Solid);
        }
    };
    m.shops.push_back({pt(0,0,0),lot.dx,lot.dz,type,plan.state,r,d,split,x,rich});
    // Side returns and transom. Leave both display bays open above their sills.
    part(0,0,d-.10f,w,3.15f,.20f,plaster);
    part(0,2.68f,.13f,w,.47f,.26f,paint);
    part(0,3.10f,d*.5f,w,.10f,d,ivory);
    for(float s:{-1.f,1.f}){
        part(s*(r-.10f),0,d*.5f,.2f,3.13f,d-.42f,plaster);
        part(s*(r-.37f),0,.135f,.74f,2.68f,.27f,paint);
        part(s*(r+1)*.5f,0,.12f,r-1,.65f,.24f,paint);
        part(s*(r+1)*.5f,.65f,.08f,r-1,.081f,.53f,trim);
        part(s*1.10f,0,.094f,.2f,2.68f,.34f,wood,Wood);
        part(s*(r+1)*.5f,.73f,.11f,.082f,1.95f,.17f,wood,Wood);
        part(s*(r+1)*.5f,2.22f,.11f,r-1.37f,.07f,.16f,wood,Wood);
        if(rich)m.hang(pt(s*(r-.80f),2.63f,.37f),pt(s*(r-1.36f),2.63f,.37f),accent,Cardstock::Curtain);
        part(s*(r+1)*.5f,0,split,r-1.3f,3.1f,.15f,plaster);
        part(s*(r+1)*.5f,0,split-.10f,r-1.3f,.19f,.08f,wood);
    }
    part(0,2.46f,split,2.36f,.64f,.15f,wood);
    part(0,2.64f,-.15f,2.9f,.39f,.22f,accent);
    part(0,2.69f,-.27f,2.69f,.032f,.027f,brass);
    for(float z:{split*.54f,(split+d)*.5f}){
        part(0,2.73f,z,.03f,.37f,.03f,ebony);
        part(0,2.61f,z,.85f,.12f,.5f,brass);
        part(0,2.56f,z,.73f,.05f,.42f,0xffdf99,Glow);
    }
    float z=split*.5f;
    part(x,.007f,z,2.96f,.02f,3.95f,accent,Rug);
    // A second room behind the partition, with a clear central passage.
    if(type==0||type==4){
        part(x,0,d-1.48f,2.12f,.41f,2.32f,wood,Wood);
        part(x,.41f,d-1.48f,2.12f,.24f,2.32f,ivory);
        part(x,.65f,d-1.96f,2.14f,.096f,1.3f,accent);
        for(float s:{-.5f,.5f})part(x+s,.66f,d-.73f,.89f,.16f,.5f,ivory);
    }else{
        table(x,d-1.05f,2.36f,.94f,.91f);
        part(x,.91f,d-1.18f,1.1f,.69f,.15f,ebony);
        part(x,.94f,d-1.09f,.99f,.59f,.04f,0x4a777a);
        chair(x,d-2.09f,-1);
    }
    part(-x,0,d-.66f,2.39f,2.36f,.8f,wood,type%2?Shelves:Wood);
    if(type==0||type==1){ // lounge or tailor
        part(x,.06f,z+1,2.73f,.43f,.92f,accent);
        part(x,.48f,z+1.38f,2.73f,.56f,.16f,accent);
        for(float s:{-1.f,1.f}){
            part(x+1.26f*s,.48f,z+1,.21f,.21f,.93f,accent);
            part(x+.53f*s,.49f,z+.92f,1.02f,.11f,.69f,ivory);
        }
        table(x,z-.65f,1.67f,.83f,.51f);
        part(x,.51f,z-.65f,.46f,.034f,.32f,ebony);
        part(x,.54f,z-.49f,.46f,.30f,.03f,ebony);
        part(x,.57f,z-.51f,.40f,.24f,.014f,0x518391);
        if(type==1){
            part(-x,1.95f,z,2.44f,.05f,.046f,brass);
            for(float s:{-1.f,1.f})part(-x+1.2f*s,0,z,.05f,1.95f,.046f,ebony);
            for(int i=-2;i<=2;i++){
                float a=-x+.45f*i;
                Ink cloth=plan.color(dyes);
                part(a,1.76f,z,.035f,.19f,.04f,brass);
                part(a,.66f,z,.36f,1.11f,.47f,cloth);
                for(float s:{-1.f,1.f})
                    m.beam(pt(a,1.68f,z),pt(a+.18f*s,1.27f,z-.18f),.12f,cloth,Solid);
                part(a,1.52f,z-.24f,.054f,.26f,.025f,ivory);
                for(int j=0;j<3;j++)part(a,1.3f-.16f*j,z-.24f,.039f,.046f,.03f,brass);
            }
            table(-x,z-1.43f,2.14f,.92f,.87f);
            part(-x,.87f,z-1.43f,.78f,.06f,.41f,ebony);
            part(-x+.23f,.93f,z-1.43f,.23f,.47f,.25f,ivory);
            part(-x,1.32f,z-1.43f,.72f,.15f,.25f,ivory);
            part(-x-.25f,.95f,z-1.43f,.032f,.37f,.05f,brass);
        }else shelf(-x,split-.32f,2.48f,2.4f);
    }else if(type==2||type==3){ // café or reading room
        for(float a:{x,-x}){
            table(a,z,1.5f,.94f,.84f);
            chair(a,z-1,-1);chair(a,z+1,1);
            part(a,.84f,z,.42f,.056f,.31f,ivory,Page);
            part(a+.43f,.84f,z,.17f,.19f,.17f,accent);
        }
        if(type==3)shelf(x,split-.32f,2.67f,2.4f);
        else{
            float back=split-.67f;
            part(x,0,back,2.98f,1.14f,.87f,accent,Wood);
            part(x,1.14f,back,3.03f,.069f,.91f,ivory);
            part(x,1.21f,back,1.09f,.64f,.48f,ebony);
            part(x,1.54f,back-.29f,1.1f,.26f,.22f,brass);
            for(int i=-1;i<=1;i++){
                drum(pt(x+.33f*i,1.21f,back-.32f),.075f,.084f,.137f,ivory,Solid,8);
                drum(pt(x+.33f*i,1.38f,back-.32f),.037f,.041f,.16f,ebony,Metal,6);
            }
            for(float s:{-1.f,1.f})for(int j=0;j<3;++j)
                drum(pt(x+s*.96f,1.21f+.099f*j,back),.14f,.18f,.099f,ivory,Solid,8);
        }
    }else if(type==4||type==5){ // painter or exhibition
        for(float a:{x,-x}){
            for(float s:{-1.f,1.f})m.beam(pt(a+s*.83f,0,z),pt(a+s*.27f,2.35f,z+.35f),.075f,wood,Wood);
            part(a,.65f,z,1.53f,1.36f,.12f,brass);
            part(a,.71f,z-.07f,1.42f,1.24f,.03f,plan.color(dyes),Poster);
            part(a,.60f,z-.04f,1.7f,.068f,.37f,wood);
        }
        if(type==4){table(-x,split-1,2.61f,.96f,.84f);chair(-x,split-2,-1);}
        else for(float a:{x,-x})part(a,1.01f,split-.15f,2.64f,1.58f,.08f,accent,Poster);
    }else{ // plant shop or record shop
        for(float a:{x,-x}){
            table(a,z,2.66f,1.37f,.81f);
            for(int j=-1;j<=1;j++){
                if(type==6)sprig(a+j*.91f,z,.81f);
                else{
                    part(a+j*.85f,.81f,z,.78f,.28f,1.2f,wood,Wood);
                    part(a+j*.85f,1.09f,z,.66f,.52f,.54f,plan.color(dyes),Poster);
                }
            }
        }
    }
    // The main display is framed from the entrance. Vary the wall treatment,
    // the service station and the stock by address, with a shared accent dye.
    if(rich){
        float u=x, rear=split-.2f;
        for(float s:{-1.f,1.f}){
            part(s*(r-.24f),0,z,.083f,.79f,split-.47f,wood,Wood);
            part(s*(r-.29f),.79f,z,.14f,.078f,split-.46f,brass);
            part(s*(r-.28f),2.9f,z,.15f,.2f,split-.32f,wood,Wood);
            for(int k=0;k<3;k++)
                part(s*(r-.30f),.86f,(k+.5f)*split/3,.089f,2.06f,.12f,wood,Wood);
        }
        if(type!=3&&type!=5){
            float a=plan.between(1.4f,2.42f);
            part(u,1.29f,rear,a+.16f,1.24f,.13f,wood,Wood);
            part(u,1.37f,rear-.07f,a,1.08f,.032f,plan.color(dyes),Poster);
            part(u,2.62f,rear-.14f,.83f,.056f,.26f,brass);
            part(u,2.58f,rear-.14f,.67f,.03f,.12f,0xffc370,Glow);
        }
        if(type==0||type==4){
            // Side console, drawers, two rows of books and a framed monitor.
            float a=side*(r-.62f);
            part(a,0,z,.61f,.61f,3.7f,wood,Wood);
            part(a,.6f,z,.68f,.067f,3.85f,ivory);
            for(int k=-1;k<=1;k++){
                part(a-side*.32f,.12f,z+k*1.19f,.06f,.39f,1.1f,accent);
                part(a-side*.36f,.36f,z+k*1.19f,.05f,.04f,.28f,brass);
            }
            part(a,1.09f,z,.11f,1.39f,2.27f,ebony);
            part(a-side*.062f,1.16f,z,.022f,1.25f,2.13f,0x20334b);
            for(int k=0;k<4;k++)part(a,.67f+.067f*k,z-1.44f,.46f,.067f,.32f,plan.color(dyes),Page);
        }else{
            float a=side*(r-.58f);
            part(a,0,z,.5f,.76f,split*.63f,accent,Wood);
            for(int k=-1;k<=1;k++){
                float b=z+k*1.49f;
                part(a,1.5f,b,.38f,.065f,1.37f,wood,Wood);
                if(type==6){sprig(a,b,.76f);sprig(a,b,1.54f);}
                else if(type==1||type==4||type==5||type==7){
                    part(a,1.56f,b,.072f,.77f,.82f,plan.color(dyes),Poster);
                    part(a,.77f,b,.36f,.45f,1.3f,wood,Shelves);
                }else{
                    part(a,1.54f,b,.34f,.78f,1.34f,wood,Shelves);
                    for(int j=-1;j<=1;j++)part(a,.76f,b+.35f*j,.19f,.25f,.18f,plan.color(dyes));
                }
            }
        }
        if(type==6||type==0||type==1)sprig(side*1.55f,split-.7f,0);
        // Pool of pendant light above the work area.
        part(x,2.44f,z,.042f,.66f,.042f,ebony);
        part(x,2.29f,z,.75f,.16f,.58f,accent);
        part(x,2.25f,z,.63f,.04f,.5f,0xffd883,Glow);
    }
    if(rich){
        sprig(-x,1,0);
        if(type!=4)for(int i=0;i<4;i++)
            part(-x+.037f*i,.18f*i,split-1.1f,.56f,.18f,.58f,plan.color(dyes),Page);
        for(float s:{-1.f,1.f})
            part(s*bay,1.02f,d-.24f,1.55f,1.47f,.07f,plan.color(dyes),Poster);
    }
}
