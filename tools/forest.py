"""Forest Tales. Parametric knitwear, pinafore and sewn appliqués.
All tailoring measurements here use mm in Ellen's unposed coordinate frame.
"""
from math import hypot, atan2
from tailoring import *

OLIVE = 0x39372a
SEAM = 0x242418
PANEL = 0x494738
GOLD = 0xe7b456
BRASS = 0xa67338
FLAX = 0xffdb89
OAT = 0xe5c8b7
PEARL = 0xfbe3d2
CREAM = 0xffebc7
RUSSET = 0xbb5a34

# Rows specify height, lateral radius and offsets to rear and front.
# Each upper bib row shares a profile with the sweater underneath.
KNIT = [(1097, 89, -62, 84), (1123, 97, -69, 93), (1145, 106, -80, 101),
        (1168, 115, -87, 112), (1191, 122, -93, 126), (1214, 129, -96, 132),
        (1239, 131, -97, 129), (1264, 141, -99, 116), (1284, 141, -97, 99),
        (1303, 138, -97, 77), (1321, 129, -94, 60), (1333, 110, -88, 50),
        (1341, 78, -79, 40), (1349, 55, -70, 32)]
SKIRT = [(775, 245, -226, 219), (792, 246, -223, 215), (823, 240, -212, 204),
         (862, 221, -183, 181), (907, 197, -157, 161), (955, 170, -132, 143),
         (1001, 144, -106, 125), (1037, 118, -89, 107), (1067, 97, -75, 97),
         (1094, 89, -65, 86), (1114, 97, -73, 94)]


def sample(profile, y):
    for a, b in zip(profile, profile[1:]):
        if y <= b[0]:
            t = max(0., (y-a[0])/(b[0]-a[0]))
            return tuple(q+(r-q)*t for q,r in zip(a[1:],b[1:]))
    return profile[-1][1:]


def shell(profile, theta, y, lift=0):
    r, rear, front = sample(profile, y)
    c = cos(theta)
    if profile is SKIRT:
        hem = min(1., max(0., (1100-y)/315.))
        folds = (3.5*sin(15*theta+.3)+1.8*sin(22*theta+.12)+.85*cos(33*theta))
        lift += folds*hem*(.45+.55*abs(sin(theta)))
        y += 2.8*cos(theta*10+.7)*hem**3
    if profile is KNIT:
        lift += (1.25*sin(17*theta)+1.25*sin(11*theta+.03*y))*(.5+.5*abs(sin(theta)))
    return ((r+lift)*sin(theta), y, (front+rear)/2+((front-rear)/2+lift)*c)


def metres(p):
    return tuple(x*.001 for x in p)


def mix(a,b,u):
    return sum(round(((a>>k)&255)*(1-u)+((b>>k)&255)*u)<<k for k in (0,8,16))


def flex(y):
    return min(1., max(0., (1090-y)/346.))


class Patch:
    """Local pattern coordinates on curved cloth. Each embellishment
    inherits the same deformation as the substrate directly below it."""
    def __init__(self,m,profile,x,y,radius,lift):
        self.m,self.profile,self.x,self.y,self.radius,self.lift=m,profile,x,y,radius,lift
        self.group=3 if profile is SKIRT else 0

    def pos(self,x,y,h):
        return metres(shell(self.profile,self.x+x/self.radius,self.y+y,self.lift+h))

    def sheet(self,n,k,fn,color):
        def point(u,v):
            return self.pos(*fn(u,v))
        def flutter(u,v):
            return flex(self.y+fn(u,v)[1])
        self.m.grid(n,k,point,color,self.group,flutter if self.group else 0)

    def rect(self,x,y,w,h,z,color,n=5,k=3):
        self.sheet(n,k,lambda u,v:(x+w*(u-.5),y+h*(.5-v),z),color)

    def ellipse(self,x,y,rx,ry,z,color,angle=0,n=16):
        def point(u,v):
            a=.01+(pi-.02)*u
            i,j=rx*cos(a),ry*sin(a)*(1-2*v)
            return x+cos(angle)*i-sin(angle)*j,y+sin(angle)*i+cos(angle)*j,z
        self.sheet(n,3,point,color)

    def seam(self,a,b,r,z,color=GOLD,n=4):
        dx,dy=b[0]-a[0],b[1]-a[1]
        s=r/hypot(dx,dy)
        self.sheet(n,1,lambda u,v:(a[0]+dx*u+dy*s*(v-.5),a[1]+dy*u-dx*s*(v-.5),z),color)

    def wheat(self,x,y,w,h,z):
        self.seam((x,y),(x+w,y+h),1.6,z,GOLD,8)
        lean=atan2(h,w)
        for i in range(4):
            t=.25+i*.19
            for sign in (-1,1):
                a=lean+sign*.67
                self.ellipse(x+w*t+5.4*cos(a),y+h*t+5.4*sin(a),6.2,2.35,z+.34,
                             FLAX if sign>0 else GOLD,a,5)
        self.ellipse(x+w+2*cos(lean),y+h+2*sin(lean),6.8,2.6,z+.42,FLAX,lean,5)

    def buttons(self,x,y,r,z):
        self.ellipse(x,y,r+1.1,r+1.1,z,SEAM)
        self.ellipse(x,y,r,r,z+.6,BRASS)
        self.ellipse(x,y+.81,r*.86,r*.81,z+1.2,GOLD)
        self.ellipse(x-1,y+2,r*.51,r*.31,z+1.6,FLAX,.35,8)

    def fox(self):
        # Three stacked clothbound books, a curled tail and a sleeping fox.
        for i,c in enumerate((RUSSET,0x668073,0xb08244)):
            x,y,z=(2 if i==1 else -3),-26+8*i,3+.6*i
            self.rect(x,y,62-i*6,8,z,c)
            self.rect(x+2,y,51-i*6,4,z+.31,CREAM)
        self.ellipse(6,3,24,17,5,0x9e452d)
        self.ellipse(6,5,23,16,5.5,0xe57837)
        for i in (-1,1):
            for k,col in enumerate((RUSSET,0xf9ac83)):
                def ear(u,v):
                    return -13+10*i+4*i*v+(2*u-1)*((6-2.7*k)*(1-v)+.09),13+(15-3*k)*v,6+.4*k
                self.sheet(2,2,ear,col)
        self.ellipse(-13,7,16,12,7,0xef8738)
        for i in (-1,1):
            self.ellipse(-13+6*i,3,9,5.3,7.5,CREAM,i*.29,9)
            self.sheet(7,1,lambda u,v:(-13+6.3*i+6*(u-.5),9-2*sin(pi*u)+1.4*v,8.3),SEAM)
        self.ellipse(-13,3,1.9,1.58,8.5,SEAM,0,7)
        def tail(u,v):
            a=1.46-3.41*u
            span=2+5*sin(pi*u)
            return 9+(18+span*(1-2*v))*cos(a),6+(11+span*(1-2*v))*sin(a),9
        self.sheet(23,2,tail,lambda u,v:CREAM if u>.72 else 0xf39b43)

    def pocket(self,w,h,fox=False):
        def shape(u,v):
            s=2*u-1
            return s*w*(.5-.045*v**4),h*(.5-v)+8*s*s*v**4,1.25+1.6*sin(pi*u)*sin(pi*v)
        self.sheet(14,9,shape,PANEL)
        for side in (-1,1):
            self.sheet(10,1,lambda u,v:((w*(.5-.045*u**4)-v*2.32)*side,h*(.5-u)+8*u**4,3),GOLD)
        self.sheet(16,1,lambda u,v:((u-.5)*w*.91,-h/2+8*(2*u-1)**2+v*2.44,3),GOLD)
        self.rect(0,h/2-3,w+2,10,3.25,SEAM,16,1)
        self.rect(0,h/2-6,w+2,2,3.66,FLAX,16,1)
        if fox:self.fox()
        else:
            self.wheat(-2,-h*.33,-w*.22,h*.52,4)
            self.wheat(2,-h*.33,w*.22,h*.52,4)
            self.ellipse(0,-h*.26,3.3,3.3,4.3,FLAX)


def skirt(m):
    def panel(u,v):
        return metres(shell(SKIRT,2*pi*u,1114-v*339))
    m.grid(128,32,panel,OLIVE,3,lambda u,v:flex(1114-v*339),True)
    def lace(u,v):
        a=u*2*pi
        y=803-62*v-4.8*cos(a*32)*v*v
        f=sin(32*a+.43*v)
        radius=-30+37*v+v*(11*f+3*cos(64*a))
        return metres(shell(SKIRT,a,y,radius))
    m.grid(224,7,lace,lambda u,v:mix(0xeacba1,CREAM,.53-.36*sin(64*pi*u)),3,
           lambda u,v:flex(803-62*v),True)
    for y,h,r,c in [(777,4,1.7,SEAM),(783,5,2.2,GOLD),(794,2,2.1,FLAX),
                    (1074,9,4.9,SEAM),(1092,32,5,SEAM),(1079,2.3,7,GOLD),
                    (1105,2.3,7,GOLD)]:
        m.grid(128,3,lambda u,v:metres(shell(SKIRT,2*pi*u,y+h*(.5-v),r)),
               c,3,lambda u,v:flex(y+h*(.5-v)),True)
    for s in (-1,1):
        patch=Patch(m,SKIRT,s*.57,956,170,5)
        patch.pocket(96,100,s==1)
        band=Patch(m,SKIRT,s*.89,1090,95,9)
        band.rect(0,0,31,35,0,PANEL)
        band.buttons(0,3,7,1)
        for i in (-1,1):
            band.ellipse(i*5,-9,7,3,4,FLAX,i*.55,7)
    # Books rise out of the narrow double braid around the hem.
    for j in range(-6,6):
        p=Patch(m,SKIRT,2*pi*(j+.5)/12,798,232,4)
        colors=(0x94653e,0xb35232,0x726647,0xd4773f)
        for k in range(3):
            x=-32+16*k
            h=(39,49,32,51,45)[(j*3+k)%5]
            p.rect(x,h*.5,14,h,0,colors[(j+k)%4],2,6)
            p.rect(x-4,h*.5,1.7,h,1,BRASS,1,5)
            for y in (h-6,5):
                p.rect(x,y,13,2.4,1.2,GOLD,2,1)
            p.ellipse(x,h*.5,2.4,3.7,1.4,FLAX,0,5)
        p.wheat(18,3,15,42,1)


def pullover(m):
    m.grid(76,30,lambda u,v:metres(shell(KNIT,2*pi*u,1349-252*v)),OAT,wrap=True)
    # Rolled rib-knit collar, gathered above the shoulder line.
    collar=[(1386,29,31),(1388,42,41),(1381,49,48),(1364,52,49),
            (1356,56,54),(1349,54,53),(1343,57,55)]
    def rib(u,v):
        y,x,r=collar[round(v*(len(collar)-1))]
        a=2*pi*u
        detail=1.05*cos(28*a)
        return metres(((x+detail)*sin(a),y+1.3*sin(a*4),-24+(r+detail)*cos(a)))
    m.grid(112,len(collar)-1,rib,lambda u,v:mix(OAT,PEARL,.27+.23*cos(56*pi*u)),wrap=True)
    for side in (-1,1):
        rows=[(-.052,.009),(-.043,.030),(-.020,.046),(.02,.055),(.07,.064),
              (.156,.071),(.26,.068),(.39,.059),(.433,.062),(.47,.054),
              (.495,.059),(.53,.051),(.59,.060),(.68,.067),(.76,.070),
              (.817,.065),(.851,.060),(.867,.051),(.884,.043),
              (.899,.040),(.903,.039),(.912,.038),(.938,.0365),
              (.955,.035),(.967,.035),(.978,.035),(.989,.035),
              (1.,.033),(1.007,.021),(1.011,.011)]
        # Continuous cap-to-wrist knit. Use common t-based wind weights on
        # the cuff and piping, so the gathered section cannot split open.
        def knit(u,v):
            t,r=rows[round(v*(len(rows)-1))]
            a=u*2*pi
            folds=.048*sin(9*a+.6*sin(7*t))+.024*sin(13*a+11*t)+.019*cos(5*a-13*t)
            return sleeve_point(side,t,r*(1+folds*sin(t*pi)),a)
        def wool(u,v):
            t=rows[round(v*(len(rows)-1))][0]
            return mix(0xd5af9c,PEARL,.445+.068*cos(18*pi*u)+.052*sin(11*t))
        group=1 if side<0 else 2
        m.grid(40,len(rows)-1,knit,wool,group,
               lambda u,v:.56*sin(pi*rows[round(v*(len(rows)-1))][0])**2,True)
        for t0,r0 in ((.899,.0416),(.957,.0368)):
            def band(u,v):
                return sleeve_point(side,t0+.011*v,r0-.00047*v,2*pi*u)
            m.grid(40,1,band,0xb8895b,group,lambda u,v:.56*sin(pi*(t0+.011*v))**2,True)
        # A slightly puffed gathered hem at each wrist.
        def cuff(u,v):
            return sleeve_point(side,.982+.039*v,.033+.008*v+.0032*v*sin(12*pi*u),2*pi*u)
        m.grid(48,3,cuff,PEARL,group,.018,True)


def bib(m):
    # Top width 170 mm. Flare towards the natural waist, leave armholes.
    def edge(v):
        return .735+.023*sin(v*pi)+.855*v**3
    def height(v):
        return 1266-168*v
    for sign in (-1,1):
        angle=0 if sign>0 else pi
        def cloth(u,v):
            a=angle+(u*2-1)*edge(v)
            y=height(v)+4*(2*u-1)**2
            return metres(shell(KNIT,a,y,6))
        m.grid(36,23,cloth,OLIVE)
        for s in (-1,1):
            m.grid(1,23,lambda u,v:metres(shell(KNIT,angle+s*(edge(v)-.022*u),height(v)+3.83,8)),BRASS)
        m.grid(32,1,lambda u,v:metres(shell(KNIT,angle+(u*2-1)*.733,
                                           1260+2.5*v+4*(2*u-1)**2,8)),GOLD)
    chest=Patch(m,KNIT,0,1189,133,9)
    chest.pocket(96,86)
    for s in (-1,1):
        # Strap from bib to shoulder, curving above the pullover.
        # A shaped strip sweeps back to the opposite side of the rear bib.
        path=[(69,1244,128),(72,1255,123),(75,1269,112),(77,1289,95),
              (79,1306,74),(81,1324,56),(82,1336,42),(83,1343,29),
              (84,1348,10),(84,1350,-17),(84,1348,-43),(84,1341,-64),
              (82,1334,-84),(74,1325,-99),(52,1316,-110),(25,1304,-115),
              (0,1294,-118),(-27,1281,-114),(-51,1266,-108),(-72,1253,-99)]
        def strap(u,v,offset=0):
            x,y,z=path[round(v*(len(path)-1))]
            cross=2*u-1
            rear=-1 if v>.5 else 1
            y+=sin(pi*v)**6*(4+offset)
            z+=rear*(offset-3*cross-1.9*cross**2)
            if v>.71 and s>0:z-=3.9
            return metres((s*(x+13*cross),y,z))
        m.grid(6,len(path)-1,strap,OLIVE)
        for strip in (0,1):
            def trim(u,v):
                return strap(.065+.811*strip+.056*u,v,1.5)
            m.grid(1,len(path)-1,trim,BRASS)
        x=72*s
        for y,z in ((1242,135),(1269,122)):
            m.tube([metres((x-16,y,z)),metres((x+16,y,z))],.00235,FLAX)
        for dx in (-16,16):
            m.tube([metres((x+dx,1242,135)),metres((x+dx,1269,122))],.0022,GOLD)
        m.tube([metres((x,1257,131)),metres((x,1269,124))],.00194,GOLD)
        m.ball(metres((x,1230,129)),(.008,.008,.004),GOLD,n=12)


def make(m):
    pullover(m)
    bib(m)
    skirt(m)
