"""Sol's fitted athletic figure. All landmarks are in millimetres above the sole."""
from math import cos, sin, pi, tau
import numpy as np
from form import mix
from head import head
from sport import azure, blue, ink, stripe, white

SKIN='ce815e'

def portrait(m):
    # Keep Sol's graphic face and fringe. Fit the whole head above the
    # neck, squaring the jaw without changing the registration of the eyes.
    head(m, True, SKIN)
    for group,_,face in m.faces:
        for p in face:
            x,y,z=p
            h=328+y
            jaw=np.interp(h, [0,15,30,54,74], [1.43,1.27,1.11,1.02,1])
            p[0]=x*.927*jaw
            p[1]=1531+h*1.055
            p[2]=z+3

def singlet(m):
    # One continuous outer surface through the collar and the armholes.
    # Hold a straight ribcage, then taper from the lats to a lower waist.
    m.group='Camiseta'
    rows=[(1002,130,91,-84),(1040,136,96,-90),(1104,126,91,-88),
          (1145,124,89,-90),(1195,132,93,-92),(1260,148,102,-98),
          (1307,159,113,-104),(1348,165,118,-103),(1384,167,111,-95),
          (1416,169,94,-86),(1449,156,80,-76),(1467,99,62,-63),
          (1486,56,53,-51),(1515,50,52,-43),(1545,51,54,-41),(1580,55,59,-39)]
    rings=[]
    for j,(y,w,f,r) in enumerate(rows):
        ring=[]
        for k in range(32):
            t=tau*k/32
            x=w*sin(t)
            z=(f+r)/2+cos(t)*(f-r)/2
            v=y
            if j in (6,7,8):
                z-=max(0,cos(t))**18*(5 if j==7 else 3)
            if j==8 and cos(t)>.1:
                v+=19-27*cos(t)**9
                if k in (3,29):x*=.81
            if j==9 and k in (3,29):x*=.83
            if j==10 and k in (3,29):x*=.74
            if j==11 and k in (3,29):x*=.98
            if j==9:v-=14*sin(t)**6
            if j==10:v-=6*sin(t)**6
            ring.append((x,v,z))
        rings.append(ring)
    def panel(j,k):
        a=min(k,31-k)
        if j>=12:return mix(SKIN,'872f32',.42 if j>=13 else .16)
        if j==11:return SKIN
        if j==10:return white if 3<=a<=12 else SKIN
        if j>=8 and (a<3 or 6<=a<=9):return SKIN
        if a in (7,8) and j<=7:return azure
        return white
    m.bridge(rings,panel)

def arm(m,s):
    m.group='Brazos'
    def path(rows):
        return [(x*s,y,z,w,d) for x,y,z,w,d in rows]
    sections=[
        (148,1441,1,11,24),(161,1435,1,22,38),(168,1420,1,34,50),
        (174,1391,1,44,58),(179,1356,0,42,54),(182,1326,0,36,49),
        (188,1284,3,38,49),(193,1242,3,36,44),(201,1181,-4,29,34),
        (206,1145,-3,30,32),(212,1100,2,37,42),(218,1063,7,35,39),
        (230,1000,19,27,28),(236,948,27,23,22)]
    m.loft([(y,w,d,x*s,z) for x,y,z,w,d in reversed(sections)],SKIN,12)
    m.group='Guantes'
    m.tube(path([(233,971,22,30,27),(236,940,27,31,27),
                 (237,926,30,30,26),(240,899,33,40,31),
                 (242,867,36,38,30),(242,856,37,35,27)]),
           lambda j,i: '173676' if j<2 else ink,10)
    m.tube(path([(217,913,44,17,15),(206,886,59,15,14),
                 (204,868,61,12,12),(212,857,66,10,9)]),
           lambda j,i:ink if not j else SKIN,7)
    for i in range(4):
        x=215+18*i
        end=[819,812,816,828][i]
        m.tube(path([(x,870,45,8.7,14),(x+1,842,47,8.6,13),
                     (x-1,end+6,56,8.2,10),(x-3,end,59,5,7)]),SKIN,7)

def lower_body(m,s):
    # From the side seam at the waistband to the hem the two halves
    # gradually divide into two closed cross sections, one per thigh.
    rings=[]
    for j,(y,w,f,r) in enumerate([(1029,140,102,-97),(993,145,104,-100),
                                 (982,145,104,-100),(927,153,105,-111),
                                 (887,156,100,-108),(856,158,95,-103),
                                 (816,159,89,-98),(804,159,87,-96),
                                 (773,160,84,-92),(762,160,83,-91)]):
        row=[]
        if j<5:
            for k in range(17):
                # Keep the vertical binding on the same edge through the fork.
                t=pi/2+np.sign(k-8)*[0,.28,.56,.70,.90,1.08,1.24,1.40,pi/2][abs(k-8)]
                x=sin(t)*w if k not in (0,16) else 0
                z=(f+r)/2+cos(t)*(f-r)/2
                row.append((s*x,y-4*cos(t)**2,z))
            row.append((0,y-4,(f+r)/2))
        else:
            cx=[79.5,82,82,83,83][j-5]
            for k in range(18):
                t=(k-8)*tau/18
                if k in (5,6,10,11):
                    angle=.70 if abs(k-8)==3 else .56
                    t=np.sign(k-8)*np.arccos((w*cos(angle)-cx)/(w-cx))
                x=cx+(w-cx)*cos(t)
                row.append((s*x,y+5*cos(t),(f+r)/2-sin(t)*(f-r)/2))
        rings.append(row)
    # The femur and shin sit nearly under the hip. The calf is fullest
    # below the knee, with the posterior contour carried by the soleus.
    for y,cx,w,d,z in [(723,86,72,81,-2),(664,89,66,73,3),
                  (602,93,55,60,8),(555,96,48,55,14),(524,97,48,53,12),
                  (490,99,46,49,3),(440,102,54,57,-6),(387,107,57,62,-12),
                  (343,111,52,56,-15),(275,115,41,45,-18),(221,118,34,36,-22),
                  (165,120,32,34,-23),(114,121,31,34,-22)]:
        rings.append([(s*(cx+w*cos((k-8)*tau/18)),y,z-d*sin((k-8)*tau/18)) for k in range(18)])
    for j,(a,b) in enumerate(zip(rings,rings[1:])):
        m.group='Piernas' if j>=9 else 'Pantalón corto'
        for i in range(16 if j<4 else 18):
            k=(i+1)%18
            pts=[a[i],b[i],b[k],a[k]]
            if j>=9:c=mix(SKIN,'9d4436',.23) if j==9 else SKIN
            elif j<2:c=ink if j==0 else '0d2150'
            elif i in (5,10) or j==6:c=stripe
            elif j==8:c=azure
            else:c=blue
            m.face(pts if s>0 else pts[::-1],c)

def shoes(m,s):
    m.group='Calcetas'
    m.loft([(103,36,41,121*s,-22),(136,36,38,121*s,-22),
            (167,35,38,120*s,-23)],white,10)
    m.group='Zapatillas'
    def shoe(p):
        x,y,z=p
        return np.array([s*121+x*cos(.15)+s*z*sin(.15),y,z*cos(.15)-s*x*sin(.15)])
    m.transform=shoe
    m.loft([(0,59,119,0,40),(18,60,120,0,40),(30,61,120,0,40),
            (58,59,114,0,36),(73,54,92,0,19),(107,48,60,0,-11),
            (120,45,52,0,-17)],lambda j,i:[ink,'102968',blue,blue,'214f9e',ink][j],
            12,.5,.60)
    m.tube([(0,72,110,31,8),(0,107,57,28,9),(0,130,35,24,7)],blue,6)
    for y,z in [(81,108),(93,90),(105,72)]:
        m.line([(-26,y,z-6),(0,y+2,z),(26,y,z-6)],3,ink)
    m.transform=lambda p:p

def build_sol(m):
    portrait(m)
    singlet(m)
    for s in (-1,1):
        arm(m,s)
        lower_body(m,s)
        shoes(m,s)
