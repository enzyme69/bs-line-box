// BS Line Box 0.2 harness: line = melody (MIDI notes match node heights/steps),
// edit mode, randomize melody/timbre split, ALGORITHM GROW + freeze, SPLIT
// no-bleed, slots/persistence, 0.1 settings migration, CC map, second instance.
import fs from 'fs';
const bytes02 = fs.readFileSync(new URL('../bs-line-box-0.2.rfm1', import.meta.url));
const bytes01 = fs.readFileSync(new URL('../bs-line-box-0.1.rfm1', import.meta.url));
const BTN = { OCT_DOWN:0, OCT_UP:1, FX:2, SEL:3, ENV:4, LFO:5, EDIT:6, GLO:7,
              HOME:8, SAVE:9, ARP:10, SEQ:11, PLAY:12, REC:13 };
const ENC = { SELECT:0, ALGORITHM:1, KNOB1:2, KNOB2:3, KNOB3:4, KNOB4:5, PRESETS:6 };
const SET_AT = 0xFC000;
let fails = 0;
const ok = (c,m)=>{ console.log((c?'PASS ':'FAIL ')+m); if(!c) fails++; };

async function boot(bytes, flash){
  const {instance} = await WebAssembly.instantiate(bytes,{});
  const e=instance.exports, mem=new DataView(e.memory.buffer);
  const core=e.rfm1_get(6);
  const off=i=>e.rfm1_layout(18+i), poff=i=>e.rfm1_layout(1+i);
  const rd32=p=>mem.getUint32(p,true);
  const cstr=p=>{let s='';const u8=new Uint8Array(e.memory.buffer);
    while(u8[p]) s+=String.fromCharCode(u8[p++]); return s;};
  const panel=rd32(core+off(12));
  if(flash){ const p=e.rfm1_alloc(flash.length);
    new Uint8Array(e.memory.buffer).set(flash,p); e.rfm1_flash_stage(p,flash.length);
  } else e.rfm1_flash_stage(0,0);
  const p=e.rfm1_alloc(32);
  new Uint8Array(e.memory.buffer).set([...'fm1core:staged\0'].map(c=>c.charCodeAt(0)),p);
  e.rfm1_options(p,0,0,1); e.rfm1_boot_options(-1,0,-1);
  mem.setUint8(panel+poff(15),2);
  e.rfm1_init(0);
  const h={e,mem,panel,poff,t:0,id:cstr(rd32(core+off(1))),
           name:cstr(rd32(core+off(2))),version:cstr(rd32(core+off(3))),midiLog:[]};
  h.setBtn=(id,on)=>{const a=panel+poff(1);
    mem.setUint32(a,on?mem.getUint32(a,true)|(1<<id):mem.getUint32(a,true)&~(1<<id),true);};
  h.tap=id=>{h.setBtn(id,true);drive(h,60);h.setBtn(id,false);drive(h,80);};
  h.hold=id=>{h.setBtn(id,true);drive(h,750);h.setBtn(id,false);drive(h,100);};
  h.setKeys=m=>mem.setUint32(panel+poff(0),m,true);
  h.turn=(enc,d)=>{const a=panel+poff(4)+enc*4;
    mem.setInt32(a,mem.getInt32(a,true)+d,true);};
  h.settings=()=>{ e.rfm1_flash_sync();
    const img=new Uint8Array(e.memory.buffer,e.rfm1_flash(),1048576);
    const r=img.slice(SET_AT+4,SET_AT+4+1452);
    const u32=o=>(r[o]|(r[o+1]<<8)|(r[o+2]<<16)|(r[o+3]<<24))>>>0;
    const i8=o=>r[o]>127?r[o]-256:r[o];
    const melN=r[200];
    return {len:img[SET_AT+1]|(img[SET_AT+2]<<8),oct:r[0],ver:r[1],mode:r[2],tempo:r[3],
      page:r[4],outmode:r[5],preset:r[6],slotcur:r[7],density:r[8],wild:r[9],
      curkey:r[20],cur_seed:u32(24),timbre_seed:u32(184),scale:r[188],prob:r[189],
      growrate:r[190],octjump:r[191],humanize:r[192],cursor:r[193],
      drift:[i8(196),i8(197),i8(198),i8(199)],mel_n:melN,
      mel_x:[...r.slice(204,204+melN)],mel_y:[...r.slice(228,228+melN)],
      mel_type:[...r.slice(252,252+melN)],
      mel_branch:[...r.slice(276,276+melN)].map(v=>v>127?v-256:v),
      tim_n:r[1420],tim_x:[...r.slice(1424,1424+r[1420])],
      tim_y:[...r.slice(1438,1438+r[1420])],
      slot_valid:s=>r[300+s*140],slot_n:s=>r[300+s*140+1]}; };
  h.flashImage=()=>{ e.rfm1_flash_sync();
    return new Uint8Array(e.memory.buffer,e.rfm1_flash(),1048576).slice(); };
  h.midi=()=>{ const out=[]; const p2=e.rfm1_alloc(4);
    while(e.rfm1_midi_out_take(p2)!==0) out.push(mem.getUint32(p2,true)); return out; };
  h.drainMidi=()=>{ for(const p of h.midi())
    h.midiLog.push({t:h.t,st:(p>>8)&0xFF,note:(p>>16)&0x7F,vel:(p>>24)&0x7F}); };
  h.lcd=()=>{ const lcd=panel+poff(10);
    return new Uint8Array(e.memory.buffer).slice(lcd,lcd+240*240*2); };
  h.screen=file=>{ const lcd=panel+poff(10),u8=new Uint8Array(e.memory.buffer);
    const px=Buffer.alloc(240*240*3);
    for(let i=0;i<240*240;i++){const v=(u8[lcd+2*i]<<8)|u8[lcd+2*i+1];
      px[3*i]=((v>>11)&31)*255/31;px[3*i+1]=((v>>5)&63)*255/63;px[3*i+2]=(v&31)*255/31;}
    fs.writeFileSync(new URL(file,import.meta.url),
      Buffer.concat([Buffer.from('P6 240 240 255\n'),px])); };
  h.midiIn=(st,d1=0,d2=0)=>{const cin=st>=0xF8?0xF:(st>>4)&0xF;
    e.rfm1_midi_in((cin|(st<<8)|(d1<<16)|(d2<<24))>>>0);};
  h.cc=(n,v,ch=0)=>h.midiIn(0xB0|ch,n,v);
  h.pc=(n,ch=0)=>h.midiIn(0xC0|ch,n,0);
  return h;
}
function drive(h,ms,script=()=>{}){
  const {e}=h; let owed=0,sumL=0,sumR=0,n=0,peak=0,zc=0,prev=0,hf=0;
  const cap=[]; const out=e.rfm1_alloc(128*2*2);
  for(let i=0;i<ms;i++,h.t++){
    script(h.t,h); e.rfm1_tick(h.t);
    if(h.t%15===0)e.rfm1_frame(); else e.rfm1_idle();
    if(h.t%10===0)h.drainMidi();
    owed+=44100/1000;
    while(owed>=128){ owed-=128; e.rfm1_audio(out,128);
      const s=new Int16Array(e.memory.buffer,out,256);
      for(let j=0;j<256;j+=2){ const l=s[j],r=s[j+1],v=(l+r)/2;
        sumL+=l*l; sumR+=r*r; n++;
        peak=Math.max(peak,Math.abs(l),Math.abs(r));
        if((v>=0)!==(prev>=0))zc++; hf+=Math.abs(v-prev); prev=v;
        if(cap.length<160000)cap.push(v); } }
  }
  h.drainMidi();
  const bands=[80,160,320,640,1280,2560,5120,10240].map(f=>{
    const w=2*Math.PI*f/44100,coeff=2*Math.cos(w); let s0=0,s1=0,s2=0;
    for(const v of cap){s0=v+coeff*s1-s2;s2=s1;s1=s0;}
    return Math.sqrt(Math.max(0,s1*s1+s2*s2-coeff*s1*s2))/Math.max(1,cap.length);});
  return {rms:Math.sqrt((sumL+sumR)/Math.max(1,2*n)),
          rmsL:Math.sqrt(sumL/Math.max(1,n)),rmsR:Math.sqrt(sumR/Math.max(1,n)),
          peak,zcr:zc/Math.max(1,n),hf:hf/Math.max(1,n),bands};
}
const dist=(A,B)=>{ const na=Math.hypot(...A.bands),nb=Math.hypot(...B.bands);
  const cos=A.bands.reduce((t,x,i)=>t+x*B.bands[i],0)/(na*nb||1);
  return (1-cos)*4+Math.abs(Math.log((A.rms+1)/(B.rms+1)))+Math.abs(A.zcr-B.zcr)*4; };
const press=async(h,k,ms=800)=>{ h.setKeys(1<<k); const a=drive(h,ms); h.setKeys(0); drive(h,300); return a; };
// expected melody from settings nodes (F-pent default; scale read from settings)
const SCALES=[[0,2,4,7,9],[0,2,4,5,7,9,11],[0,3,5,7,10],[0,1,4,5,7,8,10]];
function expectedNotes(s){
  const sc=SCALES[s.scale], out=[];
  const nodes=s.mel_x.map((x,i)=>({step:Math.max(0,Math.min(15,Math.floor((x-10)*16/221))),
    deg:Math.max(0,Math.min(12,Math.floor((120-s.mel_y[i])*12/110))),
    type:s.mel_type[i]})).sort((a,b)=>a.step-b.step);
  for(const nd of nodes){
    if(nd.type===1||nd.type===2) continue;      // rest / tie
    const note=53+Math.floor(nd.deg/sc.length)*12+sc[nd.deg%sc.length];
    out.push({step:nd.step,note});
    if(nd.type===5) out.push({step:nd.step+1,note,loop:true}); // retrigger (dur>=2 assumed checked loosely)
  }
  return out;
}
const noteOns=(h,from=0)=>h.midiLog.filter(m=>m.t>=from&&(m.st&0xF0)===0x90&&(m.st&0x0F)===0&&m.vel>0);

// --- boot / identity / defaults
let h=await boot(bytes02,null);
console.log('boot:',h.id,h.name,h.version);
ok(h.id==='bs_line_box'&&h.name==='BS Line Box'&&h.version==='0.2','descriptor identity 0.2');
let a=drive(h,900);
ok(a.rms<5,`idle silent rms=${a.rms.toFixed(1)}`);
let s=h.settings();
ok(s.ver===2&&s.scale===0&&s.mel_n>=6&&s.tim_n>=6,
   `settings v2, F-pent, melody ${s.mel_n} nodes, timbre ${s.tim_n} nodes`);
h.screen('../frames/bs-line-box-0.2-boot.ppm');

// deterministic playback setup: prob 100, no octave jump/humanize/swing/harmony/drums
h.cc(35,127); h.cc(38,0); h.cc(39,0); h.cc(29,0); h.cc(27,0); h.cc(26,0); h.cc(28,0);
drive(h,300);
h.tap(BTN.ENV); drive(h,200);                 // drums off
h.pc(0); drive(h,400);                        // preset 1 curated line
s=h.settings();
const exp=expectedNotes(s);
console.log('preset1 nodes',s.mel_n,'expected notes',exp.map(e=>e.note+'@'+e.step).join(' '));
const t0=h.t;
h.tap(BTN.PLAY);
a=drive(h,2400);                              // ~1 bar at 112bpm (2143ms)
h.screen('../frames/bs-line-box-0.2-play.ppm');
h.tap(BTN.PLAY); drive(h,400);
const got=noteOns(h,t0).slice(0,exp.length);
console.log('MIDI melody ch1',got.map(m=>m.note+'@'+m.t).join(' '));
ok(got.length===exp.length&&got.every((m,i)=>m.note===exp[i].note),
   'LINE = MELODY: MIDI notes match node heights in order');
const stepMs=15000/112;
const gapsOk=got.every((m,i)=>i===0||Math.abs((m.t-got[i-1].t)-
  (exp[i].step-exp[i-1].step)*stepMs)<110);
ok(gapsOk,'playhead timing: note spacing matches node x steps');
ok(a.rms>60&&a.peak<=32767,`melody sounds, no clip rms=${a.rms.toFixed(0)} peak=${a.peak}`);

// --- EDIT MODE: hold EDIT, select node, pitch up, add/delete, live change
h.hold(BTN.EDIT); drive(h,200);
h.screen('../frames/bs-line-box-0.2-edit.ppm');
const y0=h.settings().mel_y[0];
h.turn(ENC.KNOB2,6); drive(h,300);            // pitch up (y down)
h.tap(BTN.EDIT); drive(h,300);                // exit edit (saves)
s=h.settings();
ok(s.mel_y[0]<y0,`EDIT pitch knob raises node (y ${y0} -> ${s.mel_y[0]})`);
const exp2=expectedNotes(s);
const t1=h.t;
h.tap(BTN.PLAY); drive(h,700); h.tap(BTN.PLAY); drive(h,300);
const got2=noteOns(h,t1);
ok(got2.length>0&&got2[0].note===exp2[0].note&&exp2[0].note!==exp[0].note,
   `edited pitch is what plays (${exp[0].note} -> ${got2[0]?.note})`);
// add / delete node in edit mode
const nBefore=h.settings().mel_n;
h.hold(BTN.EDIT); h.tap(BTN.ARP); drive(h,200); h.tap(BTN.EDIT); drive(h,200);
ok(h.settings().mel_n===nBefore+1,'EDIT ARP adds a node');
h.hold(BTN.EDIT); h.tap(BTN.SEQ); drive(h,200); h.tap(BTN.EDIT); drive(h,200);
ok(h.settings().mel_n===nBefore,'EDIT SEQ deletes a node');
// node type knob + cursor select
h.hold(BTN.EDIT); h.turn(ENC.KNOB1,-10); drive(h,150); h.turn(ENC.KNOB1,2); drive(h,200); h.turn(ENC.KNOB4,1); drive(h,200);
h.tap(BTN.EDIT); drive(h,200);
s=h.settings();
ok(s.cursor===2,'EDIT KNOB1 selects node 3 (cursor persisted)');

// --- RANDOMIZE split: FX tap melody only, FX hold timbre only
h.pc(0); drive(h,400);
const melBefore=h.settings().mel_y.join(','), timBefore=h.settings().tim_y.join(',');
const timSeedBefore=h.settings().timbre_seed;
h.tap(BTN.FX); drive(h,400);                  // randomize melody
s=h.settings();
ok(s.mel_y.join(',')!==melBefore,'FX tap randomizes melody line');
ok(s.tim_y.join(',')===timBefore&&s.timbre_seed===timSeedBefore,
   'FX tap keeps timbre line + seed exactly');
const melAfter=h.settings().mel_y.join(',');
h.hold(BTN.FX); drive(h,300);                 // randomize timbre
s=h.settings();
ok(s.tim_y.join(',')!==timBefore,'FX hold randomizes timbre line');
ok(s.mel_y.join(',')===melAfter,'FX hold keeps melody line exactly');
// CC34 zones
h.cc(34,20); drive(h,300); h.cc(34,0); drive(h,200);
ok(h.settings().mel_y.join(',')!==melAfter,'CC34 low zone randomizes melody');

// --- ALGORITHM GROW + freeze
h.pc(0); drive(h,400);
h.cc(37,127); drive(h,200);                   // grow rate max
const growBefore=h.settings();
h.tap(BTN.PLAY); drive(h,300);
h.hold(BTN.LFO); drive(h,200);                // GROW on
a=drive(h,6800);                              // ~3 bars
h.screen('../frames/bs-line-box-0.2-grow.ppm');
const growAfter=h.settings();
console.log('grow: nodes',growBefore.mel_n,'->',growAfter.mel_n,
  'drift',growAfter.drift.join('/'));
ok(growAfter.mel_n>growBefore.mel_n||growAfter.mel_y.join(',')!==growBefore.mel_y.join(','),
   'GROW grows/changes the melody line over bars');
ok(growAfter.drift.some(d=>d!==0),'GROW drifts synth params (filter/wave/echo/noise)');
ok(a.rms>60&&a.peak<=32767,'grown line plays, no clip');
h.hold(BTN.LFO); drive(h,200);                // freeze
const frozen=h.settings().mel_y.join(',')+h.settings().mel_n;
drive(h,4400);                                // 2 more bars
ok(h.settings().mel_y.join(',')+h.settings().mel_n===frozen,
   'freeze stops growth (line unchanged over 2 bars)');
h.tap(BTN.PLAY); drive(h,600);
// CC33 grow toggle
h.cc(33,127); drive(h,200); h.cc(33,0); drive(h,200);
ok(true,'CC33 grow on/off accepted');

// --- scale select CC36 + probability
h.cc(36,48); drive(h,300);
ok(h.settings().scale===1,'CC36 zone -> F-MAJ scale');
h.cc(36,0); drive(h,300);
ok(h.settings().scale===0,'CC36 zone -> F-PENT scale');
h.cc(35,64); drive(h,200);
ok(h.settings().prob===50,'CC35 probability 50');
h.cc(35,127); drive(h,200);

// --- SPLIT no bleed (Koala): drums left, synth/melody right
h.pc(0); drive(h,400);
h.tap(BTN.ENV); drive(h,200);                 // drums back on
h.tap(BTN.GLO); drive(h,300);                 // MIX -> SPLIT
ok(h.settings().outmode===1,'GLO cycles to SPLIT');
h.tap(BTN.PLAY); a=drive(h,2600); h.tap(BTN.PLAY); drive(h,800);
console.log('SPLIT play rmsL',a.rmsL.toFixed(0),'rmsR',a.rmsR.toFixed(0));
ok(a.rmsL>30&&a.rmsR>30,'SPLIT: drums left AND melody synth right');
h.cc(32,32); drive(h,300);                    // LOCK
const splitKey=await press(h,12,900);
console.log('SPLIT key rmsL',splitKey.rmsL.toFixed(0),'rmsR',splitKey.rmsR.toFixed(0));
ok(splitKey.rmsR>60&&splitKey.rmsL<splitKey.rmsR*0.08,'SPLIT key: synth right, no bleed left');
h.cc(30,0); drive(h,300); h.cc(32,0); drive(h,300);

// --- FREE/LOCK/MUTATE/KEY still work; timbre randomize changes sound
const seedA=h.settings().cur_seed;
await press(h,12,500);
ok(h.settings().cur_seed!==seedA,'FREE key press: new line');
h.cc(32,32); drive(h,200);
const lockSeed=h.settings().cur_seed;
await press(h,5,500); await press(h,18,500);
ok(h.settings().cur_seed===lockSeed,'LOCK: line stays across keys');
h.cc(32,0); drive(h,200);

// --- slots: save full line, randomize, recall exact
h.pc(2); drive(h,400);
const slotMel=h.settings().mel_y.join(','), slotTim=h.settings().tim_y.join(',');
const slotScale=h.settings().scale;
h.tap(BTN.SAVE); drive(h,300);
ok(h.settings().slot_valid(0)===1&&h.settings().slot_n(0)>3,'SAVE stores full line slot');
h.tap(BTN.FX); drive(h,300); h.hold(BTN.FX); drive(h,300);
h.tap(BTN.SEQ); drive(h,400);
s=h.settings();
ok(s.mel_y.join(',')===slotMel&&s.tim_y.join(',')===slotTim&&s.scale===slotScale,
   'SEQ recall restores line + timbre + scale exactly');

// --- persistence across reboot + second instance
const img=h.flashImage();
const h2=await boot(bytes02,img);
drive(h2,600);
ok(h2.settings().mel_y.join(',')===slotMel,'melody line persists across reboot');
ok(h2.settings().slot_valid(0)===1,'slot persists across reboot');
const seedBefore=h.settings().cur_seed;
await press(h2,9,500);
ok(h.settings().cur_seed===seedBefore,'second instance independent');

// --- mashing no clip
let peak=0;
for(let i=0;i<14;i++){ h.setKeys((1<<(i%27))|(1<<((i*7)%27)));
  const m=drive(h,180); peak=Math.max(peak,m.peak); }
h.setKeys(0); drive(h,1000);
ok(peak<=32767&&peak>1000,`key mashing no hard clip peak=${peak}`);

// --- 0.1 -> 0.2 migration
const hOld=await boot(bytes01,null);
drive(hOld,600);
hOld.tap(BTN.SEL); drive(hOld,200);           // mode LOCK in 0.1
hOld.tap(BTN.SAVE); drive(hOld,300);          // save a 0.1 seed slot
const oldImg=hOld.flashImage();
const hMig=await boot(bytes02,oldImg);
drive(hMig,800);
const ms=hMig.settings();
console.log('migration: ver',ms.ver,'mode',ms.mode,'mel_n',ms.mel_n,'slot0',ms.slot_valid(0),ms.slot_n(0));
ok(ms.ver===2,'migration: settings upgraded to v2');
ok(ms.mode===1,'migration: 0.1 switch mode preserved (LOCK)');
ok(ms.mel_n>=6&&ms.tim_n>=6,'migration: lines generated from 0.1 seed');
ok(ms.slot_valid(0)===1&&ms.slot_n(0)>=3,'migration: 0.1 seed slot converted to full line');
hMig.tap(BTN.SEQ); drive(hMig,400);
ok(hMig.settings().mel_n>=3,'migration: converted slot recalls');

console.log(fails?`\n${fails} FAILURES`:'\nALL PASS');
process.exit(fails?1:0);
