from sport import body
from head import head
from form import Model

# Both drawings use a common baseline. Fit the final silhouette in metres.
for boy in (False,True):
    m=Model()
    skin='ce815e' if boy else 'ffccaa'
    head(m,boy,skin)
    body(m,boy,skin)
    for group,_,face in m.faces:
        for p in face:
            p[0]*=1.62 if boy else 1.60
            p[1]=(1092+p[1])*(1.785 if boy else 1.60)
            p[2]*=1.60
    m.save('sol' if boy else 'luna')

    def width_at(height):
        xs=[]
        for _,_,face in m.faces:
            for a,b in zip(face,face[1:]+face[:1]):
                if (a[1]<height)!=(b[1]<height):
                    xs.append(a[0]+(b[0]-a[0])*(height-a[1])/(b[1]-a[1]))
        return max(xs)-min(xs)

    scale=1.785 if boy else 1.6
    shoulder=width_at((1092-392)*scale)
    crown=width_at((1092-186)*scale)
    assert .74 < shoulder/crown < (.99 if boy else .84)
    print(f'Shoulder span {shoulder:.1f} mm, head with hair {crown:.1f} mm, ratio {shoulder/crown:.3f}')
