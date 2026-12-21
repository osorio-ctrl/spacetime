from form import *

def head(m,boy,skin):
    # Local origin at chin. Trapezoidal cheeks and short, forward chin.
    base=1448 if boy else 1348
    m.transform=lambda p:p+[0,base,0]
    ink='211d40'
    shadow='9e4341' if boy else 'f08f88'
    hair='db3449' if boy else 'ffbd53'
    hi='ff7153' if boy else 'ffdc79'
    dark='831f48' if boy else 'd97640'
    m.group='Rostro'
    rows=[(0,17,19,0,74),(14,54,48,0,52),(44,94,82,0,28),(78,117,109,0,9),
          (109,124,121,0,0),(156,126,126,0,-4),(198,118,118,0,-6),(236,84,86,0,-7),(251,39,49)]
    def tint(j,i):
        a=min(i,15-i)
        return mix(skin,shadow,[.12,.02,0,.01,.10,.14,.16,.18][j] if a<3 else .23 if a==3 else .48)
    rings=m.loft(rows,tint,16,flat=True,power=.83)
    def depth(x,y):
        z=[]
        for r in rings:
            z.append(np.interp(abs(x),[r[i][0] for i in range(5)],[r[i][2] for i in range(5)]))
        return np.interp(y,[r[0][1] for r in rings],z)

    # Paint graphic eyes directly on the sloping cheeks, with no floating planes.
    def strip(xs,lo,up,c,h=1,s=1):
        for i in range(len(xs)-1):
            p=[(xs[i],lo[i]),(xs[i+1],lo[i+1]),(xs[i+1],up[i+1]),(xs[i],up[i])]
            m.patch([(s*x,y,depth(x,y)+h) for x,y in p],c)
    def oval(s,x,y,w,r,c,h):
        a=np.array([-.99,-.8,-.44,.0,.44,.8,.99])
        b=np.sqrt(1-a*a)*r
        strip(x+w*a,y-b,y+b,c,h,s)
    for s in [-1,1]:
        m.oval(s*124,92,-2,28,39,19,skin,8)
        m.oval(s*134,95,12,12,22,6,shadow,7,True)
        m.oval(s*134,70,12,6,7,6,'ffcf5a',6)
        oval(s,78,76,23,8,mix(skin,shadow,.43),2)
        for k in range(3):
            x=68+k*7
            strip([x,x+4],[71,78],[74,81],mix(shadow,skin,.24),3,s)
        xs=[22,34,50,66,80,93]
        up=[113,123,130,131,126,118]
        lo=[110,94,88,87,92,115]
        if boy:
            up=[107,111,115,119,120,118]
            lo=[105,92,88,89,94,116]
        strip(xs,lo,up,'fffafb',3,s)
        strip(xs,up,[u+v for u,v in zip(up,[2,6,9,10,10,5])],ink,6,s)
        m.patch([(s*x,y,depth(x,y)+5) for x,y in [(77,up[4]+7),(101,up[5]+9),(91,up[5]-5)]],ink)
        if not boy:
            m.patch([(s*x,y,depth(x,y)+6) for x,y in [(79,134),(88,144),(85,127)]],ink)
        xs=[35,40,49,59,69,75]
        bot=[103,93,88,88,93,103]
        top=[109,113,115,118,120,113] if boy else [118,126,131,132,131,120]
        strip(xs,bot,top,ink,4,s)
        strip([39,44,50,59,67,71],[101,94,90,90,94,101],[108,110,112,112,110,108],
              '18a4ac' if boy else '4084de',5,s)
        strip([44,51,60,68],[95,91,91,96],[99,101,102,100],'67e5cf' if boy else '89dfff',5.6,s)
        oval(s,55,105 if boy else 110,6,10,ink,6)
        oval(s,55-s*8,110 if boy else 119,5.8,6.4,'ffffff',7)
        oval(s,63,98,2.3,2.4,'ffffff',7)
        strip([76,84,91],[90,94,104],[92,96,106],ink,4,s)
        brow=[124,134,140,135] if boy else [145,153,154,147]
        strip([24,47,70,89],brow,[b+t for b,t in zip(brow,[5,9,6,1])],dark,3,s)
    # Small faceted nose and a relaxed, asymmetrical smile.
    tip=(0,72,127)
    for s in (-1,1):
        m.patch([(0,94,121),(s*8,68,116),tip],mix(skin,shadow,.12 if s==1 else 0))
        m.patch([(0,66,117),(s*8,68,116),tip],mix(skin,shadow,.70))
    strip([-22,-11,1,15,26],[42,39,38,40,46],[43,42,41,43,47],'732943' if boy else '9d454e',2)
    strip([-9,1,12],[33,32,33],[34,34,35],mix(shadow,skin,.44),2)
    m.group='Cabello'
    def under_cap(p):
        x,y,z=p
        f=min(1,max(0,(y-118)/22))
        # The inner sweatband follows the same tilt as the cap.
        radius=sqrt(x*x+(z+9)**2)
        t=1-f*(1-min(1,137/max(1,radius)))
        return np.array([x*t,base+y,(z+9)*t-9])
    m.transform=under_cap
    m.loft([(36,91,66,0,-65),(74,127,82,0,-64),(143,146,105,0,-47),
            (203,141,131,0,-15),(244,111,114,0,-6),(268,66,67,0,-5)],
           lambda j,i:dark if j==0 else hair,12)
    for s in (-1,1):
        for k in range(3):
            xx=106+k*6
            m.tube([(s*(xx-18),190,65-k*46,29,28),(s*xx,143,62-k*45,25,27),
                    (s*(xx+1),105-k*16,57-k*36,13,18),(s*(xx-6),84-k*23,47-k*37,2,3)],
                   hair if k<2 else dark,6)
    if not boy:
        for s in (-1,1):
            # Braids built from alternating, interlocking tapered lobes.
            for k in range(5):
                x=108+22*k
                y=81-22*k
                z=-78+9*k
                m.tube([(x*s,y+20,z,24,23),((x+14)*s,y-2,z+(-1)**k*9,41-2*k,39-2*k),
                        ((x+31)*s,y-23,z+5,24,22)],hi if k%2==0 else hair,8)
            m.tube([(219*s,-32,-35,26),(235*s,-46,-29,25)],'bd3253')
            m.tube([(233*s,-45,-28,14),(252*s,-55,-21,31),(287*s,-76,-12,14),(298*s,-78,-9,3)],hi,7)
    else:
        for s in (-1,1):
            for k in range(3):
                x=110-k*31
                m.tube([(s*x,151,-54-28*k,36),(s*(x+10),81,-66-21*k,37),
                        (s*(x+38),-20+k*6,-75-21*k,28),(s*(x+57),-37+k*5,-62-24*k,5)],
                        [hair,dark,hi][k],5)
    # Swept fringe, layers overlap above the brows.
    bangs=[(-115,-131,113,21),(-88,-99,124,30),(-46,-67,143,36),(-22,26,147,42),
           (18,75,144,37),(67,117,125,33),(100,133,101,26)]
    for i,(x,e,y,w) in enumerate(bangs):
        if boy:y-=9
        z=148-abs(x)**2*.0039
        m.tube([(x*.68,227,z-62,w*.77,19),(x,191,z-25,w,20),
                (x*.4+e*.6,y+18,z-12,w*.66,14),(e,y,z-7,2.4,2.5)],
               lambda j,k: hi if (k in (0,5) and i%3!=0) else hair,6)
    m.group='Gorra'
    blue,cream=('8588e9','ffc65a') if boy else ('136088','fffbed')
    def cap(j,k):return cream if k in (0,1,12,13) else blue
    # Angle the crown and give the bill a shallow arch.
    turn=.24 if boy else .15
    def rot(p):
        x,y,z=p
        return np.array([cos(turn)*x-sin(turn)*z,base+y+(.064 if boy else .107)*z-.055*x,
                         sin(turn)*x+cos(turn)*z-9])
    m.transform=rot
    crown=m.loft([(154,153,156),(157,161,169),(174,167,177),(230,160,172),(261,134,140),(287,78,89),(295,24,22)],cap,14,cap=False)
    m.face(crown[0][::-1],blue)
    m.face(crown[-1],blue)
    m.oval(0,296,0,16,9,16,blue,8)
    for s in [-1,1]:
        m.oval(148*s,222,67,6,7,6,'fff1bc',6)
    y=155
    rings=[]
    for i in range(13):
        t=i/6-1
        a=t*pi*.5
        x=165*sin(a)
        z=32+213*cos(a)
        v=y+15-30*t*t+(0 if boy else 11)*cos(a)
        rings.append([(x,v-7,6+115*cos(a)),(x,v-7,z),(x,v,z),(x,v,6+115*cos(a))])
    # Section order for a sweep along +X.
    m.bridge([r[::-1] for r in rings],lambda j,i:blue if i!=2 else '283863')
    for s in [-1,1]:
        m.patch([(0,268,136),(s*27,236,173),(0,214,181)],'fc724b' if not boy else 'fff0c6')
    m.transform=lambda p:p
    # Slight head cant, pivoting at the neck.
    roll=.055 if not boy else -.035
    for _,_,poly in m.faces:
        for p in poly:
            x,y,z=p
            p[0]=cos(roll)*x-sin(roll)*(y-base)
            p[1]=base+sin(roll)*x+cos(roll)*(y-base)
