"""Parametric sewing surfaces. Coordinates in the original Ellen bind space, in metres."""
from math import sin,cos,pi,sqrt
import math,struct
import numpy as np

def sleeve_point(side,t,r,a):
    x,y,z=(.099+.30*t,1.329-.36*t,-.031-.005*sin(pi*t))
    return (side*(x+.769*r*sin(a)),y+.64*r*sin(a),z+r*cos(a))

def unit(v):
    return v/max(1e-9,np.linalg.norm(v))

class Mesh:
    def __init__(self):
        self.vertices=[]
        self.quads=[]
        self.layers=[]
        self.layer=0

    def grid(self,nu,nv,fn,color,group=0,flex=0,wrap=False):
        first=len(self.vertices)
        width=nu if wrap else nu+1
        for j in range(nv+1):
            for i in range(width):
                u,v=i/nu,j/nv
                c=color(u,v) if callable(color) else color
                f=flex(u,v) if callable(flex) else flex
                self.layers.append(self.layer)
                self.vertices.append((*fn(u,v),u,v,int(c),group,int(255*min(1,max(0,f))+.5)))
                if j and i<nu:
                    a=first+i+width*(j-1)
                    b=first+(i+1)%width+width*(j-1)
                    self.quads.append((a,b,b+width,a+width))

    def loft(self,rows,color,group=0,flex=0,n=60):
        def section(u,v):
            y,x,z,d=rows[round(v*(len(rows)-1))]
            return x*sin(u*2*pi),y,d+z*cos(u*2*pi)
        self.grid(n,len(rows)-1,section,color,group,flex,True)

    def ball(self,center,radii,color,group=0,flex=0,n=12):
        if np.isscalar(radii):radii=(radii,)*3
        def pt(u,v):
            a=pi*2*u
            b=(v-.5)*(pi-.005)
            return (center[0]+radii[0]*sin(a)*cos(b),center[1]+radii[1]*sin(b),center[2]+radii[2]*cos(a)*cos(b))
        self.grid(n,max(4,n//2),pt,color,group,flex,True)

    def tube(self,points,radius,color,group=0,flex=0,n=8):
        path=np.asarray(points,float)
        frames=[]
        axis=np.array([0.,0.,1.])
        for i,p in enumerate(path):
            t=unit(path[min(i+1,len(path)-1)]-path[max(i-1,0)])
            if abs(t@axis)>.998:axis=np.eye(3)[np.argmin(np.abs(t))]
            other=unit(np.cross(t,axis))
            axis=unit(np.cross(other,t))
            frames.append((axis,other))
        def pt(u,v):
            i=round(v*(len(path)-1))
            a,b=frames[i]
            r=radius(v) if callable(radius) else radius if np.isscalar(radius) else radius[i]
            return path[i]+r*(cos(u*pi*2)*a+sin(u*pi*2)*b)
        self.grid(n,len(path)-1,pt,color,group,flex,True)

    def sleeve(self,side,rows,color,n=32):
        def pt(u,v):
            t,r=rows[round(v*(len(rows)-1))]
            a=2*pi*u
            folds=.047*sin(9*a+.6*sin(7*t))+.024*sin(13*a+11*t)+.019*cos(5*a-13*t)
            return sleeve_point(side,t,r*(1+folds*sin(t*pi)),a)
        self.grid(n,len(rows)-1,pt,color,1 if side<0 else 2,
                  lambda u,v:.58*sin(pi*v)**2,True)

    def contacts(self):
        """Pair overlapping panels by height and azimuth, from lining out."""
        pairs=np.zeros(len(self.vertices),dtype=np.uint16)
        if not max(self.layers):
            return pairs
        from scipy.spatial import cKDTree
        layers=np.array(self.layers)
        p=np.array(self.vertices)[:,:3]
        unit=p[:,(0,2)]/np.maximum(1.e-6,np.linalg.norm(p[:,(0,2)],axis=1,keepdims=True))
        cells=np.column_stack([p[:,1],unit*.19])
        for k in range(2,5):
            inner=np.flatnonzero(layers==k-1)
            outer=np.flatnonzero(layers==k)
            _,near=cKDTree(cells[inner]).query(cells[outer],k=6)
            for i,ids in zip(outer,inner[near]):
                diff=p[i]-p[ids]
                gaps=diff[:,(0,2)]@unit[i]
                ok=(gaps>.001)&(gaps<.078)&(np.linalg.norm(cells[ids]-cells[i],axis=1)<.024)
                if ok.any():pairs[i]=ids[np.argmax(ok)]+1
        return pairs

    def serialize(self):
        buf=bytearray(struct.pack('<II',len(self.vertices),len(self.quads)))
        for (x,y,z,u,v,c,g,f),inside in zip(self.vertices,self.contacts()):
            buf+=struct.pack('<3f2HIBBH',x,y,z,round(u*65535),round(v*65535),c,g,f,inside)
        buf+=np.asarray(self.quads,dtype='<u2').tobytes()
        assert len(self.vertices)<65536
        return buf
