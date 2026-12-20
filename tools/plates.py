"""Schematic material regions for the drift experiment, independent of the DEM.
Longitude and latitude vertices approximate divides between contiguous continents.
Integer ids are decoded by nearest fetch, never filtered across a boundary.
"""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
regions=[
    (0,[(-180,90),(-180,7),(-78,7),(-75,13),(-24,29),(-15,90)]),
    (1,[(-125,7),(-78,7),(-75,13),(-25,13),(-25,-59),(-125,-59)]),
    (2,[(-24,34),(-6,36),(12,37),(33,31),(43,12),(62,9),(63,-48),(-24,-48)]),
    (4,[(61,24),(76,35),(97,26),(90,0),(65,0)]),
    (5,[(100,-10),(127,-10),(130,1),(180,1),(180,-55),(100,-55)]),
    (6,[(-180,-60),(180,-60),(180,-90),(-180,-90)]),
    (7,[(33,31),(37,36),(53,27),(63,22),(50,11),(43,12)]),
]
image=Image.new("L",(1024,512),3)
draw=ImageDraw.Draw(image)
for block,vertices in regions:
    draw.polygon([((lon+180)*1024/360,(90-lat)*512/180) for lon,lat in vertices],fill=block)
assert len(np.unique(image))==8
(ROOT/'app/src/main/assets/plates.map').write_bytes(image.tobytes())
