"""Hand-drafted autumn toggle coat. Bind coordinates use metres, +Z forward."""
from math import sin, cos, exp, tau, pi, sqrt
import numpy as np

OLIVE, HEM, PANEL = 0x554932, 0x453922, 0x66573C
BURNT, GINGER, RUST = 0xC45220, 0xEF812F, 0x7D3C2D
WALNUT, BARK, HIDE = 0x442719, 0x311D17, 0x71381E
MILK, FLEECE, OAT = 0xFFF4DB, 0xFCE6C5, 0xE9CDAA
BRASS, THREAD = 0xC39253, 0xAE8A59

# Height, half width, depth, offset. Keep enough ease over raised
# knees for the skirt to bend with the thighs.
_CUT = np.array([
    [.588, .240, .191, .006],
    [.597, .245, .194, .006],
    [.620, .244, .195, .006],
    [.706, .225, .180, .005],
    [.811, .202, .163, .005],
    [.902, .188, .151, .002],
    [.988, .170, .135, .006],
    [1.058,.162, .123, .008],
    [1.110,.158, .120, .010],
    [1.176,.164, .129, .010],
    [1.227,.167, .136, .008],
    [1.265,.162, .129, .003],
    [1.306,.148, .107,-.004],
    [1.334,.122, .086,-.009],
    [1.358,.066, .062,-.016],
])
# Distance from shoulder, then radii normal to arm and along +Z.
_SLEEVE = np.array([
    [-.045,.037,.055],[.000,.064,.078],[.046,.076,.087],
    [.077,.075,.085],[.141,.071,.081],[.200,.067,.074],
    [.229,.061,.069],[.254,.066,.072],[.293,.071,.077],
    [.331,.075,.078],[.369,.073,.074],[.393,.066,.066],
    [.403,.056,.057],[.411,.045,.046],
])

def _section(table, t):
    return [float(np.interp(t, table[:,0], col)) for col in table.T[1:]]

def _body(a, y, offset=0):
    width, depth, z = _section(_CUT,y)
    # Vary the diagonal compression creases at waist, relaxed shoulder
    # folds and the shallower, longer folds at the bottom of each panel.
    waist = exp(-((y-1.046)/.071)**2)
    skirt = min(1., max(0.,(.972-y)/.315))
    fold = (.0038*sin(9*a+y*5) + .0024*sin(17*a-y*4))*skirt
    fold += waist*.0045*sin(68*y+3*sin(4*a)) * sin(a)**2
    fold += .0045*exp(-((y-1.235)/.083)**2)*cos(11*a-14*y)*sin(a)**2
    shape = fold+offset
    return np.array(((width+shape)*sin(a), y+.003*skirt*cos(7*a), z+(depth+shape)*cos(a)))

def _front(x,y,lift=0):
    width = np.interp(y,_CUT[:,0],_CUT[:,1])
    return _body(np.arcsin(x/width),y,lift)

def _sleeve(sign, t, a, lift=0):
    width, depth = _section(_SLEEVE,t)
    bump = exp(-((t-.235)/.055)**2) + .92*exp(-((t-.378)/.041)**2)
    wrinkle = .005*bump*sin(107*t+2.6*cos(2*a)) + .0022*sin(8*a+16*t)
    across = (width+wrinkle+lift)*sin(a)
    z = -.030-.008*max(0,1-abs(t-.233)/.23)+(depth+wrinkle+lift)*cos(a)
    return np.array((sign*(.0988+.648*t+.761*across),1.3076-.761*t+.648*across,z))


def _drop(y):
    return max(0., min(1., (.982-y)/.394))**1.3


def _interpolate(rows, v):
    t = v*(len(rows)-1)
    i = min(int(t),len(rows)-2)
    return rows[i]+(rows[i+1]-rows[i])*(t-i)


def _maple(m, cx, cy, width, h, group, lift, base_to_tip):
    """Folded five-lobed appliqué, with slightly turned points."""
    contour = [(0.,-.63),(.13,-.53),(.24,-.63),(.21,-.38),(.68,-.38),
               (.56,-.21),(1.,.1),(.77,.14),(.82,.39),(.44,.27),(.56,.73),
               (.29,.57),(0.,1.)]
    outline = contour + [(-x,y) for x,y in reversed(contour[1:-1])] + [contour[0]]
    flex = _drop(cy)
    s, c = sin(base_to_tip),cos(base_to_tip)

    def point(x,y,d):
        return _front(cx+x*c*width+y*s*h,cy+y*c*h-x*s*width,lift+d)
    def leaf(u,v):
        x,y=outline[round((len(outline)-1)*u)]
        f=.04+.96*v
        return point(x*f,y*f,.0037*(1-f))
    m.grid(len(outline)-1,3,leaf,lambda u,v: GINGER if v<.37 else BURNT,
           group,flex,wrap=True)
    m.tube([point(0.,-.97,.001),point(0.,0,.0041),point(0.,.72,.0016)],
           .00075,0xFFC373,group,flex,n=5)
    for sign in (-1,1):
        m.tube([point(0.,-.24,.003),point(.47*sign,.23,.0028)],
               .00058,0xF5A14E,group,flex,n=5)


def _pocket(m, side):
    """Angled patch pockets sewn to the front panel."""
    def cut(u,v,d):
        x=.103+(u-.5)*(.093-.016*max(0,v-.78)/.22)+.009*v
        y=.906-.025*u-.127*v-.007*sin(pi*u)*v
        return _front(side*x,y,d)
    def body(u,v):
        d=.005+.009*sin(u*pi)*sin(v*pi)
        return cut(u,v,d)
    def lid(u,v):
        return cut(u,(.295+.125*sin(pi*u))*v-.037,
                   .007+.009*sin(pi*u)*v+.003*v)
    flex=lambda u,v:_drop(.906-.025*u-.127*v)
    m.grid(12,8,body,PANEL,3,flex)
    m.grid(12,4,lid,HEM,3,lambda u,v:_drop(.91-.025*u-.042*v))
    m.tube([lid(i/12,1) for i in range(13)],.0017,HIDE,3,_drop(.846),n=6)
    _maple(m,side*.105,.861,.033,.029,3,.021,side*.26)
    # Small brass snap passes through the base of the appliqué.
    m.ball(_front(side*.104,.849,.025),(.004,.004,.002),BRASS,3,_drop(.849),n=7)


def _closure(m,y):
    """Looped hemp cord, dark carved walnut toggle, ivory horn point."""
    for side in (-1,1):
        x=.061*side
        def tab(u,v):
            w=.009+.007*sin(pi*u)
            return _front(side*(.032+.049*u),y+w*(2*v-1),.007+.002*sin(u*pi))
        m.grid(8,3,tab,HIDE)
        for j in (-1,1):
            m.tube([tab(k/8,.5+.38*j) for k in range(1,8)],.00066,THREAD,n=4)
        m.ball(_front(x,y,.010),(.004,.004,.002),BRASS,n=8)
    for s in (-1,1):
        path=[_front(x,y+s*d,.012+z) for x,d,z in
              [(-.045,.006,0),(-.018,.007,.001),(.017,.009,.004),
               (.038,.008,.002),(.047,.005,0)]]
        m.tube(path,.0025,BARK,n=7)
    def knob(u,v):
        a=u*tau
        x=.048-.085*v
        r=.004+.006*sin(pi*v)**.45-.003*exp(-((v-.52)/.11)**2)
        return _front(x,y+r*sin(a)+.005*(v-.5),.015+r*cos(a))
    m.grid(8,10,knob,lambda u,v: WALNUT if .12<u<.56 else BARK,wrap=True)
    m.ball(_front(.046,y-.002,.015),(.007,.006,.005),BARK,n=8)
    m.grid(8,5,lambda u,v:_front(-.034-.023*v,
                                   y+.003+.009*(1-.96*v)*sin(tau*u)+.006*v*v,
                                   .015+.009*(1-.96*v)*cos(tau*u)),
           MILK,wrap=True)
    m.tube([_front(-.005,y-.008,.02),_front(-.002,y-.002,.024),
            _front(.001,y+.008,.021)],.0023,THREAD,n=7)
    _maple(m,.081,y,.022,.022,0,.015,1.41)


def _shell(m):
    # Panel tessellation follows the pattern's horizontal cuts. Adjacent
    # panels overlap near the upper hip. Their skin groups transition at
    # different heights, so a small facing prevents a gap during twisting.
    for hi,lo,n,group in ((1.358,.970,28,0),(.982,.588,25,3)):
        def y(v):
            return hi+(lo-hi)*v
        def flex(u,v):
            return _drop(y(v))
        def cloth(u,v):
            a=tau*u
            return _body(a,y(v),-.0018*max(0.,(.988-y(v))/.018) if group==0 else 0.)
        m.grid(64,n,cloth,OLIVE,group,flex,wrap=True)
        def placket(u,v):
            return _front((u-.5)*.057,y(v),.004+.0015*sin(pi*u))
        m.grid(5,n,placket,RUST,group,flex)
        for x,color,w,offset in [(-.028,HIDE,.003,.005),(.028,HIDE,.003,.005),
                                 (-.023,THREAD,.0012,.0064),(.023,THREAD,.0012,.0064),
                                 (0.,WALNUT,.010,.0064),(0.,MILK,.0048,.0073)]:
            m.grid(1,n,lambda u,v:_front(x+w*(u-.5),y(v),offset),color,group,flex)
        # Back seam and contrasting piping.
        m.grid(1,n,lambda u,v:_body(pi+(u-.5)*.021,y(v),.0021),HEM,group,flex)
        for a in (-1.57,1.57):
            m.grid(1,n,lambda u,v:_body(a+(u-.5)*.032,y(v),.0021),HEM,group,flex)
    m.grid(64,3,lambda u,v:_body(tau*u,.606-.017*v,.0014),HEM,3,.974,wrap=True)
    m.grid(64,2,lambda u,v:_body(tau*u,.609-.002*v,.0015),THREAD,3,.948,wrap=True)
    m.grid(64,2,lambda u,v:_body(tau*u,.588,.0014-.013*v),HEM,3,1.,wrap=True)
    m.grid(64,5,lambda u,v:_body(tau*u,.588+.067*v,-.0116),HEM,3,
           lambda u,v:_drop(.588+.067*v),wrap=True)
    m.ball(_front(0,1.255,.010),(.007,.011,.005),BRASS,n=8)
    m.tube([_front(x,1.244+y,.014) for x,y in
            [(0,.008),(-.006,-.009),(0,-.012),(.006,-.009),(0,.008)]],
           .0016,BRASS,n=6)
    for height in (1.181,1.088,.993):
        _closure(m,height)
    for side in (-1,1):
        _pocket(m,side)


def _arms(m,side):
    group=1 if side<0 else 2
    def puff(u,v):
        return .55*sin(pi*v)**2
    def point(u,v):
        return _sleeve(side,_interpolate(_SLEEVE[:,0],v),u*tau)
    # Extra rings around the shoulder and elbow, where bending is strongest.
    m.grid(32,39,point,OLIVE,group,puff,wrap=True)
    anchor=np.array((side*.066,1.342,-.03))
    m.grid(32,2,lambda u,v:anchor+(point(u,0)-anchor)*(.003+.997*v),OLIVE,group,wrap=True)
    for offset,span,lift,rgb in ((0,.568,.0024,RUST),(0,.466,.0051,BURNT),
                                 (-.183,.038,.0062,GINGER),(.183,.038,.0062,GINGER)):
        def ribbon(u,v):
            t=_interpolate(_SLEEVE[:,0],v)
            return _sleeve(side,t,1.032+offset+span*(u-.5),lift+.0018*sin(pi*u))
        m.grid(4 if not offset else 1,39,ribbon,rgb,group,puff)
    # Raised leather keepers and brass rivets across the ribbon.
    for t in (.108,.326):
        flex=.55*sin(pi*np.interp(t,_SLEEVE[:,0],np.linspace(0.,1.,len(_SLEEVE))))**2
        m.grid(12,4,lambda u,v:_sleeve(side,t+.017*(v-.5),.714+.636*u,
               .005+.007*sin(pi*u)+.0015*sin(pi*v)),BURNT,group,flex)
        for a in (.765,1.30):
            m.ball(_sleeve(side,t,a,.008),.0044,BRASS,group,flex,n=7)
    for t in (.080,.393):
        m.grid(32,1,lambda u,v:_sleeve(side,t+v*.004,tau*u,.0018),HEM,group,
               .55*sin(pi*(t+.045)/.456)**2,wrap=True)
    # Ribbed cuff with a rolled edge enclosing the wrist opening.
    cuffs=[(.392,.040),(.399,.049),(.409,.048),(.441,.041),(.450,.037),
           (.452,.030),(.448,.026),(.433,.025)]
    def cuff(u,v):
        t,r=cuffs[round(v*(len(cuffs)-1))]
        a=tau*u
        radial=r+.00095*cos(16*a)
        return (side*(.0988+.648*t+.761*radial*sin(a)),
                1.3076-.761*t+.648*radial*sin(a),-.03+radial*cos(a))
    m.grid(48,len(cuffs)-1,cuff,lambda u,v: HIDE if 0<v<.63 else WALNUT,group,wrap=True)


def _lining(m):
    # Recessed neckline and folded-back quilted hood.
    m.loft([(1.392,.032,.039,-.022),(1.387,.049,.056,-.023),
            (1.381,.065,.075,-.018),(1.363,.078,.088,-.017),
            (1.349,.093,.108,-.009),(1.310,.114,.116,-.006)],
           lambda u,v: OAT if v>.17 else FLEECE,n=36)
    m.loft([(1.371,.077,.072,-.052),(1.354,.117,.107,-.064),
            (1.328,.147,.124,-.069),(1.298,.150,.126,-.067),
            (1.243,.131,.119,-.064),(1.212,.094,.101,-.059),
            (1.194,.050,.078,-.056),(1.188,.012,.045,-.051)],PANEL,n=44)
    # Fur points curl up behind the head and meet at the breastbone.
    def rim(a):
        c=cos(a)
        return np.array((.116*sin(a),1.355-.042*c-.017*max(0,c)**8,
                         -.026+.146*c))
    path=[rim(tau*j/52) for j in range(53)]
    m.tube(path,.034,OAT,n=12)
    for i in range(15):
        a=pi*(i/14-.5)
        m.ball((.078*sin(a),1.373-.023*cos(a),.088*cos(a)-.010),
               (.029,.024,.030),FLEECE if i%2 else MILK,n=8)
    for i in range(30):
        a=(i+.5)*tau/30
        k=1+.086*sin(7*a)
        m.ball(rim(a),(.042*k,.039*k,.041*k),MILK if i%3 else FLEECE,n=9)
        for j in (-1,1):
            d=np.array((.017*sin(a),.024*j,.017*cos(a)))
            m.ball(rim(a+.036*j)+d,.02*k,FLEECE if j<0 else MILK,n=6)
    for side in (-1,1):
        # Both cords curve slightly so the tassels hang independently.
        x=side*.076
        y=1.114+side*.013
        z=.157
        m.ball((x,1.283,.117),(.010,.012,.009),BRASS,n=9)
        m.ball((x,1.282,.123),(.006,.007,.006),WALNUT,n=8)
        path=[(x*(1+.1*sin(pi*i/12)+.08*i/12),
               1.282+(y+.014-1.282)*i/12,
               .128+(z-.128)*sin(pi*.5*i/12)+.007*sin(pi*i/12))
              for i in range(13)]
        m.tube(path,.0036,BARK,4,lambda u,v:.55*v,n=8)
        m.tube(path[-3:],.0051,BRASS,4,lambda u,v:.55*(10+2*v)/12,n=8)
        center=np.array((x*1.08,y,z))
        m.ball(center,.0305,FLEECE,4,.55,n=12)
        for i in range(16):
            a=i*2.399963
            b=1-2*(i+.5)/16
            ring=sqrt(1-b*b)
            d=np.array((ring*cos(a),b,ring*sin(a)))
            m.ball(center+.022*d,.0125+.0015*cos(i*4),MILK if b>-.3 else FLEECE,4,.55,n=6)


def make(m):
    """Add the oversized coat, with separate rig groups for moving pieces."""
    _shell(m)
    for side in (-1,1):
        _arms(m,side)
    _lining(m)
