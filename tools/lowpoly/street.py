from form import *

navy='19284a'
teal='146080'
white='fffafb'
gold='ffac48'
cherry='cb2550'
ink='292039'

def shoe(m,b,s,x):
    m.group='Zapatillas'
    angle=s*(.49 if b and s<0 else .18 if b else .115)
    def place(p):
        a,y,z=p
        return np.array([x+a*cos(angle)+z*sin(angle),y,z*cos(angle)-a*sin(angle)])
    m.transform=place
    accent,trim,base,sole=('e65f61','ffc27f','ffedcf','a38bca') if b else (gold,'ffcb64','fffefd','f69e45')
    # Asymmetric footprint, upturned toe and contrasting sole.
    plan=[(0,201),(55,190),(75,159),(76,113),(70,52),(70,-23),(56,-65),(0,-77),
          (-56,-65),(-70,-23),(-70,52),(-76,113),(-75,159),(-55,190)]
    rings=[]
    for y,w,d in [(0,.94,.95),(10,1,1),(40,1.03,1),(49,1,1),(72,.97,.95),(89,.88,.88),(124,.91,.55),(162,.94,.42),(175,.93,.41)]:
        rings.append([(a*w,y+max(z-142,0)*(.3 if y<70 else .12),z*d-42*(1-d)) for a,z in plan])
    def panel(j,k):
        if j==0:return accent if k<2 or k>11 else sole
        if j<=2:return sole if 4<=k<=9 and b else 'ffe6ce'
        if j==3:return trim if k<3 or k>10 else base
        if j==4:return accent if 4<=k<=9 else base
        if j==5:return trim if 4<=k<=9 else base
        return base if j==6 else accent
    m.bridge(rings,panel)
    m.tube([(0,88,131,45,12),(0,151,85,50,13),(0,206,83,47,12)],trim,6)
    for y,z in [(106,141),(125,121),(144,108),(164,108)]:
        m.line([(-47,y,z-13),(0,y+1,z),(47,y,z-13)],6,base if b else 'fac076')
    m.oval(0,186,99,19,15,6,base,6)
    m.patch([(-10,192,106),(0,181,106),(10,192,106)],accent)
    for side in [-1,1]:
        m.patch([(side*75,y,z) for y,z in [(61,44),(91,108),(88,75)]],accent)
        m.patch([(side*75,y,z) for y,z in [(61,44),(88,75),(125,14),(89,32)]],accent)
    m.transform=lambda p:p

def legs(m,b,skin):
    for s in [-1,1]:
        x=(211 if b else 111)*s
        if b:
            m.group='Cargo'
            denim='939fe7'
            depth='626fbe'
            pants=m.loft([(179,75,79,x),(203,81,83,x),(215,104,89,x+11*s),(239,92,96,x),
                    (264,114,109,x-13*s),(310,131,122,x+6*s),(388,129,117,x),(415,103,103,x-19*s),
                    (451,113,106,x-20*s),(584,116,109,x-42*s),(732,108,117,x-65*s),(865,106,123,113*s),
                    (928,102,114,103*s),(975,92,104,95*s)],
                   lambda j,i:depth if j in [0,1,3,4,6] else '818ed9' if j in [2,5,7] else denim,9,.5,power=.83)
            # Slanted folds integrated in the leg, not free-standing flaps.
            start=len(m.faces)-((len(pants)-1)*9+2)
            for _,_,poly in m.faces[start:]:
                for p in poly:
                    if p[1] in (215,239,264,310,388,415):
                        p[1]+=s*.18*(p[0]-x)+.08*p[2]
            m.group='Bolsillos'
            m.loft([(605,45,70,247*s,23),(617,55,78,246*s,25),
                    (743,52,78,226*s,25),(772,44,78,221*s,25)],'838fd9',8,.5,.48)
            m.loft([(714,58,85,237*s,26),(760,59,85,232*s,26),(773,49,80,228*s,26)],'a2adf3',8,.5,.48)
            m.oval(255*s,731,111,7,7,4,'f3cc90',6)
        else:
            m.group='Piernas'
            m.loft([(211,44,46,x),(298,50,51,x),(411,59,60,x+3*s,-15),
                    (464,54,53,x+1*s,-10),(511,51,56,x-4*s,3),(550,56,60,x-7*s,3),
                    (678,67,73,x-15*s,0),(741,70,72,x-19*s,0),(819,57,60,x-31*s,0)],
                    lambda j,i:skin if j<6 else 'f7ae9e',10,.5)
            m.group='Calcetas'
            m.loft([(141,55,54,x),(212,54,53,x),(295,58,59,x),(302,58,59,x),(315,58,59,x),
                    (321,58,59,x),(334,58,59,x)],lambda j,i:[navy,navy,cherry,navy,'fff6da',navy][j],10,.5)
        shoe(m,b,s,x)
    if b:
        m.group='Cintura'
        m.loft([(811,173,106),(903,198,124),(993,171,114),(1017,164,109)],'969ee7',12,.5,.76)
        m.loft([(972,180,120),(1011,177,119)],'797ece',12,.5,.76)
        for s in [-1,1]:
            m.line([(s*98,972,115),(s*123,931,110),(s*168,900,84)],3,'6067ac')
            m.line([(s*6,994,123),(s*12,931,129),(s*17,877,135)],3,'616db4')
        m.oval(0,992,122,10,10,6,'ffe3a1',6)
    else:
        m.group='Falda plisada'
        rings=[]
        for y,w,d in [(687,201,150),(708,199,148),(803,174,132),(915,143,111),(982,132,108)]:
            row=[]
            for i in range(54):
                t=tau*(i//3+[0,.08,.90][i%3])/18
                f=(1-.096*(982-y)/295) if i%3==0 else 1
                row.append((w*f*sin(t),y+5*sin(3*t),d*f*cos(t)))
            rings.append(row)
        m.bridge(rings,lambda j,i:['141f3c','21335b' if j else '1a2b50','18264a'][i%3],False)
        m.loft([(790,144,111),(950,125,95)],navy,12)

def hand(m,b,s,x,y,z,skin):
    m.group='Manos'
    size=1.1 if b else .94
    def place(p):
        a,h,c=p*size
        return np.array([x+s*(a-h*.14),y+h,z+c])
    first=len(m.faces)
    m.transform=place
    m.loft([(-50,29,24,0,4),(-33,36,28,0,4),(1,29,23),(31,26,22)],skin,8,.5,.83)
    for j in range(4):
        a=(j-1.5)*16
        h=[-95,-108,-102,-87][j]
        m.tube([(a,-39,6,7.8,12),(a*1.13,-70,11,7.9,10),
                (a*1.23,h,20,6,7),(a*1.21,h-3,21,4,4)],skin,5)
    m.tube([(-21,-7,10,15),(-36,-32,22,13),(-43,-54,37,10),(-40,-62,39,7)],skin,6)
    if s<0:
        for _,_,f in m.faces[first:]:f.reverse()
    m.transform=lambda p:p

def sleeves(m,b,skin):
    for s in [-1,1]:
        if not b:
            m.group='Mangas globo'
            m.tube([(122*s,1243,0,52),(153*s,1227,0,66),(180*s,1181,2,71,76),(211*s,1123,3,68,70),
                    (245*s,1065,-5,72,78),(274*s,1005,8,87,88),(294*s,948,22,88,82),
                    (305*s,914,35,51,54)],'f6fcff',9)
            m.tube([(301*s,922,33,54),(304*s,908,37,53),(307*s,899,40,52),
                    (309*s,889,43,50),(311*s,877,47,46)],
                    lambda j,i:[gold,white,gold,'ec8239'][j],9)
            hand(m,b,s,s*311,867,48,skin)
        else:
            m.group='Brazos'
            m.tube([(198*s,1280,0,60),(244*s,1178,4,51),(288*s,1052,-4,40),
                    (311*s,1004,0,44),(346*s,909,16,32),(359*s,861,30,28)],skin,8)
            m.group='Camiseta'
            m.tube([(141*s,1322,0,50),(184*s,1310,0,65),(219*s,1262,0,78),(260*s,1187,2,84),(264*s,1176,2,86)],
                   lambda j,i:'ffdcbb' if j==3 else white,8)
            hand(m,b,s,358*s,862,33,skin)

def emblem(m):
    # Embroidered tiger mask on the back of the varsity jacket.
    m.group='Tigre'
    def motif(path,c,h=0):
        m.patch([(x,y+1104,-133-h+abs(x)*.19) for x,y in path],c,True)
    for s in [-1,1]:
        def side(path,c,h):motif([(s*x,y) for x,y in path],c,h)
        side([(33,47),(55,83),(86,83),(95,49),(66,25)],ink,0)
        side([(47,44),(62,73),(79,75),(87,53),(63,33)],gold,2)
        side([(55,43),(72,63),(80,52),(68,32)],cherry,3)
        side([(0,62),(48,55),(86,26),(83,-27),(38,-61),(0,-73)],'ff822f',4)
        side([(66,18),(99,17),(81,-8),(25,-23),(15,7)],'ffb538',6)
        side([(54,-4),(99,1),(80,-30),(40,-56),(12,-26)],'fff3ce',8)
        side([(14,14),(72,32),(49,4),(28,-2)],ink,10)
        side([(23,12),(54,19),(43,9),(30,5)],white,11)
        side([(72,36),(42,31),(59,49)],ink,9)
        side([(74,-12),(102,-4),(86,-21)],ink,10)
        side([(37,54),(12,62),(18,28)],ink,10)
        side([(9,6),(28,-22),(30,-42),(0,-58),(0,-10)],ink,13)
        side([(0,-24),(17,-10),(43,-23),(34,-35),(9,-34)],white,14)
        side([(28,-29),(13,-30),(20,-46)],white,15)
        side([(11,-65),(20,-50),(0,-43),(0,-62)],cherry,15)
    motif([(-17,-12),(17,-12),(0,-27)],ink,18)
    motif([(-11,-12),(10,-12),(0,-19)],cherry,19)
    motif([(-9,61),(9,61),(0,23)],ink,9)

def jacket(m):
    m.group='Chaqueta'
    m.loft([(942,146,109),(977,160,119),(1045,160,119),(1150,174,128),
            (1236,173,109),(1271,147,91),(1298,74,63)],teal,12,0,.84)
    m.loft([(939,154,116),(949,154,116),(960,155,117),(976,161,121)],
           lambda j,i:[gold,'fff8ce',teal][j],12,0,.83)
    m.tube([(0,1261,1,89,78),(0,1295,1,81,73),(0,1309,0,71,67)],gold,12)
    m.group='Cuello marinero'
    m.patch([(-70,1282,103),(-28,1189,136),(28,1189,136),(70,1282,103)],white)
    m.patch([(-38,961,124),(38,961,124),(42,1152,132),(-42,1152,132)],navy)
    for s in [-1,1]:
        m.line([(s*36,953,119),(s*42,1144,130),(s*42,1205,119),(s*85,1274,82)],3,'143451')
        m.patch([(s*62,1295,91),(s*93,1265,105),(s*25,1168,144),(0,1178,144)],navy)
        m.line([(s*66,1293,95),(s*83,1268,110),(s*20,1184,145)],4,white)
        m.patch([(s*24,1169,141),(s*64,1081,136),(s*43,1090,144),
                 (s*30,1070,144),(s*4,1155,147)][:3],cherry)
        m.patch([(s*24,1169,141),(s*43,1090,144),(s*30,1070,144),(s*4,1155,147)],cherry)
        m.patch([(0,1165,149),(s*16,1120,149),(s*8,1147,152)],'8f1647')
        m.line([(s*85,1036,109),(s*131,986,77)],8,white)
    m.oval(0,1178,142,26,21,18,cherry)
    emblem(m)

def tee(m):
    m.group='Camiseta'
    m.loft([(1003,202,135),(1021,201,132),(1128,188,116),(1230,202,128),
            (1321,198,114),(1358,169,95),(1397,76,66)],lambda j,i: 'ffedde' if j==0 else white,12,0,.77)
    m.loft([(1382,97,86),(1394,85,78),(1405,72,65)],'cec4fb',12)
    # Small racing pennant on the chest.
    for k,c in enumerate(['ff605c','ffcd49','787ade']):
        x=-130+25*k
        m.patch([(x,1250,122),(x+19,1250,124),(x+38,1281,121),(x+19,1281,120)],c)
    m.group='Bandolera'
    path=[(102,1342,-100),(111,1377,-54),(114,1390,-8),(120,1378,46),(148,1338,98),(176,1223,123),
          (204,1115,132),(233,1035,132)]
    m.tube([(*p,17,8) for p in path],ink,6)
    m.tube([(102,1342,-100,17,8),(110,1230,-126,17,8),(159,1142,-117,17,8),
            (211,1064,-63,17,8),(230,1040,45,17,8)],ink,6)
    m.tube([(214,1084,133,22,10),(219,1066,134,22,10)],'ffc761',6)
    m.loft([(887,48,49,259,101),(901,59,55,257,102),(1019,59,55,226,105),
            (1036,52,53,224,102)],'854038',8,.5,.55)
    m.loft([(932,56,25,248,151),(947,59,24,246,151),(993,57,24,233,150)],
           'b95d39',8,.5,.52)
    m.line([(193,974,173),(242,974,178),(282,974,170)],4,'ffd36e')
    m.oval(214,963,178,5,12,4,'ffcc50',6)

def body(m,boy,skin):
    m.group='Cuello'
    y=1448 if boy else 1348
    m.loft([(y-103,70,66),(y-47,51,50),(y+6,49,52),(y+75,61,63)],
           mix(skin,'90203e',.24),10)
    legs(m,boy,skin)
    sleeves(m,boy,skin)
    if boy:tee(m)
    else:jacket(m)
    # Weight over one leg, with the other foot slightly forward.
    active=False
    for name,_,poly in m.faces:
        if name=='Cuello':active=True
        if not active:continue
        for p in poly:
            x,y,z=p
            if y<910:
                f=min(1,max(0,(910-y)/700))
                p[0]+=(-14 if boy else 22)*f
                p[2]+=(27 if x>0 else -27)*f
            if name=='Manos':
                p[0]+=(-1 if x>0 else 1)*max(0,862-y)*.22
