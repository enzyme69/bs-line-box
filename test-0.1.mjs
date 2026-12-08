// BS Line Box 0.1 harness: pattern determinism, FREE/LOCK/MUTATE/KEY switch,
// SPLIT no-bleed, clipping, saved-slot persistence, second instance, CC map.
import fs from 'fs';
const bytes = fs.readFileSync(new URL('../bs-line-box-0.1.rfm1', import.meta.url));
const BTN = { OCT_DOWN:0, OCT_UP:1, FX:2, SEL:3, ENV:4, LFO:5, EDIT:6, GLO:7,
              HOME:8, SAVE:9, ARP:10, SEQ:11, PLAY:12, REC:13 };
const ENC = { SELECT:0, ALGORITHM:1, KNOB1:2, KNOB2:3, KNOB3:4, KNOB4:5, PRESETS:6 };
const SET_AT = 0xFC000;
let fails = 0;
const ok = (c,m)=>{ console.log((c?'PASS ':'FAIL ')+m); if(!c) fails++; };

async function boot(flash){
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
           name:cstr(rd32(core+off(2))),version:cstr(rd32(core+off(3)))};
  h.setBtn=(id,on)=>{const a=panel+poff(1);
    mem.setUint32(a,on?mem.getUint32(a,true)|(1<<id):mem.getUint32(a,true)&~(1<<id),true);};
  h.tap=id=>{h.setBtn(id,true);drive(h,60);h.setBtn(id,false);drive(h,60);};
  h.setKeys=m=>mem.setUint32(panel+poff(0),m,true);
  h.turn=(enc,d)=>{const a=panel+poff(4)+enc*4;
    mem.setInt32(a,mem.getInt32(a,true)+d,true);};
  h.settings=()=>{ e.rfm1_flash_sync();
    const img=new Uint8Array(e.memory.buffer,e.rfm1_flash(),1048576);
    const r=img.slice(SET_AT+4,SET_AT+4+184);
    const u32=o=>r[o]|(r[o+1]<<8)|(r[o+2]<<16)|(r[o+3]<<24);
    return {len:img[SET_AT+1]|(img[SET_AT+2]<<8),oct:r[0],ver:r[1],mode:r[2],tempo:r[3],
      page:r[4],outmode:r[5],preset:r[6],slotcur:r[7],density:r[8],wild:r[9],
      mutstep:r[10],bright:r[11],waveblend:r[12],filter:r[13],decay:r[14],noise:r[15],
      arpamt:r[16],echo:r[17],swing:r[18],drums:r[19],curkey:r[20],
      cur_seed:u32(24)>>>0, key_seed:k=>u32(28+4*k)>>>0,
      slot_seed:s=>u32(136+4*s)>>>0, slot_valid:s=>r[176+s]}; };
  h.flashImage=()=>{ e.rfm1_flash_sync();
    return new Uint8Array(e.memory.buffer,e.rfm1_flash(),1048576).slice(); };
  h.midi=()=>{ const out=[]; const p2=e.rfm1_alloc(4);
    while(e.rfm1_midi_out_take(p2)!==0) out.push(mem.getUint32(p2,true)); return out; };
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
    owed+=44100/1000;
    while(owed>=128){ owed-=128; e.rfm1_audio(out,128);
      const s=new Int16Array(e.memory.buffer,out,256);
      for(let j=0;j<256;j+=2){ const l=s[j],r=s[j+1],v=(l+r)/2;
        sumL+=l*l; sumR+=r*r; n++;
        peak=Math.max(peak,Math.abs(l),Math.abs(r));
        if((v>=0)!==(prev>=0))zc++; hf+=Math.abs(v-prev); prev=v;
        if(cap.length<160000)cap.push(v); } }
  }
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
const pixDiff=(A,B)=>{ let d=0; for(let i=0;i<A.length;i+=2) if(A[i]!==B[i]||A[i+1]!==B[i+1]) d++;
  return d/(A.length/2); };
const press=async(h,k,ms=800)=>{ h.setKeys(1<<k); const a=drive(h,ms); h.setKeys(0); drive(h,300); return a; };

// --- boot / identity / defaults
let h=await boot(null);
console.log('boot:',h.id,h.name,h.version);
ok(h.id==='bs_line_box'&&h.name==='BS Line Box'&&h.version==='0.1','descriptor identity 0.1');
let a=drive(h,900);
ok(a.rms<5,`idle silent rms=${a.rms.toFixed(1)}`);
ok(h.settings().mode===0,'default switch FREE');
ok(h.settings().ver===1,'settings ver=1');
h.screen('../frames/bs-line-box-0.1-boot.ppm');

// dry + quiet-noise for clean timbre comparisons
h.cc(26,0); h.cc(28,0); drive(h,300);

// --- FREE: every press new pattern + new sound
const seed0=h.settings().cur_seed;
const freeA=await press(h,12); const lcdA=h.lcd(); const seedA=h.settings().cur_seed;
drive(h,900);
const freeB=await press(h,12); const lcdB=h.lcd(); const seedB=h.settings().cur_seed;
console.log('FREE seeds',seed0.toString(16),seedA.toString(16),seedB.toString(16),
  'rms',freeA.rms.toFixed(0),freeB.rms.toFixed(0),'dist',dist(freeA,freeB).toFixed(3),
  'pixdiff',pixDiff(lcdA,lcdB).toFixed(3));
ok(freeA.rms>60&&freeB.rms>60,'FREE key presses sound');
ok(seedA!==seed0&&seedB!==seedA,'FREE: new seed every press');
ok(pixDiff(lcdA,lcdB)>0.01,'FREE: drawing changes');
ok(dist(freeA,freeB)>0.08,'FREE: timbre changes with pattern');
const freePix=pixDiff(lcdA,lcdB);
const freeDist=dist(freeA,freeB);

// --- determinism: save slot, change pattern, recall -> same seed + same sound
h.tap(BTN.SAVE); drive(h,300);
ok(h.settings().slot_valid(0)===1&&h.settings().slot_seed(0)===seedB,'SAVE stores seed in slot 1');
const savedSound=await press(h,12); // FREE press changes pattern again (new sound)
drive(h,900);
h.tap(BTN.SEQ); drive(h,400);        // recall slot 1
ok(h.settings().cur_seed===seedB,'SEQ recall restores saved seed exactly');
// LOCK so the next press plays the recalled pattern unchanged
h.tap(BTN.SEL); drive(h,300);
ok(h.settings().mode===1,'SEL cycles FREE->LOCK');
const recallSound=await press(h,12);
drive(h,900);
const recallSound2=await press(h,12);
console.log('determinism dist (same pattern twice)',dist(recallSound,recallSound2).toFixed(3));
ok(dist(recallSound,recallSound2)<0.25,'same pattern = same sound (deterministic)');

// --- LOCK: timbre stays across pitches, seed unchanged
const lockSeed=h.settings().cur_seed;
const lockLow=await press(h,2); drive(h,700);
const lockHigh=await press(h,20); drive(h,700);
ok(h.settings().cur_seed===lockSeed,'LOCK: seed unchanged across keys');
ok(lockLow.rms>60&&lockHigh.rms>60&&lockHigh.zcr>lockLow.zcr,
   `LOCK: pitch changes (zcr ${lockLow.zcr.toFixed(3)} -> ${lockHigh.zcr.toFixed(3)})`);

// --- MUTATE: small change vs FREE big change
h.tap(BTN.SEL); drive(h,300);
ok(h.settings().mode===2,'SEL cycles LOCK->MUTATE');
const lcdBefore=h.lcd();
const mutA=await press(h,12,800); drive(h,700);
const mutPix=pixDiff(lcdBefore,h.lcd());
const mutB=await press(h,12,800); drive(h,700);
const mutDist=dist(mutA,mutB);
console.log('MUTATE pixdiff',mutPix.toFixed(4),'audio dist',mutDist.toFixed(3),
  'FREE pixdiff',freePix.toFixed(4),'audio dist',freeDist.toFixed(3));
ok(mutPix>0.0005,'MUTATE: drawing nudges');
ok(mutDist<freeDist,'MUTATE: timbre change smaller than FREE re-roll');

// --- KEY: each key owns its pattern, revisit recalls
h.tap(BTN.SEL); drive(h,300);
ok(h.settings().mode===3,'SEL cycles MUTATE->KEY');
await press(h,3,500); const keySeed3=h.settings().cur_seed;
await press(h,17,500); const keySeed17=h.settings().cur_seed;
await press(h,3,500); const keySeed3b=h.settings().cur_seed;
ok(keySeed3!==keySeed17,'KEY: different keys, different patterns');
ok(keySeed3b===keySeed3,'KEY: revisiting a key recalls its pattern');
h.tap(BTN.SEL); drive(h,300);
ok(h.settings().mode===0,'SEL cycles KEY->FREE');

// --- CC map: CC20 wildness, CC32 mode zones, PC preset, CC21 mutate
h.cc(20,127); drive(h,300);
ok(h.settings().wild===100,`CC20=127 wildness 100 (got ${h.settings().wild})`);
h.cc(20,64); drive(h,300);
ok(h.settings().wild===50,'CC20=64 wildness 50');
h.cc(32,48); drive(h,300);
ok(h.settings().mode===1,'CC32 zone -> LOCK');
h.cc(32,0); drive(h,300);
ok(h.settings().mode===0,'CC32 zone -> FREE');
h.pc(2); drive(h,400);
ok(h.settings().preset===2,'PC2 loads preset 3');
const preSeed=h.settings().cur_seed;
h.cc(21,127); drive(h,300); h.cc(21,0); drive(h,200);
ok(h.settings().cur_seed!==preSeed,'CC21 mutate trigger changes pattern');
h.turn(ENC.PRESETS,1); drive(h,400);
ok(h.settings().preset===3,'PRESETS encoder steps curated patterns');
h.turn(ENC.ALGORITHM,1); drive(h,400);
ok(h.settings().cur_seed!==preSeed,'ALGORITHM full random surprise');
h.screen('../frames/bs-line-box-0.1-algorithm.ppm');

// --- groove + SPLIT no bleed (Koala)
h.cc(27,0); drive(h,200);            // arp off: isolate drums vs synth
h.tap(BTN.GLO); drive(h,300);        // MIX -> SPLIT
ok(h.settings().outmode===1,'GLO cycles to SPLIT');
h.tap(BTN.PLAY);
a=drive(h,2600);
console.log('SPLIT groove rmsL',a.rmsL.toFixed(0),'rmsR',a.rmsR.toFixed(0));
ok(a.rmsL>40,'SPLIT groove: drums on left');
ok(a.rmsR<a.rmsL*0.6,'SPLIT groove: synth side much quieter (bass only)');
h.tap(BTN.PLAY); drive(h,1200);
const splitKey=await press(h,12,900);
console.log('SPLIT key rmsL',splitKey.rmsL.toFixed(0),'rmsR',splitKey.rmsR.toFixed(0));
ok(splitKey.rmsR>60&&splitKey.rmsL<splitKey.rmsR*0.08,'SPLIT key: synth right, no bleed left');
h.cc(30,0); drive(h,300);
ok(h.settings().outmode===0,'CC30 zone -> MIX');
h.cc(27,70); drive(h,200);
h.tap(BTN.PLAY); a=drive(h,3000); h.tap(BTN.PLAY); drive(h,600);
ok(a.rms>60&&a.peak<=32767,`groove arp+drums sound, no clip peak=${a.peak}`);
h.screen('../frames/bs-line-box-0.1-groove.ppm');
// MIDI out: drums ch10 seen during groove
const pkts=h.midi();
const drumPkts=pkts.filter(p=>((p>>8)&0xF)===9).length;
const keyPkts=pkts.filter(p=>((p>>8)&0xF)===0).length;
console.log('midi out pkts',pkts.length,'drums ch10',drumPkts,'keys ch1',keyPkts);
ok(drumPkts>0,'MIDI out drums on ch10');

// --- mashing: no clipping
let peak=0;
for(let i=0;i<14;i++){ h.setKeys((1<<(i%27))|(1<<((i*7)%27))); const m=drive(h,180);
  peak=Math.max(peak,m.peak); }
h.setKeys(0); drive(h,1200);
ok(peak<=32767&&peak>1000,`key mashing no hard clip peak=${peak}`);

// --- persistence: slots + mode survive reboot from flash image
h.cc(32,80); drive(h,300);           // MUTATE mode
const img=h.flashImage();
const h2=await boot(img);
drive(h2,600);
ok(h2.settings().mode===2,'mode persists across reboot');
ok(h2.settings().slot_valid(0)===1,'saved slot persists across reboot');
h2.tap(BTN.SEQ); drive(h2,400);
ok(h2.settings().cur_seed===h2.settings().slot_seed(0),'recall after reboot restores seed');

// --- second instance independent
const seedBefore=h.settings().cur_seed;
await press(h2,9,500);
ok(h.settings().cur_seed===seedBefore,'second instance does not disturb first');

console.log(fails?`\n${fails} FAILURES`:'\nALL PASS');
process.exit(fails?1:0);
