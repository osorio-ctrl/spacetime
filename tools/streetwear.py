"""Cut-and-sew patterns for the cat pullover and the cropped oak jacket."""
from tailoring import *
from math import exp

ink=0x2b2321
gold=0xffdf9a
ivory=0xf8e0bd
lime=0xffec21
pink=0xe61549

def relief(m,xyz,outline,color,group=0,flex=0):
    # Triangle fans with a small bevel around the centre.
    x,y,z=xyz
    def pt(u,v):
        a,b=outline[round(u*len(outline))%len(outline)]
        return x+a*v,y+b*v,z+.0015*(1-v)
    m.grid(len(outline),2,lambda u,v:pt(u,.01+.99*v),color,group,flex,True)

def cat(m,x,y,z,s,color,group=0):
    m.ball((x,y,z),(s,.72*s,.16*s),color,group,n=24)
    for d in (-1,1):
        relief(m,(x+d*.57*s,y+.48*s,z+.025*s),[(-.37*s,-.27*s),(.38*s,-.27*s),(d*.31*s,.69*s)],color,group)
        m.ball((x+d*.40*s,y+.055*s,z+.16*s),(.067*s,.13*s,.035*s),0x1d1616 if color==pink else ivory,group,n=8)
        for j in range(2):
            m.tube([(x+d*(.70+.47*u)*s,y+(-.18+.19*j+.045*u)*s,z+.128*s) for u in (0,.5,1)],s*.022,ink,group,n=6)
        m.tube([(x+d*u*.32*s,y+s*(-.165-.11*sin(pi*u)),z+.16*s) for u in np.linspace(0,1,6)],s*.027,0x171318 if color==pink else gold,group,n=6)

def shorts(m,oak):
    base=0x382b24 if oak else 0x988275
    edge=0x885e43 if oak else 0x67544a
    # A closed waistband and two tailored leg openings.
    m.loft([(1.054,.095,.081,.018),(1.009,.118,.091,.017),(.97,.145,.103,.015),
            (.937,.161,.107,.012),(.902,.166,.105,.012),(.887,.171,.111,.003),(.872,.169,.106,.002),(.852,.159,.091,.002)],base,5)
    for side in (-1,1):
        def leg(u,v,r=0):
            a=2*pi*u
            rx=.078+.009*v+.009*sin(v*pi)+r
            x=.084+rx*sin(a)
            z=.005+(.099+.002*v+.005*sin(v*pi)+r)*cos(a)
            return side*max(.0003,x),.94-.179*v+.007*sin(a),z
        m.grid(38,12,leg,base,5,.12,True)
        m.grid(38,3,lambda u,v:leg(u,1-.119*v,.0025),edge,5,.14,True)
        # Topstitched diagonal side pocket.
        seam=[(side*(.073+.086*t),.973-.074*(2*t-t*t),.018+.111*sqrt(1-((.073+.086*t)/.169)**2)) for t in np.linspace(0,1,12)]
        m.tube(seam,.004,edge,5)
        for a in [0.,.035]:
            x=side*(.121+.1*a)
            y=.828+a
            z=.112
            if oak:
                m.tube([(x-.014,y,z),(x,y+.018,z),(x+.014,y+.03,z)],.0013,0x878148,5)
            else:
                m.tube([(x,y+.014,z),(x+.009,y,z),(x,y-.014,z),(x-.009,y,z),(x,y+.014,z)],.0027,ink,5)
    for j in (0,1):
        def belt(u,v):
            a=2*pi*u
            y=1.055-.034*v-j*(.036+.014*sin(a))
            return (.106+.017*j+.019*v)*sin(a),y,.019+(.084+.017*j+.005*v)*cos(a)
        m.grid(60,3,belt,0x25231d if not j else 0x45392e if oak else 0x3a3538,0,0,True)
    for a in (-1.27,-.66,.65,1.19):
        m.tube([(.119*sin(a),1.021-.014*sin(a),.019+.102*cos(a)),(.147*sin(a),.979-.014*sin(a),.019+.111*cos(a))],.009,ink)
    if oak:
        m.tube([(0,1.04,.111),(0,.955,.128),(0,.86,.119)],.004,ivory,5)
        m.tube([(.016*sin(a),1.014+.016*cos(a),.139) for a in np.linspace(0,2*pi,19)],.0035,ivory)
        for down in [False,True]:
            def tape(u,v):
                if down:return -.109-.018*v+.024*u,.973-.218*v,.136+.005*sin(v*pi)
                return -.109-.079*v+.009*u,.95-.062*v+.022*u,.127-.109*v*v
            m.grid(8,54,tape,lambda u,v:0x3b4621 if abs(v*10%1-.61*abs(u-.5))<.16 else 0x93a05d,5,.23)
        m.tube([(-.11,.987,.117),(-.11,.952,.134),(-.088,.952,.134),(-.088,.987,.117)],.004,ivory)
    else:
        # Left garter, charm and a stitched diamond on the single stocking.
        for h,rx,rz in [(.705,.066,.069),(.637,.057,.06)]:
            m.grid(44,2,lambda u,v:(-.094+rx*sin(2*pi*u),h-v*.019,.014+rz*cos(2*pi*u)),0x292531,5,.02,True)
        m.tube([(-.097,.71,.086),(-.09,.617,.075)],.007,ink,5)
        cat(m,-.095,.7,.088,.022,pink,5)
        relief(m,(-.094,.545,.058),[(0,.021),(.011,0),(0,-.021),(-.011,0)],ivory,5)
        # Hanging belt ribbon ends in a red heart as in the illustration.
        def ribbon(u,v):
            return -.145-.066*v*v+.022*u,.943-.326*v,.059+.026*sin(v*pi)
        m.grid(3,20,ribbon,0x342e33,4,lambda u,v:.72*v)
        for d in [-1,1]:m.ball((-.2+.009*d,.618,.063),(.012,.013,.005),pink,4,.72)
        relief(m,(-.2,.613,.065),[(-.019,0),(.019,0),(0,-.024)],pink,4,.72)

def oak_leaf(m,s,t,a):
    group=1 if s<0 else 2
    def pt(u,v):
        width=(.11+.17*abs(sin(v*4*pi)))*(.03+.97*sin(pi*v))
        return sleeve_point(s,t-.137*v,.098+.013*v,a+(2*u-1)*width+.11*v)
    m.grid(6,18,pt,lambda u,v:0x333522 if u==0 or u==1 else 0x829054,group,.19)
    m.tube([pt(.5,v) for v in np.linspace(0,1,7)],.0016,0xa6a75e,group,.19)
    q=sleeve_point(s,t,.098,a)
    m.ball(q,(.012,.015,.012),0x996143,group,.19)
    m.ball((q[0],q[1]+.006,q[2]),(.013,.007,.013),0x4c3627,group,.19)

def make(m,style):
    oak=style==3
    outer=0x364c27 if oak else 0xe2c5ac
    cuff=0x172518 if oak else 0xecd5bb
    rib=0x85924c if oak else 0xedd3b1
    shorts(m,oak)
    m.loft([(1.154,.081,.072,.017),(1.115,.078,.067,.019),(1.063,.083,.066,.017),(1.019,.10,.078,.016)],0xffdecf)
    def knit(u,v):return rib if round(u*120)%3 else (0x586437 if oak else 0xae9074)
    m.loft([(1.395,.042,.04,-.022),(1.356,.054,.049,-.018),(1.331,.115,.071,-.011),
            (1.288,.12,.092,.008),(1.24,.131,.106,.016),(1.196,.116,.108,.018),
            (1.144,.093,.085,.018),(1.126,.092,.084,.018)],rib,0,0,64)
    for y,rx,rz,d in [(1.4,.044,.042,-.022),(1.147,.095,.087,.018)]:
        m.loft([(y,rx,rz,d),(y-.026,rx+.003,rz+.002,d)],knit,0,0,120)
    if oak:
        for i in range(11):
            x=(i-5)*.015
            m.tube([(x,y,.018+z*sqrt(1-(x/r)**2)) for y,r,z in [(1.32,.12,.068),(1.265,.13,.108),(1.21,.127,.113),(1.15,.098,.092)]],.0016,0x657036)
    # Front opening with two facing panels for the bomber, a closed boxy pullover otherwise.
    rows=[(1.375,.067,.051,-.014),(1.345,.128,.077,-.007),(1.316,.158,.087,.002),(1.265,.155,.114,.011),
          (1.208,.15,.124,.019),(1.156,.153,.115,.017),(1.123,.15,.106,.016)]
    def coat(u,v):
        y,x,z,d=rows[round(6*v)]
        a=(.57+u*(2*pi-1.14)) if oak else u*2*pi
        f=1+.017*cos(14*a+1.25*v)
        return x*f*sin(a),y+.006*cos(5*a)*v,d+z*f*cos(a)
    m.grid(72,6,coat,outer,0,.25,not oak)
    for s in [-1,1]:
        g=1 if s<0 else 2
        rows2=[(-.126,.007),(-.105,.031),(-.06,.055),(.03,.066),(.22,.065),(.35,.059),
               (.43,.062),(.5,.076),(.555,.072),(.65,.085),(.74,.092),(.81,.09),(.87,.082),(.916,.076),(.929,.042)]
        m.sleeve(s,rows2,outer,42)
        m.sleeve(s,[(.901,.042),(.918,.048),(.967,.043),(1.006,.039),(1.01,.026)],lambda u,v:cuff if round(48*u)%2 else 0x2e3e22 if oak else 0xb89b81,48)
        if oak:
            for a in [-.7,-.18,.36,.88,1.4,1.97,2.5,3.02]:
                oak_leaf(m,s,.831+.032*cos(13*a),a)
            edge=[coat(0 if s>0 else 1,i/6) for i in range(7)]
            m.tube(edge,.012,0x14251b)
            for p in edge[2:]:m.ball((p[0],p[1],p[2]+.012),.004,ivory)
            m.tube([(s*.039,1.361,.048),(s*.047,1.32,.092),(-s*.033,1.275,.137)],.0032,ink)
            m.tube([(0,1.277,.139),(s*.029,1.282,.143),(s*.044,1.263,.146),(s*.027,1.257,.145),(0,1.277,.139)],.0026,ink)
        else:
            for t,r in [(.65,.099),(.786,.105)]:
                def patch(u,v):
                    return sleeve_point(s,t+(abs(u-.5)-.514)*.097*(2*v-1),r,.45+(u-.5)*.84)
                m.grid(10,5,patch,lambda u,v:ink if u==0 or u==1 or v==0 or v==1 else lime,g,.46)
            for d in [-1,1]:
                m.tube([sleeve_point(s,.366+.043*sin(a),.071,.94+d*.18*(1-cos(a))) for a in np.linspace(0,2*pi,14)],.0025,ink,g,.26)
                m.tube([sleeve_point(s,.368+v*.16,.072+.012*v,.94+d*.27*v) for v in np.linspace(0,1,8)],.0025,ink,g,.27)
    if not oak:
        cat(m,0,1.198,.146,.042,0x4c392e)
    # Draped hood with contrasting facing and cords.
    def hood(u,v):
        a=2*pi*u
        r=.067+.142*v-.040*v*v
        front=max(0,cos(a))
        return r*sin(a),1.399-.064*v-.075*front**7+.014*cos(2*a)*v,-.036+(.09+.083*v)*cos(a)+.011*front
    m.grid(76,10,hood,lambda u,v:(0x273827 if oak else 0x895750) if v<.42 else (0x213312 if oak else 0x918076),0,.1,True)
    for s in [-1,1]:
        x=.078*s
        bottom=1.177 if oak else 1.079
        pts=[(x*(1+.055*sin(t*6)),1.318+(bottom-1.318)*t,.079+.094*(1-exp(-t*10))) for t in np.linspace(0,1,16)]
        m.ball(pts[0],(.006,.006,.006),gold)
        m.tube(pts,.0036,0x9c9e66 if oak else ink,4,lambda u,v:.82*v)
        if not oak and s>0:
            relief(m,(x,bottom,.18),[(sin(a*pi/5)*r,cos(a*pi/5)*r) for a,r in enumerate([.019,.009]*5)],lime,4,.82)
        else:m.ball((x,bottom,.176),(.005,.013,.005),ivory,4,.82)
