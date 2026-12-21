// Hand-cut print. Distances in sheet space, filtered at the projected
// pixel size. The two triangles of a quad share one outer silhouette.
vec3 blockPrint(vec3 dye,vec2 q,vec2 fw){
    const vec3 cream=vec3(1.,.843,.52), blue=vec3(.009,.041,.085);
    float w=max(.001,max(fw.x,fw.y));
    float x=q.x-.5;
    vec2 h=vec2(x,(q.y-.39)*1.48);
    float r=length(h);
    vec3 print=mix(dye,cream,1.-smoothstep(.295-w,.295+w,r));
    print=mix(print,vec3(.99,.336,.072),1.-smoothstep(.238-w,.238+w,r));
    float ridge=.49-.22*abs(x)+.04*sin(13.*x+.2);
    if(q.y>ridge)print=blue;
    float sail=panel(vec2(x+.04,q.y-.435),vec2(.006,.14),fw);
    sail=max(sail,step(.0,x+.04)*step(x+.04,.69*(q.y-.297))*step(q.y,.522));
    sail=max(sail,step(x,-.062)*step(-x-.062,.70*(q.y-.373))*step(q.y,.522));
    float sea=q.y+.017*sin(x*15.+q.y*11.);
    float waves=periodic(sea,.061,.012,w)*smoothstep(.51,.63,q.y);
    print=mix(print,cream,sat(sail+waves));
    float line=panel(q-.5,vec2(.448,.464),fw)-panel(q-.5,vec2(.43,.452),fw);
    print=mix(print,cream,line);
    return mix(print,dye,smoothstep(.042,.17,w));
}
void printStock(inout vec3 base,inout vec3 emit,vec2 fw,vec2 dp,float foot,
                float light,float day,float seed){
    vec2 q=sheet.xy;
    float size=max(fw.x,fw.y);
    if(mat==20u||mat==27u){
        // Alternate the harbour linocut with mountain and record prints.
        vec2 t=q-.5;
        if(mat==20u||seed<.32)base=blockPrint(base,q,fw);
        else if(seed<.67){
            vec3 sun=vec3(1.,.65,.23);
            vec2 centre=t-vec2(.197,.12);
            base=mix(base,sun,1.-smoothstep(.148-size,.148+size,length(centre)));
            for(int i=0;i<3;i++){
                float f=float(i);
                float y=.09+.123*sin(9.*t.x+f*4.)-.135*f;
                vec3 hill=mix(vec3(.6,.24,.11),vec3(.014,.057,.073),f*.5);
                base=mix(base,hill,smoothstep(y-size,y+size,t.y));
            }
        }else{
            float r=length(t);
            vec3 disk=vec3(.017,.01,.038)+.031*periodic(r,.045,.018,size);
            base=mix(base,disk,1.-smoothstep(.423-size,.423+size,r));
            base=mix(base,vec3(.97,.39,.11),1.-smoothstep(.143-size,.143+size,r));
            base=mix(base,vec3(.94,.82,.56),1.-smoothstep(.036-size,.036+size,r));
        }
    }
    if(mat==21u||mat==24u||mat==22u){
        float pleat=mat==22u?5.:9.;
        float stripe=periodic(q.x*pleat,2.,.76,fw.x*pleat);
        float trim=panel(vec2(0.,q.y-.83),vec2(1.,.033),fw);
        base=mix(base,vec3(.98,.796,.499),max(stripe,trim)*.93);
        base*=.89+.15*cos(q.x*pleat*6.283)*(1.-smoothstep(.02,.12,size));
    }
    if(mat==29u){
        float type=periodic(q.y,.073,.016,fw.y)*panel(q-.5,vec2(.34,.36),fw);
        base*=1.-type*.72;
    }
    if(mat==30u){
        float rule=panel(q-.5,vec2(.438,.433),fw)-panel(q-.5,vec2(.428,.423),fw);
        vec2 grid=abs(fract((q-.5)*vec2(9.,7.))-.5);
        float weave=stripe(grid.x+grid.y-.35,.047,9.*(fw.x+fw.y));
        base=mix(base,vec3(.88,.45,.166),sat(.86*rule+.38*weave));
    }
    if(mat==25u){
        float belt=periodic(q.y-.88,1.,.042,fw.y);
        base*=.83+.27*smoothstep(.37,.4,q.y);
        base=mix(base,vec3(.99,.753,.40),.64*belt);
    }
    if(mat==26u){
        float streak=periodic(q.x+.21*q.y,.81,.155,fw.x+.21*fw.y);
        base=mix(vec3(.012,.054,.101),vec3(.112,.288,.415),q.y);
        emit+=vec3(.18,.34,.42)*streak*day*.69;
    }
    if(foot<.13){
        // Fibres stay fixed to moving props. Fade short strokes before
        // undersampling, especially on a road approaching the horizon.
        vec2 st=mat>=20u?q:uv;
        float stain=cloudlet(st*3.6+seed);
        float fibres=cloudlet(st*vec2(14.,83.)+stain);
        float hatch=periodic(st.x+.58*st.y+.012*stain,.039,.008,dp.x+.58*dp.y);
        float fade=1.-smoothstep(.007,.05,foot);
        base*=1.+.17*stain+fade*(.23*fibres-.28*hatch*(1.-light));
    }
    if(sheet.z<.5||size>.23||mat==5u||mat==7u||mat==8u||mat==10u||mat==17u)return;
    vec2 edge=min(q,1.-q);
    vec2 pixels=edge/fw;
    float d=min(pixels.x,pixels.y);
    float weight=(1.-smoothstep(.045,.20,size))*(mat==6u?.57:1.);
    if(d>4.)return;
    float fibre=cloudlet(q*61.);
    float bevel=1.-smoothstep(.32,1.32,d+.35*fibre);
    float ink=stripe(d-1.58,.59,1.);
    float fold=1.-smoothstep(1.4,3.4,d);
    base*=1.-weight*(.58*ink+.14*fold);
    emit*=1.-weight*ink*.65;
    vec3 core=vec3(.98,.762,.453)*(1.+fibre*.36);
    base=mix(base,core,weight*bevel*.79);
    emit+=weight*bevel*core*(.013+.106*day);
}
