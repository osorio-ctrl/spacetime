"""Hand-authored polygon lofts. Dimensions in mm, Y up, Z forward."""
import json
import struct
from math import sin,cos,pi,sqrt,tau
from pathlib import Path
import numpy as np

def unit(x):
    return x/np.linalg.norm(x)

def color(c):
    return np.array(list(bytes.fromhex(c)) if isinstance(c,str) else c, dtype=float)

def shade(c,v):
    return np.clip(color(c)*v,0,255)

def mix(a,b,f):
    return color(a)*(1-f)+color(b)*f

class Model:
    def __init__(self):
        self.faces=[]
        self.group='Base'
        self.transform=lambda p:p
        self.light=unit(np.array([-.56,.79,.68]))

    def face(self,p,c,flat=False):
        a=np.array([self.transform(np.array(pt,dtype=float)) for pt in p])
        n=np.cross(a[1]-a[0],a[2]-a[0])
        assert np.linalg.norm(n)>.00001,(self.group,p)
        n=unit(n)
        if not flat:
            l=n@self.light
            # Two graphic shadow steps and a soft peach edge on the lit side.
            tone=.80 if l<-.34 else .91 if l<.11 else .99 if l<.62 else 1.04
            rgb=shade(c,[tone-.042*(l<.11),tone-.036*(l<.11),tone+.032*(l<.11)])
            if n[0]>.72 and n[1]>.18:rgb=mix(rgb,'ffe294',.19)
        else:rgb=color(c)
        self.faces.append((self.group,list(map(int,np.clip(rgb+.5,0,255))),a.tolist()))

    def bridge(self,rings,c,cap=True,flat=False):
        n=len(rings[0])
        for j,(a,b) in enumerate(zip(rings,rings[1:])):
            for i in range(n):
                k=(i+1)%n
                self.face([a[i],a[k],b[k],b[i]],c(j,i) if callable(c) else c,flat)
        if cap:
            for j,r in [(0,rings[0][::-1]),(len(rings)-2,rings[-1])]:
                self.face(r,c(j,0) if callable(c) else c,flat)
        return rings

    def loft(self,rows,c,n=10,phase=0,power=1,cap=True,flat=False):
        # rows: height, x radius, depth, optional lateral and depth offsets
        rings=[]
        for row in rows:
            y,w,d,x,z=(*row,*([0]*(5-len(row))))
            def sp(t):return np.sign(t)*abs(t)**power
            rings.append([(x+w*sp(sin(tau*(i+phase)/n)),y,z+d*sp(cos(tau*(i+phase)/n))) for i in range(n)])
        return self.bridge(rings,c,cap,flat)

    def tube(self,rows,c,n=8,axis=(0,0,1),cap=True,flat=False,phase=0):
        # Each cross section follows the tangent to the path.
        pts=np.array([r[:3] for r in rows],float)
        rings=[]
        for i,p in enumerate(pts):
            t=unit(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)])
            a=np.cross(t,axis)
            if np.linalg.norm(a)<.01:a=np.cross(t,[0,1,0])
            a=unit(a)
            b=np.cross(a,t)
            r=rows[i][3]
            d=rows[i][-1]
            rings.append([p+r*sin(tau*(j+phase)/n)*a+d*cos(tau*(j+phase)/n)*b for j in range(n)])
        self.bridge(rings,c,cap,flat)

    def oval(self,x,y,z,w,h,d,c,n=8,flat=False):
        self.loft([(y+h*v,w*f,d*f,x,z) for v,f in [(-.975,.23),(-.62,.8),(0,1),(.62,.8),(.975,.23)]],c,n,flat=flat)

    def line(self,pts,width,c,axis=(0,0,1)):
        self.tube([(*p,width) for p in pts],c,5,axis,flat=True)

    def patch(self,pts,c,back=False):
        # Convex patch on a front or rear panel.
        p=np.array(pts)
        if (np.cross(p[1]-p[0],p[2]-p[0])[2]<0)!=back:p=p[::-1]
        self.face(p,c,True)

    def save(self,name):
        out=Path('build/v27')
        out.mkdir(exist_ok=True,parents=True)
        with open('app/src/main/assets/'+name+'.bin','wb') as f:
            f.write(b'LP27')
            for _,rgb,p in self.faces:
                f.write(bytes([len(p),*rgb]))
                f.write((np.array(p)*.001).astype('<f4').tobytes())
        (out/(name+'.json')).write_text(json.dumps(self.faces))
        print(name,len(self.faces),'polygons',sum(len(p)-2 for g,c,p in self.faces),'triangles')
