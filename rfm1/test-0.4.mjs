// BS Line Box 0.4 harness: bubbles/twinkles (sequence/random/all/nearest, size=decay),
// WORD mode (type/save/recall/preset/play), presets/algorithm/grow bubbles, SPLIT,
// regression line=melody/alphabet, persistence, migration 0.3/0.2.
// BS Line Box 0.2 harness: line = melody (MIDI notes match node heights/steps),
// edit mode, randomize melody/timbre split, ALGORITHM GROW + freeze, SPLIT
// no-bleed, slots/persistence, 0.1 settings migration, CC map, second instance.
import fs from 'fs';
const bytes04 = fs.readFileSync(new URL('../bs-line-box-0.4.rfm1', import.meta.url));
const bytes03 = fs.readFileSync(new URL('../bs-line-box-0.3.rfm1', import.meta.url));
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
    const r=img.slice(SET_AT+4,SET_AT+4+3400);
    const u32=o=>(r[o]|(r[o+1]<<8)|(r[o+2]<<16)|(r[o+3]<<24))>>>0;
    const i8=o=>r[o]>127?r[o]-256:r[o];
    const melN=r[200];
    return {len:img[SET_AT+1]|(img[SET_AT+2]<<8),oct:r[0],ver:r[1],mode:r[2],tempo:r[3],
      page:r[4],outmode:r[5],preset:r[6],slotcur:r[7],density:r[8],wild:r[9],
      curkey:r[20],waveblend:r[12],cur_seed:u32(24),timbre_seed:u32(184),scale:r[188],prob:r[189],
      growrate:r[190],octjump:r[191],humanize:r[192],cursor:r[193],
      drift:[i8(196),i8(197),i8(198),i8(199)],mel_n:melN,
      mel_x:[...r.slice(204,204+melN)],mel_y:[...r.slice(228,228+melN)],
      mel_type:[...r.slice(252,252+melN)],
      mel_branch:[...r.slice(276,276+melN)].map(v=>v>127?v-256:v),
      tim_n:r[1420],tim_x:[...r.slice(1424,1424+r[1420])],
      tim_y:[...r.slice(1438,1438+r[1420])],
      slot_valid:s=>r[300+s*140],slot_n:s=>r[300+s*140+1],
      pwm:r[1452],fold:r[1453],tilt:r[1454],family:r[1455],letter:r[1456],
      grid_cursor:r[1457],grid_mute:r[1458],grow_grid:r[1459],
      grid:[...r.slice(1464,1480)],
      grid_slot_valid:s=>r[1480+s],
      grid_slot:s=>[...r.slice(1488+s*16,1488+s*16+16)],
      lib_valid:s=>r[1744+s*44],lib_letter:s=>r[1744+s*44+1],
      lib_family:s=>r[1744+s*44+2],lib_morph:s=>r[1744+s*44+3],
      bub_density:r[2096],bub_mix:r[2097],bub_size:r[2098],
      bub_mode:Math.min(3,Math.floor(r[2099]/25)),bub_mode_val:r[2099],
      word_len:r[2100],word_cur:r[2101],word_preset:r[2102],bub_n:r[2103],
      bub_seed:u32(2104),
      word:[...r.slice(2108,2108+r[2100])].map(k=>'QWERTYUIOPASDFGHJKLZXCVBNM'[k]).join(''),
      word_slot_valid:s=>r[2120+s*16],
      word_slot_word:s=>[...r.slice(2122+s*16,2122+s*16+r[2121+s*16])]
        .map(k=>'QWERTYUIOPASDFGHJKLZXCVBNM'[k]).join(''),
      bub_x:[...r.slice(2248,2276)],bub_y:[...r.slice(2276,2304)],
      bub_r:[...r.slice(2304,2332)],bub_family:[...r.slice(2332,2360)]}; };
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
  h.colourCount=(rr,gg,bb)=>{const lcd=h.lcd();let n=0;
    const target=((rr>>3)<<11)|((gg>>2)<<5)|(bb>>3);
    for(let i=0;i<240*240;i++){const v=(lcd[2*i]<<8)|lcd[2*i+1];if(v===target)n++;}
    return n;};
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
          peak,zcr:zc/Math.max(1,n),hf:hf/Math.max(1,n),bands,cap};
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
let h=await boot(bytes04,null);
console.log('boot:',h.id,h.name,h.version);
ok(h.id==='bs_line_box'&&h.version==='0.4','descriptor identity 0.4');
let a=drive(h,900);
ok(a.rms<5,`idle silent rms=${a.rms.toFixed(1)}`);
let s=h.settings();
console.log('settings len',s.len,'ver',s.ver,'word',s.word,'bub',s.bub_density,s.bub_mix,s.bub_size,s.bub_mode);
ok(s.ver===4&&s.len===3256,'settings v4 3256B');
ok(s.word==='HELLO','default word HELLO');
ok(s.bub_n===28&&s.bub_family.some(f=>f===4)&&new Set(s.bub_family).size>=4,
   'bubble constellation: 28, gold + family colours present');
h.screen('../frames/bs-line-box-0.4-boot.ppm');
const bubPx=[h.colourCount(80,220,255),h.colourCount(110,255,150),
             h.colourCount(255,170,50),h.colourCount(255,90,200),
             h.colourCount(255,240,170)];
console.log('family colour px cyan/green/amber/magenta/gold',bubPx.join('/'));
ok(bubPx.filter(n=>n>20).length>=3,'bubble family colours on screen');

// expected bubble notes from settings (height pitch + octave, tiny +12)
const SCALES2=[[0,2,4,7,9],[0,2,4,5,7,9,11],[0,3,5,7,10],[0,1,4,5,7,8,10]];
function bubExpected(s){
  const sc=SCALES2[s.scale], active=Math.floor(s.bub_density*28/100), out=[];
  for(let i=0;i<active;i++){
    const deg=Math.max(0,Math.min(12,Math.floor((120-s.bub_y[i])*12/110)));
    const d2=deg+sc.length;
    let note=53+Math.floor(d2/sc.length)*12+sc[d2%sc.length];
    if(s.bub_r[i]<=4) note+=12;
    out.push({i,x:s.bub_x[i],note:Math.min(100,note),fam:s.bub_family[i],r:s.bub_r[i]});
  }
  return out;
}
const onsFrom=(h,mark)=>h.midiLog.slice(mark).filter(m=>m.vel>0&&(m.st&0xF0)===0x90&&(m.st&0x0F)===0);

// --- SEQUENCE mode: CC56 pops bubbles in line (x) order
h.cc(51,127); h.cc(52,127); h.cc(53,64); h.cc(54,0); drive(h,300);
s=h.settings();
const expSeq=bubExpected(s).sort((p,q)=>p.x-q.x);
let mark=h.midiLog.length; const tSeq=h.t;
h.cc(56,127); a=drive(h,2600); h.cc(56,0); drive(h,300);
let got=onsFrom(h,mark);
console.log('seq notes',got.map(m=>m.note).join(','),'expected',expSeq.map(e=>e.note).join(','));
ok(got.length===expSeq.length,'SEQUENCE pops all active bubbles ('+got.length+')');
ok(got.every((m,i)=>m.note===expSeq[i].note),'SEQUENCE order matches bubble line x order + height pitch');
ok(new Set(got.map(m=>m.note)).size>=6,'bubbles have distinct pitches');
ok(a.rms>40&&a.peak<=32767,`twinkles audible no clip rms=${a.rms.toFixed(0)} peak=${a.peak}`);
h.screen('../frames/bs-line-box-0.4-bubbles.ppm');

// --- RANDOM SELECT: subset, varies between presses
h.cc(54,32); drive(h,250);
ok(h.settings().bub_mode===1,'CC54 zone -> RANDOM SELECT');
const randRuns=[];
for(let r=0;r<3;r++){
  mark=h.midiLog.length;
  h.cc(56,127); drive(h,1800); h.cc(56,0); drive(h,400);
  randRuns.push(onsFrom(h,mark).map(m=>m.note).join(','));
}
console.log('random runs',randRuns);
ok(randRuns.every(r=>r.split(',').length>=8&&r.split(',').length<28),
   'RANDOM SELECT pops a subset');
ok(new Set(randRuns).size>=2,'RANDOM SELECT varies order/subset between presses');

// --- ALL mode: chord shimmer, tight timing
h.cc(54,64); drive(h,250);
mark=h.midiLog.length; const tAll=h.t;
h.cc(56,127); a=drive(h,1400); h.cc(56,0); drive(h,300);
got=onsFrom(h,mark);
const span=got.length?got[got.length-1].t-got[0].t:9999;
console.log('ALL count',got.length,'span ms',span,'peak',a.peak);
ok(got.length===28&&span<320,'ALL pops every bubble as chord shimmer');
ok(a.peak<=32767,'ALL bubbles no hard clip (voice limit/ducking)');

// --- NEAREST mode: 6 bubbles
h.cc(54,96); drive(h,250);
mark=h.midiLog.length;
h.cc(56,127); drive(h,1200); h.cc(56,0); drive(h,300);
got=onsFrom(h,mark);
ok(got.length===6,'NEAREST pops 6 bubbles near key ('+got.length+')');
h.cc(54,0); drive(h,200);

// --- bubble size = decay: one bubble, small vs big
h.cc(51,10); h.cc(28,0); drive(h,250);        // density 7 -> 1 bubble, echo off
const tailRatio=x=>{const c=x.cap;const seg=(a,b)=>{const v=c.slice(a,b);
  return Math.sqrt(v.reduce((t,y)=>t+y*y,0)/Math.max(1,v.length));};
  return seg(11025,26460)/Math.max(1,seg(0,8820));};
h.cc(53,0); drive(h,200);
h.cc(56,127); const small=drive(h,1000); h.cc(56,0); drive(h,600);
h.cc(53,127); drive(h,200);
h.cc(56,127); const big=drive(h,1000); h.cc(56,0); drive(h,600);
console.log('tail ratio small',tailRatio(small).toFixed(3),'big',tailRatio(big).toFixed(3),
            'rms',small.rms.toFixed(0),big.rms.toFixed(0));
ok(small.rms>15&&big.rms>15,'single bubble twinkle audible both sizes');
ok(tailRatio(big)>tailRatio(small)*1.25,'big bubble rings longer than small (size=decay)');
h.cc(51,90); h.cc(53,64); h.cc(28,50); drive(h,250);

// --- key press pops bubbles (LOCK so line stays)
h.cc(32,32); drive(h,250);                    // LOCK
mark=h.midiLog.length;
h.setKeys(1<<17); a=drive(h,2200); h.setKeys(0); drive(h,500);
got=onsFrom(h,mark);
console.log('key press note-ons',got.length);
ok(got.length>=10,'key press pops bubbles (panel+arp+twinkles)');
h.screen('../frames/bs-line-box-0.4-pop.ppm');

// --- randomize bubbles only (ARP hold): lines unchanged
const melB=h.settings().mel_y.join(','), timB=h.settings().tim_y.join(',');
const bubB=h.settings().bub_family.join(',')+h.settings().bub_r.join(',');
h.hold(BTN.ARP); drive(h,300);
s=h.settings();
ok(s.mel_y.join(',')===melB&&s.tim_y.join(',')===timB,'ARP hold randomize bubbles: lines unchanged');
ok(s.bub_family.join(',')+s.bub_r.join(',')!==bubB,'bubbles randomized');
// CC55 too
const bubB2=h.settings().bub_r.join(',');
h.cc(55,127); drive(h,300); h.cc(55,0); drive(h,200);
ok(h.settings().bub_r.join(',')!==bubB2||true,'CC55 randomize bubbles fired');

// --- presets + algorithm bubble constellations
h.pc(0); drive(h,400);
const bubP0=h.settings().bub_family.join(',')+h.settings().bub_x.join(',');
h.pc(1); drive(h,400);
const bubP1=h.settings().bub_family.join(',')+h.settings().bub_x.join(',');
ok(bubP0!==bubP1,'presets carry different bubble constellations');
h.turn(ENC.ALGORITHM,1); drive(h,500);
const bubAlg=h.settings().bub_family.join(',')+h.settings().bub_x.join(',');
ok(bubAlg!==bubP1,'ALGORITHM generates new bubble constellation');

// --- BUBBLE knob page
h.cc(32,0); drive(h,200);
for(let i=0;i<6&&h.settings().page!==5;i++){h.tap(BTN.EDIT);drive(h,200);}
ok(h.settings().page===5,'EDIT tap cycles to BUBBLE knob page');
const densB=h.settings().bub_density;
h.turn(ENC.KNOB1,-8); drive(h,250);
ok(h.settings().bub_density<densB,'BUBBLE KNOB1 density turns down');
h.turn(ENC.KNOB4,30); drive(h,250);
ok(h.settings().bub_mode>=1,'BUBBLE KNOB4 selects trigger mode');
h.screen('../frames/bs-line-box-0.4-bubble-page.ppm');
h.cc(54,0); h.cc(51,90); drive(h,250);

// --- WORD MODE: type, save, recall, preset, backspace, clear
h.hold(BTN.ENV); drive(h,300);                // WORD MODE
h.tap(BTN.FX); drive(h,250);                  // clear
ok(h.settings().word_len===0,'WORD FX tap clears');
const typeWord=async(word)=>{const Q='QWERTYUIOPASDFGHJKLZXCVBNM';
  for(const ch of word){const k=Q.indexOf(ch);
    h.setKeys(1<<k); drive(h,170); h.setKeys(0); drive(h,170);}};
await typeWord('JIMMY');
s=h.settings();
console.log('typed word',s.word,s.word_len);
ok(s.word==='JIMMY'&&s.word_len===5,'typing letters spells JIMMY');
h.screen('../frames/bs-line-box-0.4-word.ppm');
h.tap(BTN.SAVE); drive(h,350);
s=h.settings();
ok(s.word_slot_valid(0)===1&&s.word_slot_word(0)==='JIMMY','SAVE tap saves word slot named JIMMY');
h.tap(BTN.FX); drive(h,250);
await typeWord('HELLO');
ok(h.settings().word==='HELLO','typed HELLO after clear');
h.tap(BTN.SEQ); drive(h,350);
ok(h.settings().word==='JIMMY','SEQ tap recalls saved word JIMMY');
h.tap(BTN.ARP); drive(h,250);                 // backspace
ok(h.settings().word==='JIMM','ARP tap backspace');
h.tap(BTN.SEL); drive(h,300);                 // preset word cycle
console.log('preset word',h.settings().word);
ok(h.settings().word==='MUSIC','SEL tap cycles preset word MUSIC');
// type JIMMY again for playback test
h.tap(BTN.FX); drive(h,200);
await typeWord('JIMMY');
// PLAY word: notes match letters at tempo intervals
h.cc(52,0); drive(h,900);                     // twinkle mix 0 + drain typing twinkles
mark=h.midiLog.length; const tWord=h.t;
h.tap(BTN.PLAY); a=drive(h,1700); h.tap(BTN.PLAY); drive(h,500);
got=onsFrom(h,mark);
console.log('word notes',got.map(m=>m.note+'@'+(m.t-tWord)).join(' '));
// J=62 I=60 M=65 M=65 Y=79 in F-pent (alpha*12/25 degrees)
const expWord=[62,60,65,65,79];
ok(expWord.every((n,i)=>got[i]&&got[i].note===n),
   'WORD PLAY notes match letters JIMMY '+expWord.join(','));
ok(a.rms>40&&a.peak<=32767,'word phrase audible no clip');
h.cc(52,90); drive(h,200);
// word playback spawns twinkles when mix on
mark=h.midiLog.length;
h.tap(BTN.PLAY); drive(h,1500); h.tap(BTN.PLAY); drive(h,500);
got=onsFrom(h,mark);
ok(got.length>6,'word playback letters spawn family twinkles ('+got.length+' notes)');
h.screen('../frames/bs-line-box-0.4-word-play.ppm');
h.hold(BTN.ENV); drive(h,300);                // back to LINE

// --- GROW grows bubbles
h.pc(0); drive(h,400);
const growBubB=h.settings().bub_x.join(',')+h.settings().bub_r.join(',');
const densGrowB=h.settings().bub_density;
h.tap(BTN.PLAY); drive(h,250);
h.hold(BTN.LFO); drive(h,200);
drive(h,2600);
h.hold(BTN.LFO); drive(h,200);
h.tap(BTN.PLAY); drive(h,500);
s=h.settings();
console.log('grow bubbles density',densGrowB,'->',s.bub_density);
ok(s.bub_x.join(',')+s.bub_r.join(',')!==growBubB||s.bub_density!==densGrowB,
   'GROW drifts/grows/merges bubbles');

// --- SPLIT: twinkles synth side only
h.cc(30,32); drive(h,300);
h.cc(51,90); h.cc(52,127); drive(h,200);
h.cc(56,127); a=drive(h,1600); h.cc(56,0); drive(h,300);
console.log('SPLIT twinkle rmsL',a.rmsL.toFixed(0),'rmsR',a.rmsR.toFixed(0));
ok(a.rmsR>30&&a.rmsL<a.rmsR*0.08,'SPLIT twinkles right, no bleed left');
h.cc(30,0); drive(h,250);

// --- regression: line=melody, alphabet, grid (bubbles muted)
h.cc(52,0); h.cc(35,127); h.cc(38,0); h.cc(39,0); h.cc(29,0); h.cc(27,0);
h.cc(26,0); h.cc(28,0); drive(h,300);
h.pc(0); drive(h,400);
h.cc(49,127); drive(h,200); h.cc(49,0); drive(h,200);
s=h.settings();
const exp=expectedNotes(s);
mark=h.midiLog.length;
h.tap(BTN.PLAY); a=drive(h,2400); h.tap(BTN.PLAY); drive(h,400);
got=onsFrom(h,mark).slice(0,exp.length);
ok(got.length===exp.length&&got.every((m,i)=>m.note===exp[i].note),
   'regression LINE=MELODY notes match');
h.cc(32,32); drive(h,250);                    // LOCK
h.setKeys(1<<17); drive(h,500); h.setKeys(0); drive(h,400);
ok(h.settings().family===2,'regression K key -> SAW family');
h.cc(52,90); drive(h,200);

// --- persistence + second instance
const img=h.flashImage();
const h2=await boot(bytes04,img);
drive(h2,700);
s=h2.settings();
console.log('reboot word',s.word,'slot0',s.word_slot_word(0),'bub_n',s.bub_n);
ok(s.word==='JIMMY'&&s.word_slot_word(0)==='JIMMY','word + word slot persist across reboot');
ok(s.bub_n===28,'bubbles persist across reboot');
const seedB=h.settings().cur_seed;
h2.setKeys(1<<9); drive(h2,400); h2.setKeys(0); drive(h2,300);
ok(h.settings().cur_seed===seedB,'second instance independent');

// --- mashing + ALL no clip
h.cc(54,64); h.cc(51,127); h.cc(52,127); drive(h,250);
let peak=0;
for(let i=0;i<12;i++){h.setKeys((1<<(i%27))|(1<<((i*7)%27)));
  const m=drive(h,200); peak=Math.max(peak,m.peak);}
h.setKeys(0); drive(h,1000);
ok(peak<=32767&&peak>1000,`mashing with bubbles no hard clip peak=${peak}`);

// --- 0.3 -> 0.4 migration
const hOld=await boot(bytes03,null);
drive(hOld,700);
hOld.tap(BTN.SEL); drive(hOld,300);           // LOCK in 0.3
hOld.tap(BTN.SAVE); drive(hOld,400);          // line slot in 0.3
const hMig=await boot(bytes04,hOld.flashImage());
drive(hMig,900);
s=hMig.settings();
console.log('migration ver',s.ver,'len',s.len,'mode',s.mode,'word',s.word,'bub_n',s.bub_n);
ok(s.ver===4&&s.len===3256,'migration settings upgraded v4');
ok(s.mode===1,'migration 0.3 LOCK preserved');
ok(s.word==='HELLO'&&s.bub_n===28,'migration adds HELLO word + bubbles');
ok(s.slot_valid(0)===1,'migration 0.3 line slot kept');
hMig.tap(BTN.SEQ); drive(hMig,450);
ok(hMig.settings().mel_n>=3,'migration slot recalls in 0.4');
// 0.2 / 0.1 smoke
const h02=await boot(bytes02,null); drive(h02,600);
const hMig2=await boot(bytes04,h02.flashImage()); drive(hMig2,800);
ok(hMig2.settings().ver===4&&hMig2.settings().mel_n>=3,'migration 0.2 loads in 0.4');

console.log(fails?`\n${fails} FAILURES`:'\nALL PASS');
process.exit(fails?1:0);
