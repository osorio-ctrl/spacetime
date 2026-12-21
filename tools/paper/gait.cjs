// Offline 2D cel exposure sheet. Run from the repository root.
const {createCanvas,loadImage}=require('@napi-rs/canvas')
const fs=require('fs'),zlib=require('zlib'),assert=require('node:assert')
const dir=process.argv[2] || 'build/gait'
fs.mkdirSync(dir,{recursive:true})
const source=createCanvas(3072,3840),src=source.getContext('2d')
const buf=src.createImageData(3072,3840)
buf.data.set(zlib.inflateSync(fs.readFileSync(__dirname+'/fuente.rgba.z')))
src.putImageData(buf,0,0)
const atlas=createCanvas(4032,3920),gpu=atlas.getContext('2d')
const w=256,h=320
const tracks=['marcha-espalda','carrera-espalda','marcha-frente','carrera-frente','marcha-perfil','carrera-perfil']

// The other 54 cels per actor retain the original sampling and registration.
function action(actor,j){
 const frame=createCanvas(512,640),c=frame.getContext('2d')
 c.scale(2,2)
 if(j>=124){
   c.translate(128,311)
   c.rotate(j===124?-.028:.028)
   c.scale(.965,1)
   c.translate(-128,-311)
 }
 const key=actor*72+(j<60?j:[68,69,70,71,17,19][j-120])
 c.drawImage(source,key%12*w,Math.floor(key/12)*h,w,h,0,0,w,h)
 return frame
}

async function pack(actor,name){
 const sheet=createCanvas(18*w,7*h),dest=sheet.getContext('2d')
 const cycles=await Promise.all(tracks.map(track=>
    loadImage(__dirname+'/ciclos/'+name.toLowerCase()+'-'+track+'.png')))
 for(const cycle of cycles)assert(cycle.width===4*w&&cycle.height===3*h)
 for(let j=0;j<126;j++){
   const col=j%18,row=Math.floor(j/18)
   if(j>=12&&j<60||j>=120){
     const frame=action(actor,j)
     dest.drawImage(frame,col*w,row*h,w,h)
     gpu.drawImage(frame,col*224,(row+actor*7)*280,224,280)
   }else{
     // One exposure is one complete drawing, exactly as it appears in the PNG.
     const track=j<12?0:Math.floor((j-48)/12),f=j%12
     const cel=[cycles[track],f%4*w,Math.floor(f/4)*h,w,h]
     dest.drawImage(...cel,col*w,row*h,w,h)
     gpu.drawImage(...cel,col*224,(row+actor*7)*280,224,280)
   }
 }
 fs.writeFileSync(dir+'/'+name+'.png',sheet.toBuffer('image/png'))
}
// Check contact and flight phases on the rasterized outlines.
function verify(pixels){
 for(let actor=0;actor<2;actor++){
  for(let start of [0,60,72,84,96,108]){
   const run=start===60||start===84||start===108
   for(let n=0;n<12;n++){
    const j=actor*126+start+n
    const mask=new Uint8Array(224*280)
    let base=0,largest=0,total=0
    for(let y=0;y<280;y++)for(let x=0;x<224;x++){
     const pixel=(Math.floor(j/18)*280+y)*4032+(j%18)*224+x
     if(pixels[4*pixel+3]<65)continue
     assert(x>0&&x<223&&y>0&&y<279,'gutter '+j)
     mask[y*224+x]=1
     base=y
     total++
    }
    for(let x=0;x<mask.length;x++){
     if(!mask[x])continue
     const q=[x]
     mask[x]=0
     for(let k=0;k<q.length;k++){
       for(let off of [-225,-224,-223,-1,1,223,224,225]){
         const b=q[k]+off
         if(mask[b]){mask[b]=0;q.push(b)}
       }
     }
     largest=Math.max(largest,q.length)
    }
    assert(largest>2000&&total-largest<45,'loose ink '+j+' '+(total-largest))
    const ground=274
    const flight=run&&n%6>=4
    assert(flight?(base>=259&&base<=267):Math.abs(base-ground)<=2,'ground '+j+' '+base)
   }
  }
 }
}

async function main(){
 await pack(0,'Luna')
 await pack(1,'Sol')
 const pixels=gpu.getImageData(0,0,4032,3920).data
 verify(pixels)
 fs.writeFileSync(dir+'/reparto.rgba.z',zlib.deflateSync(pixels,{level:8}))
}
main().catch(error=>{console.error(error);process.exitCode=1})
