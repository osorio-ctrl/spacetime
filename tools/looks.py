#!/usr/bin/env python3
"""Build the five wardrobe meshes. This tool never writes to the supplied model."""
from tailoring import *
from pathlib import Path
import forest, monarch, parka

def outfit(style):
    m=Mesh()
    if style in (0,3):
        from streetwear import make
        make(m,style)
    else:
        {1:forest,2:monarch,4:parka}[style].make(m)
    if style==2:
        for s in [-1,1]:
            # The GLB ends in an open ring on the upper arm, offset
            # towards the armpit relative to the jacket sleeve centre.
            rows=[(-.12,.003),(-.095,.024),(-.053,.039),(.006,.043),
                  (.075,.041),(.132,.037),(.178,.033),(.21,.031),(.245,.0295),(.279,.021)]
            def cap(u,v):
                t,r=rows[round(v*(len(rows)-1))]
                x,y,z=sleeve_point(s,t,r,2*pi*u)
                shift=.016*min(1.,max(0.,(t+.02)/.20))
                return x-s*.769*shift,y-.64*shift,z
            m.grid(36,len(rows)-1,cap,0xffdecf,1 if s<0 else 2,0,True)
    return m

if __name__=='__main__':
    raw=bytearray(b'ST26')
    for style in range(5):
        m=outfit(style)
        print(style,len(m.vertices),len(m.quads))
        raw+=m.serialize()
    path=Path(__file__).resolve().parents[1]/'app/src/main/assets/looks.bin'
    path.write_bytes(raw)
