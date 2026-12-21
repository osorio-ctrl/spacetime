import argparse
from head import head
from form import Model
from sol import build_sol
from sport import body

def build_luna(m):
    skin='ffccaa'
    head(m,False,skin)
    body(m,False,skin)
    for group,_,face in m.faces:
        for p in face:
            p[0]*=1.60
            p[1]=(1092+p[1])*1.60
            p[2]*=1.60

def width_at(model,height,group=None):
    xs=[]
    for part,_,face in model.faces:
        if group and part!=group:continue
        for a,b in zip(face,face[1:]+face[:1]):
            if (a[1]<height)!=(b[1]<height):
                xs.append(a[0]+(b[0]-a[0])*(height-a[1])/(b[1]-a[1]))
    return max(xs)-min(xs)

parser=argparse.ArgumentParser()
parser.add_argument('--sol',action='store_true',help='Build only Sol')
args=parser.parse_args()
if not args.sol:
    luna=Model()
    build_luna(luna)
    assert .74 < width_at(luna,1120)/width_at(luna,1449.6) < .84
    luna.save('luna')

sol=Model()
build_sol(sol)
# Exclude the arms at waist and hip height.
shoulders=width_at(sol,1391)
hips=width_at(sol,927,'Pantalón corto')
waist=width_at(sol,1145,'Camiseta')
assert 1.35 < shoulders/hips < 1.52
assert .76 < waist/hips < .88
sol.save('sol')
