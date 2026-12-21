// Rigid cutout torsos + new articulated, inked limbs. Source art stays intact.
// Run in repository root with Node 18+ after npm install in tools/paper.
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
const ink='#241d2a',gloss='#fff0d58c'
let c,man,track,run,side,front,f,hips,poses=[]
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
// Horizontal ankle travel relative to hip, ankle-to-floor clearance and
// shoe pitch. Right heel strike is phase 0. For the left add six phases.
// Measured by eye from the stance, extension and recovery silhouettes in
// Muybridge, plates 1, 16 and 60. Distances are adapted to the sprite rig.
const walk=[
 [51,0,-.22],[32,0,-.02],[13,0,0],[-6,0,0],[-25,0,0],[-44,0,.08],
 [-60,0,.52],[-65,5,.95],[-48,10,.98],[-13,10,.56],[20,8,.10],[45,4,-.20]]
const dash=[
 [39,0,-.04],[9,0,.02],[-21,0,.06],[-51,0,.27],[-80,4,.76],[-94,16,1.12],
 [-86,30,1.36],[-64,50,1.45],[-25,51,1.30],[19,38,.97],[51,24,.43],[59,11,.07]]
const levels=[[148,147,152,156,155,153],[141,132,136,145,155,159]]
function leg(sign){
 const phase=(f+(sign<0?6:0))%12
 const [x,gap,pitch]=(run?dash:walk)[phase]
 const sole=14*Math.cos(pitch)+Math.sin(pitch)*(pitch>0?30:-9)
 const y=hips-gap-sole
 const d=Math.hypot(x,y),L=73
 assert(d<2*L && d>40)
 const offset=Math.sqrt(L*L-d*d/4)/d
 const kx=x*.5+y*offset,ky=y*.5-x*offset
 const bend=2*Math.acos(d/(2*L))*180/Math.PI
 const s=sign*(front?-1:1)
 const sway=(man?2:4)*Math.sin((f+.25)*tau/12)*(front?-1:1)
 const delta=man?13:11,foot=man?12:run?8:2
 const a=side?[0,0]:[s*delta+sway,0]
 const k=side?[kx,ky]:[s*(man?13:9)+sway*.6,ky+(front?1:-1)*kx*.115]
 const b=side?[x,y]:[s*(foot+(gap>0?(man?1:6):0)),y+(front?1:-1)*x*.085]
 return {phase,sign,x,y,gap,pitch,kx,ky,bend,a,k,b,depth:side?sign:(x+kx*.5)*(front?1:-1)}
}
function segment(a,b,r1,r2,calf,dark,arm=false){
 c.save()
 const dx=b[0]-a[0],dy=b[1]-a[1],L=Math.hypot(dx,dy)
 c.translate(...a);c.rotate(-Math.atan2(dx,dy))
 const M=man||arm
 const cols=dark?(M?['#382d35','#251e29','#171622']:['#423748','#302a3d','#211e2d']):M?['#55424b','#42333b','#322933','#241e29']:['#63576c','#4c4259','#383145','#2c263b']
 const g=grad(-r1,r1,cols)
 const belly=(calf?1.19:1.02)*r1
 path('M'+(-r1)+' 1 Q'+(-r1)+' '+(-r1*1.52)+' 0 '+(-r1*.8)+' Q'+r1+' '+(-r1)+' '+r1+' 0 C'+belly+' '+(.33*L)+' '+r2+' '+(.72*L)+' '+r2+' '+L+' Q0 '+(L+1.6*r2)+' '+(-r2)+' '+L+' C'+(-r2)+' '+(.7*L)+' '+(-belly)+' '+(.52*L)+' '+(-r1)+' 1Z',g,ink,1)
 c.scale(1,L/70)
 path('M'+(-r1+.9)+' 2 Q'+(-belly+1)+' 28 '+(-r2+.7)+' 63',null,'#efc9af79',.72)
 path('M'+(-r1*.5)+' 4 Q'+(-belly*.49)+' 25 '+(-r2*.47)+' 64 L'+(-r1*.14)+' 31Z','#e0d0d515')
 if(man&&!arm)for(let k of [-.78,-.37,.14,.64])path('M'+r1*k+' 1 Q'+(belly*k-.9)+' 34 '+r2*k+' 66',null,'#edced32b',.54)
 if(!man||arm)path('M'+(.62*r1)+' 6 L'+(.68*r2)+' 64',null,'#160f2659',.9)
 path('M'+(-r2)+' 55 L'+(.5*r2)+' 61 L'+(-.7*r2)+' 59 L'+(.7*r2)+' 66 L'+(-r2)+' 61 Z','#110d1f68')
 path('M'+(-.9*r2)+' 53 L'+(.39*r2)+' 59 M'+(-.83*r2)+' 60 L'+(.3*r2)+' 65',null,'#dcc4ce4a',.72)
 c.restore()
}
function shoe(o){
 c.save();c.translate(...o.b)
 const dark=grad(-8,11,['#605361','#332735','#1c1825'])
 if(side){
   c.rotate(o.pitch)
   path('M-9 -8 L7 -9 Q10 2 23 3 Q31 4 30 11 L28 14 L9 14 L2 12 L0 14 L-9 14Z',dark,ink)
   path('M-9 10 L0 10 Q11 12 30 10 L29 14 L8 14 L1 12 L0 14 L-9 14Z','#171420',ink)
   path('M-8 9 Q-2 8 7 10 Q16 12 28 10 M12 2 L22 4',null,gloss,.83)
   path('M5 -5L10 -7M7 -2L12 -4M10 1L15 -1',null,'#a99994',1.2)
 }else{
   const sole=!front&&o.pitch>.38
   c.rotate(o.sign*(front?1:-1)*.055)
   path('M-9 -9 L8 -9 L10 6 Q11 14 0 14 Q-11 14 -10 6Z',dark,ink)
   if(sole){
    const size=9+Math.sin(o.pitch)*7
    disc(0,1,8.8,size,'#191520')
    for(let v=-size+4;v<size-1;v+=4)path('M-6 '+v+'l5 1 7 -1',null,'#806d694f',1.5)
   }else{
    path('M-10 8Q0 13 10 8 Q10 15 0 14 Q-10 14 -10 8','#181520')
    path('M-8 8 Q-2 11 7 9 M-7 1 Q-3 -2 4 0',null,'#cab5b98c',.95)
    if(front)path('M-5 -3L5 -4 M-5 -6L4 -7',null,'#af9291',1)
   }
 }
 c.restore()
}
function drawLeg(o,dark){
 const r=man?12.4:11
 const returning=front && run && o.phase>=5 && o.phase<=8
 if(returning){segment(o.k,o.b,r-.8,man?9:8,true,true);shoe(o)}
 segment(o.a,o.k,side?16:man?14:13,r,false,dark)
 if(!returning)segment(o.k,o.b,r-.8,man?9:8,true,dark)
 c.save();c.translate(...o.k)
 disc(0,0,r-.9,6,dark?'#2b2532':man?'#362b35':'#40384d')
 path('M-10 -3 L3 2 L10 -3 L6 2 L-2 4Z','#17122286')
 path('M-10 0L-1 4L6 1',null,'#bca5b363',.8)
 c.restore()
 if(!man&&!returning){
  c.save();c.translate(...o.b);c.rotate(-Math.atan2(o.b[0]-o.k[0],o.b[1]-o.k[1]))
  path('M-10 -30 Q0 -27 10 -30 L9 -4 L-9 -3Z',grad(-10,10,['#524353','#342a39','#201a2b']),ink)
  path('M-10 -27 Q1 -25 10 -27M-9 -9 Q0 -6 9 -9',null,'#ae847783',1.5)
  path('M-7 -25L-7 -11',null,'#fff3db68')
  for(let i=-22;i<-9;i+=4)path('M-3 '+i+'l7 2m-7 -1l7 -2',null,'#b28f8977',.83)
  c.restore()
 }
 if(!returning)shoe(o)
 if(o.sign===1&&!returning){
   c.save();c.translate(...o.b)
   c.rotate(-Math.atan2(o.b[0]-o.k[0],o.b[1]-o.k[1]))
   path('M-9 -12 L-2 -12 L-2 -9 L-9 -9Z','#bd9468',ink,.7)
   c.restore()
 }
}
function arm(sign){
 // Side view. Opposite arm leads. Keep the hand in a local wrist frame.
 const t=tau*(f-.35)/12
 const a=(run?.80:.58)*-sign*Math.cos(t)-(run?.38:.12)
 const b=a+(run?1.70:.29)
 const sh=run?(man?[30,-62]:[16,-51]):(man?[-3,-88]:[-4,-60])
 const el=[sh[0]+Math.sin(a)*44,sh[1]+Math.cos(a)*44]
 const wr=[el[0]+Math.sin(b)*38,el[1]+Math.cos(b)*38]
 segment(sh,el,11.4,8.5,false,sign<0,true)
 segment(el,wr,8.7,6.2,true,sign<0,true)
 if(!man&&sign>0){
   c.save();c.translate(...sh);c.rotate(-a)
   path('M-7 6L0 3L7 6L6 14L0 19L-6 14Z','#343345','#c0a380',1.3)
   path('M0 5L1 9L5 10L2 12L3 16L0 13L-3 16L-2 12L-5 10L-1 9Z','#d9b274')
   c.restore()
 }
 c.save();c.translate(...wr);c.rotate(-b)
 path('M-6 -6L6 -6L7 -1L-6 -1Z',man?'#f0dfce':'#b28e74',ink)
 path('M-6 -1L6 -1L8 6L6 15L-2 16L-8 10Z',grad(-8,7,['#493640','#251b29','#15121d']),ink)
 path('M6 4 L2 9 L4 12 M-5 9L-2 14 M-1 10L1 14',null,'#e7ba9775',1)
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
     id=swap?0:1;x=man?129:128;y=man?155:148
     mask=man?'M0 0H256V195H165L161 161L97 162L95 195H0Z':'M0 0H256V193H155V145L102 145V193H0Z'
   }
 }else if(run){
   id=10;x=man?128:123;y=man?140:146
   mask=man?'M0 0H256V155H157V136L142 132L124 141L100 137V155H0Z':'M0 0H256V148H153L150 141L96 141V148H0Z'
 }else{
   id=swap?9:8;x=man?128:swap?120:125;y=man?154:147
   mask=man?'M0 0H256V192H163L159 157L143 147L128 148L101 158L97 192H0Z':'M0 0H256V189H153L150 147L99 147V189H0Z'
 }
 c.save()
 if(!side){
   c.translate((man?2:4)*Math.sin((f+.25)*tau/12)*(front?-1:1),0)
   if(run&&rear&&!man){
     // Keep Luna's hair flowing the same way when her arms exchange leads.
     for(const s of [-1,1]){
       const wave=s*Math.cos((f-.45)*tau/12)
       const el=[s*(35+wave*12),-30-wave*12]
       const fist=[s*(24+wave*18),-51+wave*30]
       segment([s*19,-60],el,10,8,false,wave<0,true)
       segment(el,fist,8,6,true,wave<0,true)
       disc(...fist,6.7,8,ink)
       disc(fist[0]-2,fist[1]+1,2,4,'#604653')
     }
     mask='M0 0H256V52L158 59L150 70L150 87L145 115L154 122L154 141L95 142L110 111L102 109L89 112L86 118L77 121L73 113L65 122L64 113L52 117H0Z'
   }
   if(run&&(swap!==Boolean(front||man))&&(front||man))c.scale(-1,1)
   c.rotate(.022*Math.cos(f*tau/12))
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
 original(id)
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
   const legs=[leg(1),leg(-1)]
   poses.push({character:man,tile:j,track,frame:f,hipHeight:hips,right:legs[0],left:legs[1]})
   c.translate(128,(side?314:309)-hips)
   if(side)arm(-1)
   legs.sort((a,b)=>a.depth-b.depth)
   drawLeg(legs[0],true);drawLeg(legs[1],false)
   c.save();c.translate((man?2:4)*Math.sin((f+.25)*tau/12)*(front?-1:1)*(side?0:1),0)
   disc(0,-2,side?16:man?24:23,10,grad(-23,22,man?['#42303a','#2c222e','#312836']:['#51465d','#3d3249','#352c42']))
   if(!side){
     path('M-19 -3Q-12 1 -1 1L-1 9M14 -4Q8 2 0 1',null,'#24162c93',1.15)
     path('M-22 -3L-20 3L-12 1M18 -3L14 2L21 1',null,'#dac6ba70',.8)
   }
   c.restore()
   chest()
   if(side)arm(1)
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
// Validate both contacts, weight transfer and the common phase across views.
for(const o of poses){
 const {frame:i,right:r,left:l}=o
 const pair=poses.find(v=>v.character===o.character&&v.track===o.track&&v.frame===(i+6)%12)
 for(const key of ['x','y','bend','gap','pitch'])assert.equal(r[key],pair.left[key])
 const q=poses.find(v=>v.character===o.character&&v.track===o.track%2&&v.frame===i)
 assert.equal(q.right.bend,r.bend)
 assert.equal(q.left.bend,l.bend)
 if(i===0)assert(r.x>0&&r.gap===0&&l.x<0)
 if(i===6)assert(l.x>0&&l.gap===0&&r.x<0)
 if(i===1)assert(r.bend>poses.find(v=>v.track===o.track&&v.frame===0).right.bend)
 if(i===7)assert(l.bend>poses.find(v=>v.track===o.track&&v.frame===6).left.bend)
 if(o.track%2===0)assert(Math.min(r.gap,l.gap)===0)
 else assert((Math.min(r.gap,l.gap)>0)===(i%6>=4))
}
fs.writeFileSync(dir+'/articulaciones.json' ,JSON.stringify(poses,(k,v)=>typeof v==='number'?Math.round(v*1000)/1000:v))
fs.writeFileSync(dir+'/reparto.rgba.z',zlib.deflateSync(gpu.getImageData(0,0,4032,3920).data,{level:8}))
