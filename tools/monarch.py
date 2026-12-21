"""Amber monarch. Pattern pieces cut in metres around Ellen's bind pose."""
from math import sin, cos, pi, exp, sqrt

INK = 0x18121B
SATIN = 0x302127
GOLD = 0xED9C53
COPPER = 0xAD5127
CREAM = 0xFFF2D6


def ease(a, b, x):
    t = max(0., min(1., (x - a)/(b - a)))
    return t*t*(3. - 2.*t)


def mix(a, b, t):
    return a + (b-a)*t


def wing(layer, side, u, t):
    """Bias-cut high-low pattern. u goes from the split front to the back."""
    # The three layers fan apart progressively. Each gets a distinct
    # scalloped hem and bows out above the layer below, even near the hips.
    q = 2 - layer
    sweep = ease(.045, .964, u)**1.34
    cut = 1. - ease(.0, .17, u)
    angle = side*(pi*u + (.032+.134*q)*cut*t)
    lobe = abs(sin(pi*(5-layer*.5)*u))**.70
    scallop = abs(sin(pi*(20-layer*2)*u))**.66
    drop = (.177, .227, .278)[layer] + (.209, .345, .481)[layer]*sweep
    drop += (.023+.015*sweep)*lobe + .009*scallop - .016*cut
    d = drop*t
    hip = 1.-exp(-9.2*d)
    pleat = (.009*sin(8*abs(angle)+.9*t) + .005*sin(15*abs(angle)-1.4*t))*t*t
    ease_out = q*(.002 + .018*hip) + pleat
    rx = .096 + .137*hip + .140*d + ease_out
    rz = .072 + .108*hip + .210*d + ease_out
    z = .020 - .055*d - .120*d*d
    return (0. if u == 1. else rx*sin(angle)), 1.048-d, z+rz*cos(angle)


def shade(a, b, t):
    t = max(0., min(1., t))
    return sum(round(mix((a >> k) & 255, (b >> k) & 255, t)) << k for k in (0, 8, 16))


def train(m):
    # Fully opaque gathered underskirt, held close to the legs.
    def lining(u, v):
        a = 2*pi*u
        frill = ease(.5, 1., v)*(.004*sin(24*a)+.003*cos(16*a))
        return ((.092 + .130*(1.-(1.-v)**2) + .012*v + frill)*sin(a),
                1.063-.334*v + frill,
                .02-.016*v + (.079+.104*(1.-(1.-v)**2)+frill)*cos(a))
    m.layer=1
    m.grid(64, 11, lining, lambda u,v: INK if v<.94 else SATIN, 3,
           lambda u,v: .65*v*v, wrap=True)

    for layer in (2,1,0):
        m.layer=4-layer
        cells = (5, 5, 4)[layer]
        for side in [-1, 1]:
            def point(u, v, lift=0.):
                x, y, z = wing(layer, side, u, v)
                return x+lift*side*sin(pi*u), y+lift*.38, z+lift*cos(pi*u)

            def nectar(u, v):
                # Amber film, shaded umber inside the folds, pale near the margin.
                warmth = ease(.12, .91, v)
                crown = abs(sin(pi*u*cells))
                a = shade(0x3A1A1B, (0xEF751E, 0xDD5118, 0xBF4318)[layer], warmth)
                orange = shade(a, 0xFFBA48, warmth*(.05+.48*crown)*(.75+.25*cos(v*17+u*11)))
                if layer == 2:
                    return shade(orange, 0x461E23, .76*ease(.29, .93, u))
                return orange

            def freedom(u, v):
                return (.65+.15*layer)*v*v


            # Stretch inked margins further inward between each orange cell.
            def margin(u):
                return .808 + .091*abs(sin(pi*u*cells))**.42 + .014*abs(sin(pi*u*cells*4))

            # Butt the lining up to the black band, so the border is visible
            # from inside as well, even at grazing angles under the train.
            m.grid(cells*20, 12, lambda u,v: point(u, margin(u)*v),
                   lambda u,v: nectar(u, margin(u)*v), 3,
                   lambda u,v: freedom(u, margin(u)*v))
            m.grid(cells*20, 2, lambda u,v: point(u, mix(margin(u), 1., v)),
                   INK, 3, lambda u,v: freedom(u, mix(margin(u), 1., v)))
            # The primary ribs divide the panels. Narrow curved secondary veins
            # branch from each rib so the cells fan out from the waist.
            def vein(start, end, low, high, width, curve=0.):
                def rib(u, v):
                    p = mix(start, end, v)+curve*sin(v*pi)+width*(u-.5)
                    return point(max(0., min(1., p)), mix(low, high, v), .0021)
                m.grid(1, 14 if low == 0 else 9, rib, INK, 3,
                       lambda u,v: freedom(u, mix(low, high, v)))

            for k in range(cells+1):
                vein(k/cells, k/cells, 0., .89, .015)
                if layer==2 and k>=2:
                    m.grid(1, 14, lambda u,v:point(min(1.,k/cells+.012*(u-.5)), .89*v, -.0025),
                           INK, 3, lambda u,v:freedom(u,.89*v))
            for k in range(cells):
                mid = (k+.5)/cells
                vein(mid-.042, mid-.059, .35, .926, .0072, .018)
                vein(mid-.042, mid+.046, .35, .926, .0072, .015)
                vein((k+1)/cells, mid+.025, .62, .674, .006, .004)

            # Pair the small ivory scales in the black fringes. Flat, tangent
            # discs with the same skirt weight as the fabric beneath them.
            for i in range(4*cells):
                u = (i+.5)/(4*cells)
                v = mix(margin(u), 1., .49)
                growth = .92+.38*sin(u*pi*.78)
                for offset, dv, size in [(0,0,.0057), (.019,.01,.0027)]:
                    uu, vv = u+offset, v+dv
                    radius = size*growth
                    def disc(a, b):
                        # Square-to-disk warp avoids a collapsed fan at the pole.
                        x, y = 2*a-1., 2*b-1.
                        return point(uu+radius*x*sqrt(1.-.5*y*y)/(.84+.55*uu),
                                     vv+radius*y*sqrt(1.-.5*x*x)/(.275+.37*uu), inset)
                    for inset in ([.0021,-.0021] if layer==2 and u>.35 else [.0021]):
                        m.grid(2, 2, disc, CREAM, 3, freedom(uu, vv))


# Torso radii and centreline at successive heights. The neckline closes over
# the existing neck, whose centre is behind the waist in Ellen's A-pose.
BODY = [(1.02,.109,.078,.017), (1.047,.094,.068,.022),
        (1.08,.078,.061,.023), (1.106,.075,.060,.022),
        (1.143,.083,.067,.016), (1.173,.091,.074,.014),
        (1.195,.099,.086,.017), (1.219,.109,.100,.016),
        (1.240,.113,.103,.012), (1.260,.116,.096,.005),
        (1.284,.122,.084,-.005), (1.305,.129,.074,-.013),
        (1.322,.130,.064,-.021), (1.335,.124,.056,-.029),
        (1.345,.105,.047,-.030), (1.356,.068,.042,-.031),
        (1.363,.045,.037,-.031), (1.375,.029,.032,-.026),
        (1.390,.026,.030,-.025)]


def skin(y):
    for low, high in zip(BODY, BODY[1:]):
        if y <= high[0]:
            return tuple(mix(a,b,(y-low[0])/(high[0]-low[0])) for a,b in zip(low[1:],high[1:]))
    return BODY[-1][1:]


def trunk(angle, y, lift=0.):
    x, z, c = skin(y)
    return (x+lift)*sin(angle), y, c+(z+lift)*cos(angle)


def neckline(angle):
    heart = max(cos(angle), 0.)
    return 1.229 + heart*(.074-.040*exp(-18.*(1.-heart))) + .003*sin(14*angle)**2


def corset(m):
    m.loft(BODY[:6:-1], 0xFFDECF)
    def panel(u, v):
        a = 2*pi*u
        return trunk(a,mix(neckline(a),1.041,v),.0045)
    def silk(u, v):
        return shade(0x110E18, SATIN, .22+.54*cos(2*pi*u*10)**2+.16*sin(7*v))
    m.grid(84, 16, panel, silk, wrap=True)
    # Piped neckline, petal lace and gold stitches.
    m.grid(144, 2, lambda u,v: trunk(2*pi*u,neckline(2*pi*u)-.012*v,.0065), INK, wrap=True)
    m.grid(144, 1, lambda u,v: trunk(2*pi*u,neckline(2*pi*u)-.008-.002*v,.0073),
           GOLD, wrap=True)
    # Turn the top seam inwards towards the shoulder.
    m.grid(96, 1, lambda u,v: trunk(2*pi*u,neckline(2*pi*u)-.001*v,.0065-.008*v),
           INK, wrap=True)
    for i in range(32):
        a = i*2*pi/32
        m.ball(trunk(a, neckline(a)-.004, .0075), (.0018,.0018,.0018), CREAM, n=6)
    # The curved princess seams return under the waist sash.
    for s in (-1, 1):
        for angle in (.39,.91,1.58,2.45):
            def seam(u,v):
                a = s*(angle + .105*sin(pi*v) + .04*(u-.5))
                return trunk(a, mix(neckline(a)-.011,1.048,v), .0068)
            m.grid(1, 18, seam, COPPER if angle < 1. else SATIN)
        # Straps follow both shoulder arcs and cross at centre back.
        points = [(s*.076,1.269,.081),(s*.079,1.29,.059),(s*.083,1.308,.042),
                  (s*.088,1.325,.026),(s*.088,1.34,.014),(s*.088,1.347,-.002),
                  (s*.088,1.35,-.025),(s*.088,1.348,-.049),(s*.086,1.341,-.069)]
        for j in range(1,20):
            t = j/19
            x = s*mix(.086,-.078,t)
            y = mix(1.341,1.223,t)
            rx, rz, cz = skin(y)
            z = cz-rz*sqrt(max(0.,1.-(x/rx)**2))-.010-.002*s
            points.append((x,y,z))
        def strap(u,v):
            x,y,z=points[round(v*(len(points)-1))]
            return x+.016*(u-.5),y,z
        m.grid(4,len(points)-1,strap,lambda u,v: COPPER if u in (0,1) else INK)

    # Satin waist cinch, two gold selvedges and a crossed cord through eyelets.
    for y,w,c,pad in [(1.081,.046,INK,.013),(1.081,.004,GOLD,.014),
                      (1.042,.004,GOLD,.015),(1.068,.011,COPPER,.015)]:
        m.grid(52,2,lambda u,v:trunk(2*pi*u,y-w*v,pad),c,wrap=True)
    for s in [-1,1]:
        def sash(u,v):
            x = .007+.039*v+.016*sin(2*pi*v)
            y = 1.062-.146*v+.006*v**5*sin(pi*u)
            z = .110+.108*(1.-exp(-2.*v))+.016*v-.007*sin(2*pi*v)
            return s*x+.024*(u-.5), y, z+.002*sin(pi*u)
        m.grid(5,18,sash,lambda u,v:GOLD if u in (0,1) else SATIN,3,lambda u,v:.29*v*v)
    m.ball((0,1.061,.106),(.019,.013,.008),GOLD)
    m.ball((0,1.061,.114),(.014,.010,.005),0xA6431E)
    for j in range(5):
        y = 1.183-.022*j
        for s in (-1,1):
            m.ball(trunk(s*.223,y,.009),(.0036,.0036,.0036),GOLD,n=8)
            if j<4:
                m.tube([trunk(s*.223*(1.-2*t/8),y-.022*t/8,.011+s*.001)
                        for t in range(9)],.00175,COPPER,n=6)


def bow(m, back):
    # Hollow silk loops, central fastening and forked, loose tails.
    direction = -1. if back else 1.
    scale = 1. if back else .31
    y0 = 1.066 if back else 1.248
    z0 = -.078 if back else .118
    group = 4 if back else 0
    for s in (-1,1):
        def loop(u,v):
            a = 2*pi*u
            span = .016+.155*v
            bulge = max(.05,sin(v*pi)**.45)
            x = s*span
            y = .030*v+(.021+.055*v)*(.09+.91*bulge)*sin(a)
            z = .025*bulge+(.012+.022*v)*bulge*cos(a)-.029*v
            return x*scale, y0+y*scale, z0+z*scale*direction
        def band(u,v):
            if .77<v<.89:
                return GOLD
            return shade(INK, 0x935035, (.16+.70*abs(sin(pi*u*3)))*sin(v*pi))
        m.grid(20,14,loop,band,group,lambda u,v:.25*v*v,wrap=True)

        def ribbon(u,v):
            t = v*(1.-.083*sin(pi*u)*v**6)
            width = (.026+.018*t)*scale+.002
            x = s*(.013+.116*t+.027*sin(t*pi*2.))*scale+width*(2*u-1)
            y = y0 - (.386 if back else .059)*t
            # The long tails drape outside the train, not through it.
            depth = .13*t+.146*(1.-exp(-3.3*t))+.006*sin(13*t) if back else .006*sin(t*pi)-.025*t*t
            return x,y,z0+direction*(depth+scale*.006*sin(u*pi))
        m.grid(8,22,ribbon,lambda u,v:GOLD if u in (0,1) else INK if u<.5 else SATIN,
               group,lambda u,v:(.76 if back else .08)*v*v)
    m.ball((0,y0,z0),(.026*scale,.032*scale,.034*scale),INK,group)
    m.ball((0,y0,z0+direction*.030*scale),(.018*scale,.023*scale,.011*scale),GOLD,group)
    m.ball((0,y0,z0+direction*.039*scale),(.012*scale,.017*scale,.007*scale),0xDA4818,group)


def make(m):
    corset(m)
    train(m)
    m.layer=0
    bow(m,False)
    bow(m,True)
