// BS Line Box 0.3 harness: alphabet wave families, library save/recall, 4x4 grid, wave morph/PWM/fold/tilt, colours, SPLIT, migration 0.2/0.1.
// BS Line Box 0.2 harness: line = melody (MIDI notes match node heights/steps),
// edit mode, randomize melody/timbre split, ALGORITHM GROW + freeze, SPLIT
// no-bleed, slots/persistence, 0.1 settings migration, CC map, second instance.
import fs from 'fs';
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
    const r=img.slice(SET_AT+4,SET_AT+4+2200);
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
      lib_family:s=>r[1744+s*44+2],lib_morph:s=>r[1744+s*44+3]}; };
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
let h=await boot(bytes03,null);
console.log('boot:',h.id,h.name,h.version);
ok(h.id==='bs_line_box'&&h.name==='BS Line Box'&&h.version==='0.3','descriptor identity 0.3');
let a=drive(h,900);
ok(a.rms<5,`idle silent rms=${a.rms.toFixed(1)}`);
let s=h.settings();
console.log('settings len',s.len,'ver',s.ver,'family',s.family,'grid',s.grid.join(''));
ok(s.ver===3&&s.len===2096&&s.mel_n>=6&&s.grid.some(v=>v>0)&&s.grow_grid===1,
   'settings v3 (2096B), grid preset loaded, grow-grid on');
h.screen('../frames/bs-line-box-0.3-boot.ppm');

// --- regression: line = melody (grid cleared, drums off)
h.cc(35,127); h.cc(38,0); h.cc(39,0); h.cc(29,0); h.cc(27,0); h.cc(26,0); h.cc(28,0);
drive(h,300);
h.tap(BTN.ENV); drive(h,200);                 // drums off
h.pc(0); drive(h,400);                        // preset 1 (also loads grid)
h.cc(49,127); drive(h,200); h.cc(49,0); drive(h,200); // clear grid
ok(h.settings().grid.every(v=>v===0),'CC49 clears grid');
s=h.settings();
const exp=expectedNotes(s);
const t0=h.t;
h.tap(BTN.PLAY); a=drive(h,2400); h.tap(BTN.PLAY); drive(h,400);
const got=noteOns(h,t0).slice(0,exp.length);
ok(got.length===exp.length&&got.every((m,i)=>m.note===exp[i].note),
   'LINE = MELODY still: MIDI notes match node heights');
ok(a.rms>60&&a.peak<=32767,`melody sounds, no clip rms=${a.rms.toFixed(0)} peak=${a.peak}`);

// --- ALPHABET WAVE SOUNDS: letter -> family, harmonic content differs
h.cc(32,32); drive(h,300);                    // LOCK (line stays, letter sound changes)
const pressKey=async(k,ms=700)=>{const r=await press(h,k,ms);drive(h,250);return r;};
// sustained letter with fold/tilt/filter neutralised: isolates family waveform
const pressNeutral=async(k)=>{h.setKeys(1<<k);drive(h,350);
  h.cc(42,0);h.cc(43,64);h.cc(24,127);const r=drive(h,500);
  h.setKeys(0);drive(h,400);return r;};
const aA=await pressNeutral(10);                  // A = sine
s=h.settings();
ok(s.family===0&&s.letter===10,`A key -> SINE family (morph ${s.waveblend})`);
const aB=await pressNeutral(23);                  // B = tri
ok(h.settings().family===1,'B key -> TRI family');
const aK=await pressNeutral(17);                  // K = saw
s=h.settings();
ok(s.family===2&&s.letter===17,`K key -> SAW family (morph ${s.waveblend} pwm ${s.pwm} fold ${s.fold} tilt ${s.tilt})`);
h.screen('../frames/bs-line-box-0.3-alphabet.ppm');
const sawPx=h.colourCount(255,170,50);
ok(sawPx>40,`saw amber colour on screen (${sawPx}px: letter/timbre/scope)`);
const aH=await pressNeutral(15);                  // H = square
ok(h.settings().family===3,'H key -> SQUARE family');
const hfR=x=>x.hf/Math.max(1,x.rms);
// harmonic energy ratio H2..H6 / H1 at exact fundamental (last half of capture)
const harmR=(x,f0)=>{const c=x.cap.slice(Math.floor(x.cap.length/2));
  const mag=f=>{let re=0,im=0;const w=2*Math.PI*f/44100;
    for(let i=0;i<c.length;i++){re+=c[i]*Math.cos(w*i);im-=c[i]*Math.sin(w*i);}
    return Math.hypot(re,im)/c.length;};
  const h1=mag(f0);let e=0;for(let k=2;k<=6;k++)e+=mag(f0*k)**2;
  return Math.sqrt(e)/Math.max(1,h1);};
const hA=harmR(aA,440),hB=harmR(aB,1568),hK=harmR(aK,880),hH=harmR(aH,698);
console.log('harmonic ratio sine',hA.toFixed(3),'tri',hB.toFixed(3),
            'saw',hK.toFixed(3),'square',hH.toFixed(3),
            'rms',aA.rms.toFixed(0),aK.rms.toFixed(0),aH.rms.toFixed(0));
ok(aA.rms>40&&aK.rms>40&&aH.rms>40,'alphabet sounds audible');
ok(hK>hA*1.5,'SAW harmonic content >> SINE');
ok(hH>hA*1.4,'SQUARE harmonic content >> SINE');

// --- WAVE MORPH knob/CC: sine -> tri -> saw -> square -> line, live
await pressKey(17,400);                       // K saw again
h.cc(42,0); h.cc(43,64); h.cc(41,64); drive(h,250); // fold0 tilt~50 pwm~50
h.setKeys(1<<17); drive(h,500);               // hold K
const morphSegs=[];
for(const ccv of [0,32,64,96,127]){
  h.cc(23,ccv); const seg=drive(h,450); morphSegs.push(seg);
  console.log('morph CC23',ccv,'->',h.settings().waveblend,'hf/rms',hfR(seg).toFixed(3),'rms',seg.rms.toFixed(0));
}
h.setKeys(0); drive(h,500);
ok(h.settings().waveblend===100,'CC23 full -> drawn LINE morph 100');
const mH=morphSegs.map(x=>harmR(x,880));
console.log('morph harmonic ratios sine/tri/saw/square/line',mH.map(v=>v.toFixed(3)).join('/'));
ok(mH[2]>mH[0]*1.6,'morph sine->saw raises harmonic content live');
ok(mH[3]>mH[0]*1.4,'morph sine->square raises harmonic content live');
ok(morphSegs.every(x=>x.rms>25&&x.peak<=32767),'all morph zones audible, no clip');
// PWM / fold / tilt CCs
h.cc(41,100); h.cc(42,80); h.cc(43,90); drive(h,300);
s=h.settings();
ok(s.pwm===78&&s.fold===62&&s.tilt===70,`CC41/42/43 PWM/fold/tilt (${s.pwm}/${s.fold}/${s.tilt})`);
h.cc(42,0); drive(h,200);

// --- LIBRARY: save letter sound, change, recall exact and USE
await pressKey(17,500);                       // K-SAW
const libBefore=h.settings();
h.hold(BTN.SAVE); drive(h,300);               // save to library slot 1
s=h.settings();
ok(s.lib_valid(0)===1&&s.lib_family(0)===2&&s.lib_letter(0)===17,
   'SAVE hold stores K-SAW in library slot 1');
await pressKey(10,500);                       // A sine (different sound)
ok(h.settings().family===0,'changed to A-SINE');
h.hold(BTN.SEQ); drive(h,300);                // recall/use library
s=h.settings();
console.log('recalled family',s.family,'morph',s.waveblend,'pwm',s.pwm,'fold',s.fold,'tilt',s.tilt);
ok(s.family===2&&s.letter===17&&s.waveblend===libBefore.waveblend&&
   s.pwm===libBefore.pwm&&s.fold===libBefore.fold&&s.tilt===libBefore.tilt&&
   s.tim_y.join(',')===libBefore.tim_y.join(','),
   'SEQ hold recalls K-SAW exact timbre (morph/shape/timbre line)');
// CC44 family zones + CC45 library zones
h.cc(44,10); drive(h,250);
ok(h.settings().family===0,'CC44 zone -> SINE');
h.cc(45,0); drive(h,250);
ok(h.settings().family===2,'CC45 zone -> library slot 1 (K-SAW)');

// --- 4x4 GRID: enter, clear, toggle cells, save/recall, randomize, mute
h.hold(BTN.SEL); drive(h,300);                // GRID MODE
h.tap(BTN.FX); drive(h,300);                  // clear
ok(h.settings().grid.every(v=>v===0),'GRID FX tap clears');
for(const k of [1,6,11,13]){ h.setKeys(1<<k); drive(h,180); h.setKeys(0); drive(h,180); }
s=h.settings();
console.log('grid',s.grid.join(''));
ok(s.grid[1]===1&&s.grid[6]===1&&s.grid[11]===1&&s.grid[13]===1&&
   s.grid.reduce((x,y)=>x+y,0)===4,'grid keys toggle ACCENT/HARM/BASS/DRUM cells level1');
// repeated press cycles level
h.setKeys(1<<1); drive(h,180); h.setKeys(0); drive(h,180);
ok(h.settings().grid[1]===2,'repeated press cycles cell to level2');
h.setKeys(1<<1); drive(h,180); h.setKeys(0); drive(h,180);
h.setKeys(1<<1); drive(h,180); h.setKeys(0); drive(h,180);
ok(h.settings().grid[1]===0,'level cycles 3 -> 0 off');
h.setKeys(1<<1); drive(h,180); h.setKeys(0); drive(h,180);
h.screen('../frames/bs-line-box-0.3-grid.ppm');
const rowPx=[h.colourCount(255,190,70),h.colourCount(255,110,190),
             h.colourCount(100,170,255),h.colourCount(120,255,150)];
console.log('grid row colour px',rowPx.join('/'));
ok(rowPx.every(n=>n>60),'grid rows colour-coded (accent/harm/bass/drum)');
// knob navigation + level
console.log('cursor before knobs',h.settings().grid_cursor);
h.turn(ENC.KNOB1,-3); drive(h,200); console.log('cursor after KNOB1',h.settings().grid_cursor);
h.turn(ENC.KNOB2,-3); drive(h,200);           // row -> 0
console.log('grid cursor now',h.settings().grid_cursor);
ok(h.settings().grid_cursor===0,'grid knobs navigate cursor to cell 0');
h.turn(ENC.KNOB3,2); drive(h,200);
ok(h.settings().grid[0]===2,'grid KNOB3 sets cell level');
h.turn(ENC.KNOB3,-2); drive(h,200);
// mute row
h.turn(ENC.KNOB2,3); drive(h,200);            // row 3 drums
h.tap(BTN.ENV); drive(h,250);
ok((h.settings().grid_mute>>3&1)===1,'ENV in grid mutes cursor row');
h.tap(BTN.ENV); drive(h,250);
ok((h.settings().grid_mute>>3&1)===0,'ENV again unmutes');
// save / clear / recall grid slot
const gridBefore=h.settings().grid.join(',');
h.tap(BTN.SAVE); drive(h,300);
ok(h.settings().grid_slot_valid(0)===1,'SAVE tap in grid stores grid slot');
h.tap(BTN.FX); drive(h,300);
ok(h.settings().grid.every(v=>v===0),'grid cleared before recall');
h.tap(BTN.SEQ); drive(h,300);
ok(h.settings().grid.join(',')===gridBefore,'SEQ tap in grid recalls grid exact');
// randomize
let changed=false;
for(let i=0;i<3&&!changed;i++){ h.tap(BTN.ARP); drive(h,300);
  changed=h.settings().grid.join(',')!==gridBefore; }
ok(changed,'ARP in grid randomizes pattern');
h.hold(BTN.SEL); drive(h,300);                // back to LINE mode

// --- GRID PLAYBACK locked with line: lanes hit MIDI channels
h.cc(49,127); drive(h,200); h.cc(49,0); drive(h,200);
h.hold(BTN.SEL); drive(h,250);
for(const k of [1,6,11,13]){ h.setKeys(1<<k); drive(h,150); h.setKeys(0); drive(h,150); }
h.hold(BTN.SEL); drive(h,250);
h.tap(BTN.ENV); drive(h,250);                 // drums on
h.cc(35,0); drive(h,200);                     // melody prob 0 (accents may still play)
const gt0=h.t; const logFrom=h.midiLog.length;
h.tap(BTN.PLAY); a=drive(h,2500); h.tap(BTN.PLAY); drive(h,500);
const glog=h.midiLog.slice(logFrom).filter(m=>m.vel>0&&(m.st&0xF0)===0x90);
console.log('grid MIDI',glog.map(m=>'ch'+((m.st&15)+1)+':'+m.note+'@'+(m.t-gt0)).join(' '));
ok(glog.some(m=>(m.st&15)===9&&m.note===45),'GRID ACCENT lane -> drum click ch10');
ok(glog.some(m=>(m.st&15)===0&&m.note===62),'GRID HARMONY lane -> note ch1');
ok(glog.some(m=>(m.st&15)===1),'GRID BASS lane -> bass ch2');
ok(glog.some(m=>(m.st&15)===9&&m.note===36),'GRID DRUM lane -> kick ch10');
ok(a.rms>40&&a.peak<=32767,'grid+line plays, no clip');
h.cc(35,127); drive(h,200);

// --- GROW mutates grid too (toggleable)
const gridGrowBefore=h.settings().grid.join(',');
h.tap(BTN.PLAY); drive(h,250);
h.hold(BTN.LFO); drive(h,200);                // GROW on
drive(h,2400);
h.hold(BTN.LFO); drive(h,200);                // freeze
h.tap(BTN.PLAY); drive(h,400);
console.log('grid grow',gridGrowBefore,'->',h.settings().grid.join(''));
ok(h.settings().grid.join(',')!==gridGrowBefore,'GROW mutates a grid cell per bar');
h.cc(48,0); drive(h,200);
ok(h.settings().grow_grid===0,'CC48 grow-grid off');
h.cc(48,127); drive(h,200);

// --- EDIT / randomize regression
h.pc(0); drive(h,400);
const melB=h.settings().mel_y.join(','), timB=h.settings().tim_y.join(',');
h.tap(BTN.FX); drive(h,350);
ok(h.settings().mel_y.join(',')!==melB&&h.settings().tim_y.join(',')===timB,
   'FX tap randomizes melody only');
h.hold(BTN.EDIT); drive(h,200); h.turn(ENC.KNOB1,-30); drive(h,200);
const y0=h.settings().mel_y[0];
h.turn(ENC.KNOB2,y0>65?6:-6); drive(h,250);
h.tap(BTN.EDIT); drive(h,250);
ok(h.settings().mel_y[0]!==y0,'EDIT pitch knob still works');
// WAVE knob page screen
h.tap(BTN.EDIT); drive(h,250);                // page LINE->WAVE (page was 0)
h.screen('../frames/bs-line-box-0.3-wave.ppm');
ok(h.settings().page===1,'EDIT tap cycles to WAVE knob page');
h.turn(ENC.KNOB1,-10); drive(h,250);
ok(h.settings().waveblend<100,'WAVE KNOB1 morph turns down');

// --- SPLIT no bleed
h.cc(30,32); drive(h,300);                    // SPLIT via CC30 zone
ok(h.settings().outmode===1,'CC30 SPLIT');
const splitKey=await press(h,17,900);
console.log('SPLIT key rmsL',splitKey.rmsL.toFixed(0),'rmsR',splitKey.rmsR.toFixed(0));
ok(splitKey.rmsR>60&&splitKey.rmsL<splitKey.rmsR*0.08,'SPLIT key synth right, no bleed left');
h.cc(30,0); drive(h,250);

// --- slots + persistence + second instance
h.pc(2); drive(h,400);
const slotMel=h.settings().mel_y.join(','), slotGrid=h.settings().grid.join(',');
h.tap(BTN.SAVE); drive(h,300);
h.tap(BTN.FX); drive(h,300);
h.cc(49,127); drive(h,200); h.cc(49,0); drive(h,200);
h.tap(BTN.SEQ); drive(h,400);
s=h.settings();
ok(s.mel_y.join(',')===slotMel&&s.grid.join(',')===slotGrid,
   'line slot recall restores melody + grid');
const img=h.flashImage();
const h2=await boot(bytes03,img);
drive(h2,600);
ok(h2.settings().mel_y.join(',')===slotMel&&h2.settings().lib_valid(0)===1&&
   h2.settings().grid_slot_valid(0)===1,
   'melody + library + grid slot persist across reboot');
const seedBefore=h.settings().cur_seed;
await press(h2,9,500);
ok(h.settings().cur_seed===seedBefore,'second instance independent');

// --- mashing no clip
let peak=0;
for(let i=0;i<14;i++){ h.setKeys((1<<(i%27))|(1<<((i*7)%27)));
  const m=drive(h,180); peak=Math.max(peak,m.peak); }
h.setKeys(0); drive(h,1000);
ok(peak<=32767&&peak>1000,`key mashing no hard clip peak=${peak}`);

// --- 0.2 -> 0.3 migration
const hOld=await boot(bytes02,null);
drive(hOld,600);
hOld.tap(BTN.SEL); drive(hOld,250);           // LOCK in 0.2
hOld.tap(BTN.SAVE); drive(hOld,350);          // save line slot in 0.2
const oldImg=hOld.flashImage();
const hMig=await boot(bytes03,oldImg);
drive(hMig,800);
const ms=hMig.settings();
console.log('migration ver',ms.ver,'mode',ms.mode,'family',ms.family,
            'grid',ms.grid.join(''),'slot0',ms.slot_valid(0));
ok(ms.ver===3,'migration: settings upgraded to v3');
ok(ms.mode===1,'migration: 0.2 switch mode preserved (LOCK)');
ok(ms.mel_n>=6&&ms.grid.some(v=>v>0),'migration: line kept, grid preset added');
ok(ms.slot_valid(0)===1,'migration: 0.2 slot kept');
hMig.tap(BTN.SEQ); drive(hMig,400);
ok(hMig.settings().mel_n>=3,'migration: slot recalls in 0.3');
// 0.1 -> 0.3 migration smoke
const h01=await boot(bytes01,null);
drive(h01,600); h01.tap(BTN.SAVE); drive(h01,350);
const hMig1=await boot(bytes03,h01.flashImage());
drive(hMig1,800);
ok(hMig1.settings().ver===3&&hMig1.settings().mel_n>=3,'migration: 0.1 settings load in 0.3');

console.log(fails?`\n${fails} FAILURES`:'\nALL PASS');
process.exit(fails?1:0);
