"""Compact graphic features following the front planes of the head."""
import numpy as np
from form import mix, sin, cos, tau

def head(m,b,skin):
    m.group='Rostro'
    hair='382131' if b else '682f34'
    dark='241526' if b else '461d28'
    shadow=mix(skin,'a23e33',.52)
    ink='120f21'
    profile=[(328,14,20,43),(321,38,40,31),(302,64,60,24),
             (280,79,78,16),(254,85,82,12),(224,87,85,10),
             (183,80,81,7),(141,57,57,2)]
    rings=m.loft([(-y,w,d,0,z) for y,w,d,z in profile],
                 lambda j,i:skin if min(i,19-i)<4 else shadow,20,flat=True,power=.90)
    def depth(x,y):
        front=[np.interp(abs(x),[r[i][0] for i in range(6)],[r[i][2] for i in range(6)]) for r in rings]
        return np.interp(-y,[r[0][1] for r in rings],front)
    def band(xs,hi,lo,c,h,s):
        for i in range(len(xs)-1):
            pts=[(xs[i],hi[i]),(xs[i+1],hi[i+1]),(xs[i+1],lo[i+1]),(xs[i],lo[i])]
            m.patch([(s*x,-y,depth(x,y)+h) for x,y in pts],c)
    def oval(s,x,y,w,d,c,h):
        a=np.array([-.99,-.8,-.45,0,.45,.8,.99])
        r=np.sqrt(1.-a*a)*d
        band(x+w*a,y-r,y+r,c,h,s)
    for s in [-1,1]:
        m.oval(s*84,-251,2,21,29,19,skin,9)
        m.oval(s*94,-253,15,10,17,8,shadow,8)
        up=[246,237,231,230,235,245] if not b else [246,242,238,234,235,240]
        band([22,28,39,52,65,72],up,[248,264,276,275,266,248],'fff7e9',2,s)
        iris=[240,232,229,229,233,240] if not b else [244,241,239,237,237,240]
        band([26,30,37,47,51,54],iris,[263,272,277,276,270,261],'173c8c',3,s)
        band([26,30,37,47,51,54],iris,[248,257,262,261,255,247],ink,4,s)
        oval(s,40,270,7,4,'3562ba',4)
        oval(s,34,241 if not b else 246,3,4,'fffef9',5)
        band([21,29,40,53,65,74],[y-(9 if not b else 7) for y in up],[v+2 for v in up],ink,6,s)
        if not b:
            m.patch([(s*x,-y,depth(x,y)+6) for x,y in [(59,233),(78,231),(70,248)]],ink)
        brow=[216,210,206,208] if not b else [224,217,213,212]
        band([18,31,48,61],brow,[v+t for v,t in zip(brow,[5,7,6,2])],dark,3,s)
    oval(1,0,281,4.5,3.5,shadow,1.5)
    band([-9,0,9],[305,304,305],[306,307,306],'8e493c',2,1)
    m.group='Cabello'
    # The lower contour of the fringe flows into the sides and nape.
    outline=[(0,209),(16,164),(32,193),(46,211),(61,218),(76,221),
             (90,223),(105,261),(122,284),(149,301),(180,306)]
    sections=[]
    for j,(y,w,d,z) in enumerate([(0,103,107,-2),(0,109,114,-3),
                                  (0,103,108,-5),(137,87,90,-6),
                                  (114,62,65,-7),(101,30,31,-6),(99,8,9,-5)]):
        ring=[]
        for k in range(28):
            t=tau*k/28
            a=k*360/28
            if a>180:a-=360
            bottom=np.interp(abs(a),*[list(v) for v in zip(*outline)])
            if a<0 and a>=-90 and not b:
                bottom=np.interp(-a,[0,13,28,45,64,78,90],[201,212,219,229,239,244,225])
            if b:
                bottom=np.interp(a,[-180,-100,-67,-51,-39,-26,-13,0,13,26,39,51,70,100,180],
                                [267,224,206,223,192,218,181,201,214,187,215,194,221,226,267])
            if b and abs(a)>130:bottom=253+(bottom-253)*.3
            yy=[bottom,bottom*.59+66,bottom*.21+121][j] if j<3 else y
            if j==0 and bottom>235:
                f=(bottom-235)/85
                ring.append((w*sin(t)*(1-.33*f),-yy,z+d*cos(t)*(1-.4*f)))
            else:ring.append((w*sin(t),-yy,z+d*cos(t)))
        sections.append(ring)
    m.bridge(sections,lambda j,i:dark if j==0 and 1<=i<=15 else hair,False)
    # Tuck the hairline inside the head.
    m.bridge([[(x*.73,-215,(z+3)*.72) for x,y,z in sections[0]],sections[0]],dark,False)
    m.face(sections[-1],hair)
    if not b:
        m.group='Moño'
        m.oval(61,-113,-126,60,57,57,hair,12)
        m.oval(53,-137,-109,40,39,42,dark,10)
        for s in [-1,1]:
            m.tube([(80*s,-201,49,17,15),(85*s,-235,47,17,17),
                    (88*s,-270,56,16,16),(102*s,-295,67,14,13),
                    (108*s,-314,55,11,12),(99*s,-325,37,8,8),(78*s,-326,30,1.2,2)],
                   lambda j,i:hair if i<3 else dark,7)
    else:
        for s in [-1,1]:
            m.tube([(84*s,-189,31,17),(91*s,-216,32,15),(84*s,-247,35,4)],hair,6)
        m.tube([(-16,-180,95,24,15),(-25,-203,99,18,13),(-41,-222,98,2,3)],hair,6)
