/* ElectroHeart binary protocol:
   A5 5A | uint16 sequence LE | uint16 ADC1 LE | uint16 ADC2 LE | uint16 ADC3 LE
   10 bytes per frame. Firmware target: classic ESP32, 4000 frames/second.
*/
"use strict";
const FRAME=10, HEADER0=0xA5, HEADER1=0x5A, SAMPLE_RATE=4000, DISPLAY_POINTS=600;
const state={port:null,reader:null,buffer:new Uint8Array(0),running:false,paused:false,frames:0,lastSeq:null,lastTime:0,rateCount:0,rateStart:0,history:[[],[],[]],csv:[],events:[[],[],[]],lastPeak:[0,0,0],baseline:[2048,2048,2048],noise:[12,12,12],audio:null,audioQueue:[[],[],[]]};
const $=id=>document.getElementById(id);
function setStatus(s,online=false){$("connectionStatus").textContent=s;$("statusDot").classList.toggle("online",online)}
function setError(s){$("errorText").textContent=s}
function setButtons(connected){$("connectBtn").disabled=connected;$("disconnectBtn").disabled=!connected;$("pauseBtn").disabled=!connected;$("csvBtn").disabled=!connected;$("audioBtn").disabled=!connected}
function appendBuffer(a,b){const c=new Uint8Array(a.length+b.length);c.set(a);c.set(b,a.length);return c}
async function connect(){
  setError("");
  if(!("serial" in navigator)){setError("Web Serial is unavailable. Use Chrome or Edge on Windows over HTTPS, then pair the ESP32 SPP device and select its outgoing Bluetooth COM port.");return}
  try{
    state.port=await navigator.serial.requestPort();
    await state.port.open({baudRate:115200,bufferSize:65536});
    state.running=true;state.paused=false;state.buffer=new Uint8Array(0);state.frames=0;state.csv=[];
    setButtons(true);$("pauseBtn").textContent="Pause display";setStatus("Connected · receiving",true);
    state.reader=state.port.readable.getReader();readLoop();
  }catch(e){setError(e.message||String(e));setStatus("Disconnected");setButtons(false)}
}
async function readLoop(){
  try{while(state.running){const {value,done}=await state.reader.read();if(done)break;if(value)consume(value)}}
  catch(e){if(state.running)setError("Serial read error: "+e.message)}
  finally{if(state.running)await disconnect()}
}
function consume(chunk){
  state.buffer=appendBuffer(state.buffer,chunk);
  while(state.buffer.length>=FRAME){
    let p=-1;for(let i=0;i<=state.buffer.length-2;i++){if(state.buffer[i]===HEADER0&&state.buffer[i+1]===HEADER1){p=i;break}}
    if(p<0){state.buffer=state.buffer.slice(Math.max(0,state.buffer.length-1));return}
    if(p>0)state.buffer=state.buffer.slice(p);
    if(state.buffer.length<FRAME)return;
    const d=state.buffer;const seq=d[2]|(d[3]<<8);
    const vals=[d[4]|(d[5]<<8),d[6]|(d[7]<<8),d[8]|(d[9]<<8)];
    state.buffer=d.slice(FRAME);processFrame(seq,vals);
  }
}
function processFrame(seq,vals){
  const now=performance.now();state.frames++;state.rateCount++;
  if(!state.rateStart)state.rateStart=now;
  if(now-state.rateStart>=1000){$("sampleRate").textContent=Math.round(state.rateCount*1000/(now-state.rateStart)).toLocaleString()+" fps";state.rateCount=0;state.rateStart=now}
  $("samplesTotal").textContent=state.frames.toLocaleString();$("lastPacket").textContent="Seq "+seq;
  vals.forEach((v,ch)=>{
    $("adc"+ch).textContent=v;
    const h=state.history[ch];h.push(v);if(h.length>DISPLAY_POINTS)h.shift();
    $("signal"+ch).textContent=h.length>100?"Receiving":"Starting";
    detectCandidate(ch,v,now);
    state.audioQueue[ch].push(v);if(state.audioQueue[ch].length>12000)state.audioQueue[ch].splice(0,4000);
  });
  if(!state.paused)drawAll();
  if(state.csv.length<200000)state.csv.push([seq,...vals,Math.round(now)]);
}
function detectCandidate(ch,v,now){
  // Conservative adaptive envelope/peak detector; this is not S1/S2 classification.
  const prev=state.baseline[ch];state.baseline[ch]=prev*0.995+v*0.005;
  const dev=Math.abs(v-state.baseline[ch]);state.noise[ch]=state.noise[ch]*0.98+dev*0.02;
  const threshold=Math.max(30,state.noise[ch]*3.8);
  const last=state.lastPeak[ch];
  if(dev>threshold&&now-last>300){
    state.lastPeak[ch]=now;
    const arr=state.events[ch];arr.push(now);while(arr.length&&now-arr[0]>12000)arr.shift();
    const intervals=[];for(let i=1;i<arr.length;i++){const dt=arr[i]-arr[i-1];if(dt>=273&&dt<=1714)intervals.push(dt)}
    if(intervals.length){const sorted=[...intervals].sort((a,b)=>a-b);const med=sorted[Math.floor(sorted.length/2)];const bpm=Math.round(60000/med);$("bpm"+ch).textContent=(bpm>=35&&bpm<=220)?bpm:"—"}
    $("event"+ch).textContent="Signal peak candidate · "+new Date().toLocaleTimeString();
  }
}
function drawAll(){for(let ch=0;ch<3;ch++)draw(ch)}
function draw(ch){
  const c=$("graph"+ch),ctx=c.getContext("2d"),w=c.clientWidth,h=c.clientHeight,dpr=window.devicePixelRatio||1;
  if(c.width!==Math.round(w*dpr)||c.height!==Math.round(h*dpr)){c.width=Math.round(w*dpr);c.height=Math.round(h*dpr)}
  ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
  ctx.strokeStyle="#193449";ctx.lineWidth=1;for(let y=0;y<h;y+=h/4){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke()}
  const a=state.history[ch];if(a.length<2)return;
  const min=Math.min(...a),max=Math.max(...a),span=Math.max(80,max-min),mid=(max+min)/2;
  ctx.strokeStyle="#47d7c4";ctx.lineWidth=1.6;ctx.beginPath();
  a.forEach((v,i)=>{const x=i/(DISPLAY_POINTS-1)*w,y=h/2-(v-mid)/span*h*0.85;if(i===0)ctx.moveTo(x,y);else ctx.lineTo(x,y)});ctx.stroke();
}
async function disconnect(){
  state.running=false;
  try{if(state.reader){await state.reader.cancel();state.reader.releaseLock()}}catch{}
  try{if(state.port)await state.port.close()}catch{}
  state.reader=null;state.port=null;setButtons(false);setStatus("Disconnected");$("audioBtn").textContent="Start audio";
  if(state.audio){try{await state.audio.close()}catch{}state.audio=null}
}
$("connectBtn").addEventListener("click",connect);
$("disconnectBtn").addEventListener("click",disconnect);
$("pauseBtn").addEventListener("click",()=>{state.paused=!state.paused;$("pauseBtn").textContent=state.paused?"Resume display":"Pause display";if(!state.paused)drawAll()});
$("csvBtn").addEventListener("click",()=>{
  const rows=["sequence,channel1_adc,channel2_adc,channel3_adc,client_time_ms",...state.csv.map(r=>r.join(","))];
  const blob=new Blob([rows.join("\n")],{type:"text/csv"}),url=URL.createObjectURL(blob),a=document.createElement("a");a.href=url;a.download="electroheart_"+new Date().toISOString().replace(/[:.]/g,"-")+".csv";a.click();URL.revokeObjectURL(url);
});
$("audioBtn").addEventListener("click",async()=>{
  const ch=Number($("audioChannel").value);
  if(state.audio){await state.audio.close();state.audio=null;$("audioBtn").textContent="Start audio";return}
  const AC=window.AudioContext||window.webkitAudioContext;if(!AC){setError("Web Audio is unavailable in this browser.");return}
  state.audio=new AC();await state.audio.resume();$("audioBtn").textContent="Stop audio";
  const play=()=>{
    if(!state.audio)return;
    const q=state.audioQueue[ch];if(q.length>=256){
      const n=Math.min(q.length,1024),data=q.splice(0,n),buf=state.audio.createBuffer(1,n,SAMPLE_RATE),out=buf.getChannelData(0),gain=Number($("volume").value);
      for(let i=0;i<n;i++)out[i]=((data[i]-2048)/2048)*gain*2;
      const src=state.audio.createBufferSource();src.buffer=buf;src.connect(state.audio.destination);src.start();
    }
    if(state.audio)setTimeout(play,40);
  };play();
});
$("volume").addEventListener("input",()=>{});
window.addEventListener("resize",()=>{if(!state.paused)drawAll()});
if(!window.isSecureContext && location.hostname!=="localhost")setError("This page must be served over HTTPS (GitHub Pages is HTTPS).");