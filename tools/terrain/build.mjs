// Build a coastline coverage layer from NOAA ETOPO2v2c cell-centre heights.
// The colour and height textures represent an area average, so using their
// value alone loses islands, estuaries and coastal shelf transitions.
import { readFileSync, writeFileSync } from "node:fs";
import { GeographicTilingScheme, HeightmapTerrainData } from "@cesium/engine";
import { Rectangle } from "@cesium/core";
const bytes = readFileSync(0);
if (bytes.length !== 10800*5400*2) throw new Error("Expected ETOPO2v2c LE on stdin");
const grid = new HeightmapTerrainData({
  buffer: new Int16Array(bytes.buffer, bytes.byteOffset, 10800*5400),
  width: 10800, height: 5400
});
const source = Rectangle.fromDegrees(-180+1/60, -90+1/60, 180-1/60, 90-1/60);
const scheme = new GeographicTilingScheme();
const result = new Uint8Array(1024*512);
const heights = new Float64Array(2048*1024);
const level = 2, edge = 128;
for (let ty=0;ty<scheme.getNumberOfYTilesAtLevel(level);ty++)
  for (let tx=0;tx<scheme.getNumberOfXTilesAtLevel(level);tx++) {
    const tile=scheme.tileXYToRectangle(tx,ty,level);
    for (let y=0;y<edge;y++) for (let x=0;x<edge;x++) {
      let wet=0;
      for(let v=0;v<8;v++) for(let u=0;u<8;u++) {
        const lon=tile.west+(x+(u+.5)/8)*tile.width/edge;
        const lat=tile.north-(y+(v+.5)/8)*tile.height/edge;
        const meters=grid.interpolateHeight(source,lon,lat);
        wet+=Number(meters<0);
        const row=2*(ty*edge+y)+(v>>2), col=2*(tx*edge+x)+(u>>2);
        heights[row*2048+col]+=meters/16;
      }
      result[(ty*edge+y)*1024+tx*edge+x]=Math.round(255*wet/64);
    }
  }
const fraction=result.reduce((sum,value)=>sum+value,0)/(255*result.length);
if(!(fraction>.6 && fraction<.72)) throw new Error("Sea mask check failed "+fraction);
console.error("Submerged fraction (geographic raster)",fraction);
// Send the two independent fields to Python for quantization and QA.
writeFileSync(1,result);
writeFileSync(1,new Uint8Array(heights.buffer));
