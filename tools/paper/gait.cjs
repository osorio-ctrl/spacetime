// Offline 2D cel exposure sheet. Run from the repository root.
const {createCanvas,Path2D}=require('@napi-rs/canvas')
const fs=require('fs'),zlib=require('zlib'),assert=require('node:assert')
const dir=process.argv[2] || 'build/gait'
fs.mkdirSync(dir,{recursive:true})
const source=createCanvas(3072,3840),src=source.getContext('2d')
const buf=src.createImageData(3072,3840)
buf.data.set(zlib.inflateSync(fs.readFileSync(__dirname+'/fuente.rgba.z')))
src.putImageData(buf,0,0)
const atlas=createCanvas(4032,3920),gpu=atlas.getContext('2d')
const w=256,h=320,tau=2*Math.PI
const ink='#241d2a'
let c,man,track,run,side,front,f,hips
function path(d,fill,line,l=1){
 const p=new Path2D(d)
 if(fill){c.fillStyle=fill;c.fill(p)}
 if(line){c.strokeStyle=line;c.lineWidth=l;c.stroke(p)}
}
function disc(x,y,rx,ry,color){
 c.fillStyle=color;c.beginPath();c.ellipse(x,y,rx,ry,0,0,tau);c.fill()
}
function grad(a,b,colors){
 let g=c.createLinearGradient(a,0,b,0)
 colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));return g
}
function original(tile){
 const key=tile+72*man
 c.drawImage(source,key%12*w,Math.floor(key/12)*h,w,h,0,0,w,h)
}

const profile=require('./profile.cjs'),facing=require('./facing.cjs')
const levels=[[148,147,152,156,155,153],[141,132,136,145,155,159]]
const shade='#100f2082',rim='#efc9b576',gleam='#edd4d42b'
function stroke(d,color=ink,size=.9){path(d,null,color,size)}
function shine(d){stroke(d,rim,.8)}
function cloth(d,folds){
 path(d,man?'#3c3039':'#474058',ink,1.55)
 c.save()
 const clip=new Path2D(d);c.clip(clip)
 stroke(d,shade,6);stroke(d,gleam,2.5);stroke(d,ink,1.4)
 if(folds)path(folds,shade)
}
function boot(){
 // Visible profile of the high field boot and the low Oxford.
 if(!man){
  path('M-10 -32Q0 -30 10 -33L11 -28L9 -26L8 -12L11 -8L8 -5L-9 -5L-11 -11L-9 -15L-10 -23L-12 -28Z','#3c2d3a',ink,1.25)
  path('M-9 -29L-4 -29L-5 -11L-9 -9Z M3 -30L8 -31L6 -10L3 -13Z',shade)
  shine('M-11 -30Q0 -28 10 -31M-6 -26L-5 -16M-8 -10L6 -13')
  stroke('M2 -27L2 -13M-10 -24L7 -26M-9 -14L4 -11')
  for(let i=-24;i<-12;i+=4)shine('M5 '+i+'l5 2m-5 0l5 -3')
  path('M-6 -26h5v4h-5Z','#b28764',ink,.85)
  stroke('M-5 -24h3')
 }
 path('M-9 -9L7 -9Q10 0 19 2L27 4Q32 6 30 11L29 13L10 14L1 11L0 14L-9 14L-10 6L-8 -2Z',man?'#2d212b':'#3d303b',ink,1.4)
 path('M-9 8L0 8Q12 12 30 9L29 14L9 14L1 11L0 14H-9Z','#130f1b',ink)
 path('M-8 1Q-2 -1 2 5L-8 6ZM10 1L25 5L17 6Z','#b88e8248')
 stroke('M-8 -4Q3 -7 7 4M15 9L18 2M4 -7L10 4')
 shine('M-8 9L0 9Q15 13 29 10M18 4L26 5M-8 -1L-8 4M6 -6L10 -8M7 -3L12 -5M10 0L14 -2')
 if(man){
   path('M-12 -20L10 -23L9 -15L12 -9L10 -6L15 -2Q11 1 4 -2L-11 0L-10 -6L-13 -9L-10 -13Z','#362934',ink)
   path('M-10 -13L8 -10L0 -10L10 -3L-12 -7L5 -6Z',shade)
   shine('M-10 -14L4 -11M-10 -8L5 -6M-10 -2L4 -4')
 }
}
function paintProfile(i){
 const [d,shadow,x,y,p]=(run?profile.run:profile.walk)[i]
 c.save()
 if(man)c.scale(1.035,1)
 cloth(d,shadow)
 // A fine satin edge and broken pencil marks along the pressed fold.
 c.translate(-1,0);stroke(d,rim,.8);c.translate(1,0)
 // Scumbled colour inside the ink line.
 c.translate(1,3);stroke(shadow,gleam,2.2);c.translate(-1,-3)
 c.translate(2,-3);stroke(shadow,gleam,1.3)
 c.restore()
 c.translate(x,y);c.rotate(p);boot()
 c.restore()
}
function toe(i){
 const sole=front?i===0||i===11:i>=5&&i<=10
 const long=!front && i>=6&&i<=9
 if(!man){
   path('M-11 -30Q2 -27 10 -31L11 -26L9 -24L8 -11L10 -6L-10 -6L-9 -20Z','#40323e',ink,1.3)
   path('M-8 -27L-5 -26L-6 -8L-10 -5ZM4 -28L8 -28L7 -8L4 -8Z',shade)
   shine('M-9 -28Q0 -26 10 -29M-7 -22L-7 -11')
   stroke('M-9 -20L9 -22M-10 -12L7 -10')
   if(front)for(let j=-24;j<-10;j+=4)shine('M-4 '+j+'l8 3m-8 0l8 -3')
   else shine('M-1 -26L-2 -11M-8 -16L6 -15')
   path('M5 -24h5v4h-5Z','#bf976d',ink,.8)
 }
 path('M-9 -9L8 -10L9 0Q14 13 3 14H-5Q-14 12 -9 0Z','#352835',ink,1.2)
 path('M-10 6Q-1 12 10 6L9 12Q0 16 -10 12Z','#17141e',ink,.8)
 shine('M-9 6Q-2 10 8 7M-8 1Q-2 -2 5 0M-7 -7L6 -6')
 if(sole){
  c.save();c.translate(0,14);c.scale(1,long?1.07:front?.26:.52)
  path('M-8 -27Q0 -30 8 -27L7 -16Q14 1 2 0H-4Q-13 0 -8 -13Z','#302931',ink,1.5)
  stroke('M-7 -18H7M-6 -16H7M-6 -8L0 -6L7 -8M-6 -5L0 -3L7 -5',ink,1.6)
  shine('M-6 -24L-7 -20M-6 -12L0 -10L7 -12M-7 -3L-3 -1')
  c.restore()
 }
 if(man){
  path('M-12 -25L11 -24L10 -15L13 -10L10 -6L12 -1L2 -4L-11 -1L-9 -8L-12 -11L-10 -17Z','#392d36',ink)
  path('M-10 -20L10 -14H-4L10 -6L0 -7L-10 -3L-3 -10L-10 -12Z',shade)
  shine('M-10 -20L4 -16M-10 -12L4 -11M-9 -4L0 -6')
 }
}
function paintFacing(i){
 const [d,x,k,t]=(run?facing.run:man?facing.suit:facing.luna)[i]
 const [, , ,y]=(run?profile.run:profile.walk)[i]
 const bent=run&&i>=6&&i<=8
 function foot(){
   c.save();c.translate(x,y+(run?[0,1,2,7,11,6,0,0,0,0,0,0][i]:[2,0,0,0,0,2,2,0,0,0,0,0][i]))
   c.rotate(man?-.096:.032)
   if(bent||run&&i===9)c.scale(1,.72)
   toe(i)
   c.restore()
 }
 if(front&&bent)foot()
 cloth(d)
 c.translate(k,t)
 path('M-13 -66L-7 -50L-9 -57L-5 -24L-4 -41L-4 -14L-8 -5L-12 1L-8 17L-20 62H-32V-63Z',shade)
 path('M-6 -50L-1 -17L-2 -38L2 -12L3 -56Z M-1 8L-9 43L1 28L5 9Z','#e9d2d11c')
 if(man){
   for(let col of [-8,-3,2,7]){
    c.save();c.translate(col,0)
    stroke('M0 -83L1 -32L0 -6L2 1L0 6L1 66','#f9deda41',.63)
    c.restore()
   }
 }
 if(man&&!bent){
  path('M-14 -11L-2 -5L13 -10L1 -3L11 -1L4 0L-8 9L-3 1L-11 3L-2 -2L-13 -6Z',shade)
  shine('M-11 -7L-2 -3M-9 2L0 -1L10 1M-8 8L4 1')
 }else if(front&&bent){
  path('M-14 -7Q-4 -25 7 -15L11 -6Q4 -11 -6 -8L-11 -2L-6 4L3 7L14 1L12 12L-4 16Z',shade)
  stroke('M-8 -8Q0 -15 8 -9M-7 -2L-3 -6M-9 0Q-7 8 6 6',rim,.7)
 }else if(front){
  path('M-13 -8L-6 -13L6 -10L-4 -10ZM-12 -2L-3 3L11 0L5 5L-1 7L-5 16L-6 7L-12 9L-7 3Z',shade)
  stroke('M-10 -4L-3 -7L4 -6M-7 0L0 3L9 0M-4 7L1 5L8 7',gleam,1.35)
  shine('M-11 3L-7 5L-12 18M-10 -8L-9 -19')
 }else{
  path('M-14 -10L-1 -5L12 -12L7 -5L-3 -2L10 1L3 2L-10 17L-4 5L-11 6L0 1L-12 -3Z',shade)
  shine('M-11 -6L0 -2M-9 4L0 1L9 3M-10 -7L-8 -19')
 }
 c.restore()
 if(!(front&&bent))foot()
}
function legs(){
 // Which drawing covers the other at the crossing.
 const near=side || ((f<3||f>=9)===front)
 for(let s of [near?-1:1,near?1:-1]){
  const i=(f+(s===1?0:6))%12
  c.save()
  if(side)paintProfile(i)
  else {
   c.scale(s*(front?-1:1),1)
   if(run&&man)c.scale(1.18,1)
   paintFacing(i)
  }
  if(s===(near?-1:1)){
    c.globalCompositeOperation='source-atop'
    c.fillStyle=side?'#150f228f':'#170f2359'
    c.fillRect(-240,-190,480,420)
  }
  c.restore()
 }
}
const sleeves=require('./sleeves.cjs')
function arm(sign){
 const i=[0,0,1,3,4,5,6,6,5,3,2,1][(f+(sign<0?6:0))%12]
 const [d,shadow,x,y,a,bx,by]=(run?sleeves.run:sleeves.walk)[i]
 c.save()
 if(run){
   c.translate(...(man?[32,-62]:[16,-51]))
   if(i>=4)c.translate(man?12:6,9)
 }
 else c.translate(...(man?[-3,-88]:[-4,-60]))
 if(!run&&!man)c.scale(.76,.89)
 if(!run&&man){
   if(sign>0){
     // Right hand tucked into the pocket. The free hand keeps time.
     cloth('M-8 -3Q-16 8 -15 25L-24 49L-21 55L-24 58L-5 92L8 85L-2 56L1 47L10 12Q12 -5 3 -8Z',
       'M-16 28L-10 44L-21 51L-8 50L-18 57L-7 56L-18 60L-15 65L-4 61L-12 70L-3 85L-23 61Z')
     shine('M-7 -4Q-12 0 -15 26L-21 46M-19 51L-6 48M-19 59L-8 54M-19 61L-6 88')
     stroke('M-6 4L-11 29L-15 45M-2 3L-7 29L-11 44M-15 64L-5 82',gleam,.8)
     c.restore()
     path('M-3 91L9 85L10 89L-1 94Z','#efe1df',ink)
     path('M-2 94L10 89L15 96L3 99Z','#201921',ink)
     shine('M1 98L17 94')
     c.restore()
     return
   }
   c.scale(1,1.12)
 }
 cloth(d,shadow)
 stroke(shadow,gleam,.85);c.translate(-1,-2);stroke(d,rim,1)
 c.restore()
 if(!man&&sign>0){
   c.save();c.translate(bx,by)
   path('M-7 -6L0 -9L7 -6L6 2L0 7L-6 2Z','#343345','#c0a380',1.3)
   path('M0 -7L1 -3L5 -2L2 0L3 4L0 1L-3 4L-2 0L-5 -2L-1 -3Z','#d9b274')
   c.restore()
 }
 c.translate(x,y);c.rotate(a)
 path('M-7 -5L7 -5L6 1L-6 1Z',man?'#f0dfce':'#b28e74',ink)
 path('M-6 0L6 0L9 6L6 15L-2 17L-8 11Z','#32232c',ink,1.4)
 path('M6 3L2 9L7 9L4 15L-1 16L-6 10L1 11Z',shade)
 shine('M6 4L2 9L4 12M-5 9L-2 14M-1 10L1 14M-6 2L-6 6')
 c.restore()
}
function chest(){
 // Clip at jacket or duty belt. All coordinates local to the source cell.
 const rear=!side&&!front
 const swap=(f+2)%12>=6
 let id,x,y,mask
 if(side){
   if(!run){
     id=62;x=man?128:137;y=man?153:168
     mask=man?'M0 0H256V148L146 148L141 153L126 152L109 161L99 158H0Z':'M0 0H256V162L158 163L147 162L127 165L118 167H0Z'
   }else{
     id=65;x=man?115:129;y=man?154:182
     mask=man?'M0 0H256V106L172 108L151 142L145 156L121 150L93 159L80 151L101 135L123 123L134 87L140 78L138 62H0Z':'M0 0H256V146H169L154 159L147 184L125 181L112 175L107 155L101 156L99 145L90 162H0Z'
   }
 }else if(rear){
   if(run){
     id=4;x=man?136:127;y=man?138:143
     mask=man?'M0 0H256V144H173L156 131L144 130L116 140L87 143H0Z':'M0 0H256V141L145 141L107 140H0Z'
   }else{
     id=man?0:swap?0:1;x=man?129:128;y=man?155:148
     mask=man?'M0 0H256V195H165L161 161L97 162L95 195H0Z':'M0 0H256V193H155V145L102 145V193H0Z'
   }
 }else if(run){
   id=10;x=man?128:123;y=man?140:146
   mask=man?'M0 0H256V155H157V136L142 132L124 141L100 137V155H0Z':'M0 0H256V148H153L150 141L96 141V148H0Z'
 }else{
   id=man?8:swap?9:8;x=man?128:swap?120:125;y=man?154:147
   mask=man?'M0 0H256V192H163L159 157L143 147L128 148L101 158L97 192H0Z':swap?'M0 0H256V193H144L144 146L94 147V193H0Z':'M0 0H256V189H153L150 147L99 147V189H0Z'
 }
 c.save()
 if(!side){
   c.translate((man?2:4)*Math.sin((f+.25)*tau/12)*(front?-1:1),0)
   if(run&&rear&&!man){
     // Keep Luna's hair flowing the same way when her arms exchange leads.
     for(const s of [-1,1]){
       const i=(f+(s<0?6:0))%12
       c.save()
       c.scale(s,1)
       c.translate(17,-65)
       const [d,crease,dx,dy]=sleeves.run[[4,4,3,2,1,0,0,0,1,2,3,4][i]]
       c.scale(-.56,1.07)
       cloth(d,crease)
       c.restore()
       c.translate(dx,dy)
       path('M-9 -6L8 -7L7 -3L-9 -2Z','#be9981',ink)
       path('M-9 -3L7 -4L10 2L7 10L-5 11L-10 7Z','#342333',ink)
       shine('M-7 -1L5 -2M-6 4L-4 9M0 5L2 9')
       c.translate(-dx,-dy)
       disc(dx-3,dy+1,2,4,'#66525b')
       c.restore()
     }
     mask='M0 0H256V52L158 59L150 70L150 87L145 115L154 122L154 141L95 142L110 111L102 109L89 112L86 118L77 121L73 113L65 122L64 113L52 117H0Z'
   }
   if(run&&(swap!==Boolean(front||man))&&(front||man))c.scale(-1,1)
   c.rotate((man?.028:.043)*Math.cos(f*tau/12))
 }
 c.translate(-x,-y)
 c.clip(new Path2D(mask))
 if(run&&front&&!swap){
   c.save()
   c.clip(new Path2D('M0 0H256V'+(man?48:58)+'H0Z'))
   c.translate(2*x,0);c.scale(-1,1);original(id)
   c.restore()
   c.clip(new Path2D('M0 '+(man?48:58)+'H256V210H0Z'))
 }
 if(man&&!side&&!run){
   // Two exposures of the same ink drawing: coat and left sleeve.
   const cuff=front?'M152 63L193 60L195 197L155 197L155 135L149 103Z':'M106 65L102 115L98 147L97 193H81L85 72Z'
   c.save()
   c.clip(new Path2D('M0 0H256V320H0Z'+cuff),'evenodd')
   original(id)
   c.restore()
   c.save()
   const ax=front?155:100
   c.translate(ax,76)
   c.rotate((front?-1:1)*[.01,.02,.035,.05,.067,.083,.091,.084,.065,.056,.035,.02][f])
   c.translate(-ax,-76)
   c.clip(new Path2D(cuff))
   original(id)
   c.restore()
 }else original(id)
 if(run&&front&&!swap){
   // Keep the chain and the breast pocket on their own sides when the
   // leading fist hides the badge. Coordinates are local to cel 10.
   if(man){
     path('M149 67L162 68L158 82L150 83Z','#392a30')
     stroke('M152 71L158 72M154 69L156 80',gleam)
     c.save()
     c.translate(2*x,0);c.scale(-1,1)
     c.clip(new Path2D('M104 105L151 106L151 128L131 132L104 128Z'))
     original(id)
     c.restore()
   }else{
     path('M132 93L144 92L144 104L139 107L132 105Z','#363141')
     shine('M134 103L141 102')
     stroke('M134 104L144 103M136 95L143 95')
   }
 }
 if(side&&!run){
   if(man)path('M124 78 L137 81 L139 103 L133 126 L135 151 L116 151 L119 119 Z',grad(118,139,['#322836','#45373d','#241d2a']))
   else path('M132 108 L150 114 L145 143 L148 161 L128 163 L131 141 Z',grad(130,149,['#392f42','#464157','#292333']))
   path(man?'M128 90L127 145M119 141L131 135':'M132 146L148 147M132 153L147 154',null,'#bfa681aa',1)
 }
 c.restore()
}
function make(j){
 const canvas=createCanvas(512,640)
 c=canvas.getContext('2d')
 c.scale(2,2);c.lineJoin='round';c.lineCap='round'
 if(j>=12&&j<60)original(j)
 else if(j>=120){if(j>=124){c.translate(128,311);c.rotate(j===124?-.028:.028);c.scale(.965,1);c.translate(-128,-311)}original([68,69,70,71,17,19][j-120])}
 else {
   track=j<12?0:Math.floor((j-48)/12)
   run=track%2===1;side=track>=4;front=track===2||track===3;f=j%12
   hips=levels[+run][f%6]

   c.translate(128,(side?314:309)-hips)
   if(side)arm(-1)
   legs()
   c.save();c.translate((man?2:4)*Math.sin((f+.25)*tau/12)*(front?-1:1)*(side?0:1),0)
   disc(0,-2,side?16:man?24:23,10,grad(-23,22,man?['#42303a','#2c222e','#312836']:['#51465d','#3d3249','#352c42']))
   if(!side){
     path('M-19 -3Q-12 1 -1 1L-1 9M14 -4Q8 2 0 1',null,'#24162c93',1.15)
     path('M-22 -3L-20 3L-12 1M18 -3L14 2L21 1',null,'#dac6ba70',.8)
   }
   c.restore()
   // The coat follows the step with a one-drawing delay.
   c.save()
   if(side)c.rotate((run?.035:man?.023:.016)*Math.sin((f-1)*tau/6))
   chest()
   c.restore()
   if(side)arm(1)
   // A narrow paper edge around the complete ink silhouette.
   c.resetTransform()
   c.globalCompositeOperation='destination-over'
   c.shadowColor='#fff2ddda'
   c.shadowBlur=2.7
   c.drawImage(canvas,0,0)
 }
 return canvas
}
for(man=0;man<2;man++){
 const sheet=createCanvas(18*w,7*h),dest=sheet.getContext('2d')
 for(let j=0;j<126;j++){
  const frame=make(j)
  const col=j%18,row=Math.floor(j/18)
  dest.drawImage(frame,col*w,row*h,w,h)
  gpu.drawImage(frame,col*224,(row+man*7)*280,224,280)
 }
 fs.writeFileSync(dir+'/'+(man?'Mafioso':'Luna')+'.png',sheet.toBuffer('image/png'))
}
// Check the drawings after compositing and downsampling, not just the poses.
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
    const ground=start>=96?275:270
    const flight=run&&n%6>=4
    assert(flight?base<ground-2:Math.abs(base-ground)<=4,'ground '+j+' '+base)
   }
  }
 }
}
const pixels=gpu.getImageData(0,0,4032,3920).data
verify(pixels)
fs.writeFileSync(dir+'/reparto.rgba.z',zlib.deflateSync(pixels,{level:8}))
