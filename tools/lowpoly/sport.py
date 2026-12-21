"""Sports silhouettes. The jersey, skin and waistband share section lines."""
from form import mix, sin, cos, tau, pi
import numpy as np

ink='102861'
blue='164692'
azure='3675ca'
stripe='8ecfff'
white='fffaf1'

def torso(m,b,skin):
    m.group='Camiseta' if b else 'Top'
    # Screen height, half width, front, rear. No extra cloth shell.
    rows=[(576,75,53,-42),(551,70,54,-39),(516,49,52,-28),
          (490,42,53,-25),(470,47,56,-27),(452,64,74,-31),
          (432,71,85,-34),(414,69,76,-35),(400,65,68,-36),
          (379,62,53,-35),(364,57,41,-31),(354,37,33,-24),
          (346,22,31,-10),(324,17,33,-4),(296,21,36,-6)]
    if b:
        rows=[(576,76,53,-44),(551,74,51,-42),(516,66,48,-40),
              (490,67,49,-40),(470,70,50,-41),(452,74,54,-41),
              (432,78,59,-40),(414,80,61,-39),(400,80,59,-39),
              (379,79,52,-39),(364,72,43,-35),(354,48,34,-26),
              (346,26,30,-14),(324,21,33,-9),(296,25,35,-10)]
    rings=[]
    for y,w,front,rear in rows:
        r=[]
        for k in range(24):
            t=k*tau/24
            x=w*sin(t)
            d=cos(t)*(front-rear)*.5+(front+rear)*.5
            yy=y
            if y==400 and cos(t)>.1:
                yy+=(6 if not b else -10)*cos(t)**3
                if k in (2,22):yy-=5
            if y==379 and k in (2,22):x*=.89
            if y==364 and k in (2,22):x*=.78
            if y==432 and not b:yy+=4*sin(t*3)**2
            r.append((x,-yy,d))
        rings.append(r)
    def panel(j,i):
        a=min(i,23-i)
        if j>=11:return mix(skin,'9e3824',.39)
        if j<3 and not b:return mix(skin,'bd573e',.64 if j==2 else .0)
        if j==3 and not b:return ink
        if j>=8:
            # Keep the deltoid visible between the binding and each bare arm.
            cut=(j>=9 and a in (4,5,6,7)) or (j==8 and a in (5,6))
            if cut or a<2 or a>=10 and j>=10:return skin
        if j in (4,5) and not b:return 'afaecb'
        if b and a in (5,6):return azure
        return white
    m.bridge(rings,panel)
    if not b:
        m.oval(0,-523,53.5,3.1,5.3,1.5,'bd6349',6,True)

def arms(m,s,b,skin):
    m.group='Brazos'
    # Narrow rounded shoulder, elbow and tapered forearm.
    off=13 if b else 0
    r=1.11 if b else 1
    def row(x,y,z,w,d):
        return ((x+off)*s,-y,z,w*r,d*r)
    m.tube([row(*p) for p in [(53,368,4,8,11),(61,374,4,15,19),
           (69,392,3,18,23),(73,414,2,16,19),(84,444,2,17,18),
           (100,478,1,14,15),(107,494,3,15,16),(116,514,7,18,18),
           (136,559,15,16,16),(150,596,22,13,13)]],skin,10)
    m.group='Guantes'
    m.tube([row(*p) for p in [(145,586,20,19,18),(150,604,23,20,18),
           (154,612,25,18,16),(162,634,28,24,19),(171,649,30,21,18)]],
           lambda j,i: '173676' if j<2 else ink,8)
    m.tube([row(*p) for p in [(147,611,33,9,10),(135,630,39,10,10),
           (128,641,40,8,8),(128,647,40,4,4)]],lambda j,i:ink if not j else skin,7)
    # Four short visible fingertips beneath the glove.
    for i in range(4):
        x=154+9*i
        y=649-4*i
        m.tube([row(x,y-6,33,5.5,12),row(x+7,y+11,36,5.6,11),
                row(x+7,y+16,38,4,8)],skin,6)

def shorts(m,b,skin):
    m.group='Pantalón corto'
    # Both panels have a common centre seam. Their lower rings wrap
    # individually around each thigh. Trim follows the slope of each hem.
    for s in (-1,1):
        m.group="Pantalón corto"
        rings=[]
        for j,(y,w,f,r) in enumerate([(556,76,61,-47),(578,86,59,-59),
                (587,87,58,-61),(612,99,55,-70),(630,104,54,-72),
                (637,105,53,-71),(652,108,50,-68),(658,107,48,-66)]):
            row=[]
            for k in range(17 if j<4 else 18):
                u=k/16
                t=pi*u
                if j<4:
                    x=w*sin(t)
                    z=(f+r)/2+(f-r)/2*cos(t)
                    yy=y+(7*(1-sin(t)) if j<=2 else 9*(1-sin(t)))
                else:
                    # Continue the hem into the thigh along exactly the same loop.
                    a=(k-8)*tau/18
                    center=[52.5,55,58,58][j-4] + (3 if b else 0)
                    radius=w-center+(5 if b else 0)
                    x=center+radius*cos(a)
                    d=[57,56,53,52][j-4]
                    z=-7-d*sin(a)
                    yy=y-cos(a)*(12 if j>=5 else 5)
                if b:yy+=max(0,j-2)*6
                row.append((s*x,-yy,z))
            if j<4:
                row.append((0,-y-10-(max(0,j-2)*6 if b else 0),(f+r)/2))
            rings.append(row)
        for y,x,w,d,z in [(687 if not b else 704,65 if not b else 69,43,47,-6),
                (746,77,34,38,0),(802,85,25,29,9),(824,87,22,25,10),
                (850,93,22,22,1),(886,101,29,29,-11),(914,110,29,27,-17),
                (956,125,24,24,-20),(1002,136,21,21,-23),(1039,139,20,20,-24)]:
            row=[]
            for k in range(18):
                a=(k-8)*tau/18
                row.append((s*(x+w*(1.07 if b else 1)*cos(a)),-y,z-d*sin(a)))
            rings.append(row)
        def tint(j,i):
            if j>=7:return mix(skin,'c25d42',.26 if j==7 else 0)
            if j==0:return ink
            if j==1:return '0c2050'
            if j==4:return stripe
            if j==6:return azure
            return stripe if i in ((4,11) if j<3 else (5,10)) else blue
        # Use separate faces so there is no coplanar wall on the seam.
        for j,(a,c) in enumerate(zip(rings,rings[1:])):
            if j==7:m.group="Piernas"
            for i in range(18 if j>=3 else 16):
                k=(i+1)%18
                p=[a[i],c[i],c[k],a[k]]
                m.face(p if s>0 else p[::-1],tint(j,i))

def shoes(m,s):
    m.group='Calcetas'
    m.loft([(-1039,23,24,s*139,-24),(-1016,23,24,s*138,-23),(-1000,23,24,s*136,-23)],white,10)
    m.group='Zapatillas'
    def shoe(p):
        x,y,z=p
        return np.array([s*139+x*cos(.17)+s*z*sin(.17),y,z*cos(.17)-s*x*sin(.17)])
    m.transform=shoe
    m.loft([(-1092,39,57,0,2),(-1079,40,58,0,2),(-1073,40,58,0,2),
            (-1056,38,55,0,2),(-1047,35,44,0,-6),(-1023,29,28,0,-20),(-1019,26,25,0,-21)],
           lambda j,i:[ink,'102968',blue,blue,'214f9e',ink][j],12,.5,.55)
    m.tube([(0,-1051,38,18,5),(0,-1021,10,16,6),(0,-1012,6,13,5)],blue,6)
    for y,z in [(1044,37),(1036,29),(1028,21)]:
        m.line([(-15,-y,z-2),(0,-y+1,z),(15,-y,z-2)],2.2,ink)
    m.transform=lambda p:p

def body(m,boy,skin):
    torso(m,boy,skin)
    shorts(m,boy,skin)
    for s in (-1,1):
        arms(m,s,boy,skin)
        shoes(m,s)
