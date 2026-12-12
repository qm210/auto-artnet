#include "WebUiPage.h"

namespace auto_artnet {

const char kWebUiPage[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport"
  content="width=device-width,initial-scale=1">
<title>auto-artnet</title>
<style>
:root{--bg:#111;--card:#1a1d22;--line:#2a2e35;--txt:#ddd;--muted:#888;
  --accent:#e8962f;--ok:#4caf72;--warn:#e0b040;--bad:#e05050;--blue:#4a9eff}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);
  font:14px/1.4 system-ui,sans-serif}
header{padding:10px 16px;border-bottom:1px solid var(--line);display:flex;
  justify-content:space-between;align-items:center}
header h1{margin:0;font-size:16px}
.tabs{display:flex;border-bottom:1px solid var(--line);background:var(--card)}
.tab{padding:8px 16px;cursor:pointer;border:none;background:transparent;
  color:var(--muted);font:inherit;border-bottom:2px solid transparent}
.tab.active{color:var(--accent);border-bottom-color:var(--accent)}
.tab:hover{color:var(--txt)}
main{padding:12px;display:grid;grid-template-columns:260px 1fr;gap:12px}
.panel{background:var(--card);border:1px solid var(--line);border-radius:8px;
  padding:12px;overflow-y:auto;max-height:calc(100vh - 120px)}
.panel h2{margin:0 0 10px;font-size:15px}
.section{display:none}.section.active{display:block}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:4px 0}
button{background:#2c3036;color:var(--txt);border:1px solid var(--line);
  border-radius:6px;padding:4px 10px;cursor:pointer;font:inherit}
button.primary{background:var(--accent);color:#111;border:0}
button.active{background:var(--blue);border-color:var(--blue);color:#fff}
input,select{background:#121417;color:var(--txt);border:1px solid var(--line);
  border-radius:5px;padding:4px 6px;font:inherit}
input[type=number]{width:60px}input[type=range]{width:100%}
.swatch{width:32px;height:32px;border-radius:4px;border:1px solid var(--line)}
table{width:100%;border-collapse:collapse;font-size:12px}
td,th{text-align:left;padding:3px 4px;border-bottom:1px solid var(--line)}
th{color:var(--muted);font-weight:normal}
.badge{padding:2px 8px;border-radius:10px;font-size:12px;font-weight:600}
.badge.online{background:var(--ok)}.badge.searching{background:var(--warn)}
.badge.lost{background:var(--bad)}
.kf-timeline{position:relative;height:24px;background:#0a0b0e;
  border:1px solid var(--line);border-radius:4px;margin:8px 0;cursor:pointer;
  overflow:hidden}
.kf-timeline .kf-marker{position:absolute;top:0;width:3px;height:100%;
  background:var(--accent);cursor:move;border-radius:1px}
.kf-timeline .kf-marker .kf-label{position:absolute;top:-20px;left:0;
  font-size:10px;color:var(--muted);white-space:nowrap}
.kf-channel-slider{display:grid;grid-template-columns:36px 1fr 40px;gap:6px;
  align-items:center;margin:2px 0;font-size:12px}
.kf-channel-slider input[type=range]{width:100%}
.kf-anim-card{background:#0a0b0e;border:1px solid var(--line);border-radius:6px;
  padding:8px;margin:6px 0}
.kf-anim-card h3{margin:0 0 4px;font-size:13px}
.kf-anim-card .kf-info{font-size:11px;color:var(--muted)}
.schedule-entry{border:1px solid var(--line);border-radius:6px;padding:8px;
  margin:4px 0;background:#0a0b0e}
.library-swatch{width:40px;height:40px;border-radius:6px;border:2px solid var(--line);
  cursor:pointer;display:inline-block;margin:2px;position:relative}
.library-swatch:hover{border-color:var(--accent)}
.library-swatch .del{position:absolute;top:-6px;right:-6px;width:14px;height:14px;
  border-radius:50%;background:var(--bad);color:#fff;font-size:10px;
  display:none;align-items:center;justify-content:center;cursor:pointer}
.library-swatch:hover .del{display:flex}
.color-picker{display:inline-flex;gap:4px;align-items:center}
.color-picker input[type=color]{width:32px;height:24px;border:1px solid var(--line);
  border-radius:4px;background:none;cursor:pointer;padding:0}
#savebar{position:fixed;bottom:0;left:0;right:0;padding:10px 16px;
  background:var(--card);border-top:1px solid var(--line);display:flex;gap:8px}
.color-palette{display:flex;flex-wrap:wrap;gap:4px;margin:6px 0}
.progress{width:100%;height:4px;background:var(--line);border-radius:2px;
  overflow:hidden;margin:4px 0}
.progress .bar{height:100%;background:var(--accent);transition:width .1s}
.fadeout{animation:fadeout 2s}
@keyframes fadeout{from{opacity:1}to{opacity:0}}
</style></head><body>
<header><h1>auto-artnet</h1><span id="status" style="color:var(--muted);font-size:13px">
  connecting...</span></header>
<div class="tabs">
  <button class="tab active" data-tab="color">Color</button>
  <button class="tab" data-tab="presets">Presets</button>
  <button class="tab" data-tab="keyframe">Keyframes</button>
  <button class="tab" data-tab="animations">Animations</button>
  <button class="tab" data-tab="schedule">Schedule</button>
  <button class="tab" data-tab="settings">Settings</button>
  <button class="tab" data-tab="system">System</button>
</div>
<main>
<aside class="panel">
  <h2>Node <span class="badge searching" id="nodeBadge">-</span></h2>
  <table id="nodeInfo"><tr><td>IP</td><td id="nodeIp">-</td></tr>
  <tr><td>Universe</td><td id="nodeUni">-</td></tr>
  <tr><td>Frames</td><td id="nodeFrames">-</td></tr>
  <tr><td>Errors</td><td id="nodeErrors">-</td></tr>
  <tr><td>Latency</td><td id="nodeLat">-</td></tr></table>
  <div class="row" style="margin-top:8px">
    <button onclick="discover()">Discover</button></div>
  <h2 style="margin-top:12px">Nodes</h2>
  <div id="nodeList"><p class="muted" style="font-size:12px">Scanning...</p></div>
  <h2 style="margin-top:12px">Output</h2>
  <div class="row">
    <div class="swatch" id="outSwatch"></div>
    <span id="outLabel" style="font-size:12px">-</span></div>
  <div class="progress"><div class="bar" id="outProgress" style="width:0"></div></div>
</aside>

<section class="section active" id="sec-color">
  <h2>Color</h2>
  <div class="row">
    <div class="swatch" id="liveSwatch" style="width:60px;height:60px"></div>
    <span id="liveText" style="font-size:12px">-</span></div>
  <div id="colorSliders" style="margin:8px 0"></div>
  <div class="row">
    <button onclick="setLive([0,0,0,0,0,0])">All off</button>
    <button onclick="setLive([255,255,255,0,0,0])">Full white</button>
    <button onclick="cfg.startupColor=obj(live);save()">Save as startup</button></div>
</section>

<section class="section" id="sec-presets">
  <h2>Presets</h2>
  <p style="font-size:11px;color:var(--muted)">15 looping animations — click ▶ to play, speed adjustable.</p>
  <div id="presetList"></div>
  <h3 style="margin:12px 0 6px">Speed Control</h3>
  <div class="row">
    <label>Speed
      <input type="range" min="0.2" max="3" step="0.1" value="1" id="presetSpeed"
        oninput='$("speedVal").textContent=this.value+"x"'>
      <span id="speedVal" style="min-width:30px;display:inline-block">1x</span></label>
    <button onclick="applyPresetSpeed()">Apply to all</button></div>
</section>

<section class="section" id="sec-keyframe">
  <h2>Keyframe Editor</h2>
  <div id="kfEditor" class="kf-timeline"></div>
  <div id="kfChannels"></div>
  <div class="row" style="margin-top:8px">
    <button onclick="addKeyframe()">+ Keyframe</button>
    <button onclick="removeLastKeyframe()">- Remove last</button>
    <button onclick="previewKeyframe()">▶ Preview</button>
    <span id="kfStatus" class="muted" style="font-size:12px"></span></div>
  <h3 style="margin:10px 0 4px">Color Library</h3>
  <p style="font-size:11px;color:var(--muted)">Click a color to add it as the
    next keyframe in the current animation.</p>
  <div id="colorPalette" class="color-palette"></div>
  <div class="row">
    <button onclick="saveToLibrary()">Save current color</button>
    <input type="text" id="libColorName" placeholder="Name" style="width:80px">
    <select id="libLayout" style="width:100px"></select>
  </div>
</section>

<section class="section" id="sec-animations">
  <h2>Keyframe Animations</h2>
  <div id="animList"></div>
  <button onclick="showNewAnim()" style="margin-top:8px">+ New Animation</button>
  <div id="newAnimForm" style="display:none;margin-top:8px">
    <input id="newAnimName" placeholder="Animation name" style="width:160px">
    <label>Loop:
      <select id="animLoopMode">
        <option value="Once">Once</option>
        <option value="Loop" selected>Loop</option>
        <option value="Reverse">Reverse</option></select></label>
    <label>Speed <input id="animSpeed" type="number" min="0.1" max="5" step="0.1" value="1">x</label>
    <label>Duration <input id="animDuration" type="number" min="1" max="3600" value="30">s</label>
    <label>Default interp:
      <select id="animInterp">
        <option value="Linear">Linear</option>
        <option value="Hold">Hold</option></select></label>
    <button onclick="saveNewAnimation()">Save</button>
    <button onclick="hideNewAnim()">Cancel</button></div>
</section>

<section class="section" id="sec-schedule">
  <h2>Schedule</h2>
  <div id="schedClock" class="muted" style="font-size:12px;margin-bottom:8px"></div>
  <div id="schedule"></div>
  <button onclick="addScheduleEntry()" style="margin-top:8px">+ Add Entry</button>
</section>

<section class="section" id="sec-settings">
  <h2>Settings</h2>
  <div class="row">
    <label>Node IP <input id="setNodeIp" size="16"></label>
    <label>Universe <input id="setUni" type="number" min="0" max="32767"></label></div>
  <div class="row">
    <label>Fixture
      <select id="setPreset"><option value="">custom</option></select></label></div>
  <div class="row">
    <label>Layout <input id="setLayout" size="14"></label>
    <label>Address <input id="setAddr" type="number" min="1" max="512"></label>
    <label>Count <input id="setCount" type="number" min="1" max="512"></label></div>
  <p style="font-size:11px;color:var(--muted)">Layout: R G B A W U, D=dim 255,
    -=unused 0</p>
</section>

<section class="section" id="sec-system">
  <h2>System — A/B Firmware</h2>
  <table id="sysStatus">
    <tr><td>Active Slot</td><td id="sysActive">-</td></tr>
    <tr><td>Upload Slot</td><td id="sysUpload">-</td></tr>
    <tr><td>Boot Counter</td><td id="sysBoot">-</td></tr>
    <tr><td>Wi-Fi</td><td id="sysWifi">-</td></tr>
  </table>
  <div class="row" style="margin-top:12px">
    <button onclick="switchSlot()">Switch Active Slot</button>
    <button onclick="swapUpload()">Swap Upload Slot</button>
  </div>
  <div class="row" style="margin-top:8px">
    <button onclick="factoryReset()" style="background:var(--bad)">Factory Reset</button>
  </div>
  <p style="font-size:11px;color:var(--muted);margin-top:8px">
    Active slot runs firmware. Upload slot receives `pio run -t upload`.
    Auto-rollback triggers after 5 consecutive boot failures.
  </p>
</section>
</main>
<div id="savebar">
  <button class="primary" onclick="save()">Save Settings</button>
  <span id="saveMsg" class="muted" style="font-size:12px"></span></div>

<script>
const KEYS=['r','g','b','a','w','uv'],LABELS=['R','G','B','A','W','UV'];
const DAYS=['sun','mon','tue','wed','thu','fri','sat'];
const $=id=>document.getElementById(id);
const arr=c=>KEYS.map(k=>c[k]||0);
const obj=a=>Object.fromEntries(KEYS.map((k,i)=>[k,+a[i]]));
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function css(a){const[r,g,b,am,w,uv]=a.map(Number);
  const ch=(...v)=>Math.min(255,Math.round(v.reduce((s,x)=>s+x)));
  return`rgb(${ch(r,am,w,uv*.35)},${ch(g,am*.6,w)},${ch(b,w*.9,uv)})`}

// IndexedDB color library
const KFDB='auto-artnet-kf';
let colorLib={};
let cfg={};
let animations=[];
function openDB(){return new Promise((ok,no)=>{
  const r=indexedDB.open(KFDB,1);
  r.onupgradeneeded=e=>{const d=e.target.result;if(!d.objectStoreNames.contains('colors'))
    d.createObjectStore('colors',{keyPath:'id'})};
  r.onsuccess=e=>ok(e.target.result);r.onerror=no});}
async function loadLibrary(){
  try{const db=await openDB();return new Promise(ok=>{
    const tx=db.transaction('colors','readonly'),sr=tx.objectStore('colors').getAll();
    sr.onsuccess=()=>ok(sr.result||[]);sr.onerror=()=>ok([])})}
  catch(e){return[]}}
async function saveToDb(id,color,name){try{const db=await openDB();
  const tx=db.transaction('colors','readwrite');tx.objectStore('colors').put({id,color,name})}
  catch(e){console.error(e)}}
async function deleteFromDb(id){try{const db=await openDB();
  const tx=db.transaction('colors','readwrite');tx.objectStore('colors').delete(id)}
  catch(e){console.error(e)}}
async function saveColorToLibrary(color,name,layout){
  const id=layout+'_'+Date.now();
  await saveToDb(id,color,name||'Color '+(Date.now()%1000));
  await refreshLibrary();$('saveMsg').textContent='Saved to library'}
async function refreshLibrary(){colorLib=await loadLibrary();renderLibrary()}
async function removeFromLibrary(id){await deleteFromDb(id);await refreshLibrary()}

// Tab switching
document.querySelectorAll('.tab').forEach(t=>t.addEventListener('click',()=>{
  document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));
  document.querySelectorAll('.section').forEach(x=>x.classList.remove('active'));
  t.classList.add('active');$('sec-'+t.dataset.tab).classList.add('active')}));

async function api(method,path,body){
  const r=await fetch(path,{method,headers:{'Content-Type':'application/json'},
    body:body===undefined?undefined:JSON.stringify(body)});
  const d=await r.json().catch(()=>({}));
  if(!r.ok)throw new Error(d.error||r.statusText);return d}
const post=(path,body)=>api('POST',path,body||{}).catch(e=>showStatus(e.message));
function showStatus(t,$el=$('saveMsg')){$el.textContent=t;
  setTimeout(()=>$el.textContent='',3000)}

async function save(){readSettings();
  try{await api('PUT','/api/config',cfg);showStatus('saved')}
  catch(e){showStatus('error: '+e.message)}}

// Live color
function buildSliders(){
  $('colorSliders').innerHTML=KEYS.map((k,i)=>`
    <div class="row"><span style="width:36px">${LABELS[i]}</span>
      <input type="range" min="0" max="255" value="${live[i]}"
        oninput="live[${i}]=+this.value;$('lv${i}').textContent=this.value;
                $('liveSwatch').style.background=css(live)">
      <span id="lv${i}" style="width:40px;text-align:right;font-size:12px">${live[i]}</span></div>`).join('');
  $('liveSwatch').style.background=css(live)}
let sendTimer=null;
function slide(i,v){live[i]=+v;
  if(!sendTimer)sendTimer=setTimeout(()=>{sendTimer=null;post('/api/color',obj(live))},80)}
function setLive(a){live=a.slice();buildSliders();post('/api/color',obj(live))}

// Keyframe editor state
let kfCurrent=null; // {frames: [{time, color}], duration, interpolation, loopMode, speed}
let kfDragging=null;
let kfPreviewInterval=null;

function initKeyframeEditor(){
  // Create default animation if none
  kfCurrent={frames:[],duration:30,interpolation:'Linear',loopMode:'Loop',speed:1};
  renderKeyframeEditor()}

function addKeyframe(){
  if(!kfCurrent.frames.length)kfCurrent.frames.push({time:0,color:obj(live)});
  // Add at end of current timeline
  const lastTime=kfCurrent.frames.length?
    Math.max(...kfCurrent.frames.map(f=>f.time)):0;
  kfCurrent.frames.push({time:lastTime,color:obj(live)});
  renderKeyframeEditor()}

function removeLastKeyframe(){
  if(kfCurrent.frames.length>1)kfCurrent.frames.pop();
  renderKeyframeEditor()}

function renderKeyframeEditor(){
  const tf=$('kfEditor');tf.innerHTML='';
  kfCurrent.frames.forEach((f,i)=>{
    const pct=kfCurrent.duration?(f.time/kfCurrent.duration*100):0;
    const m=document.createElement('div');m.className='kf-marker';
    m.style.left=pct+'%';
    m.innerHTML=`<span class="kf-label">${f.time}s</span>`;
    m.addEventListener('mousedown',e=>{kfDragging={idx:i,ty:'marker'};e.preventDefault()});
    tf.appendChild(m)});
  // Render channel sliders
  $('kfChannels').innerHTML=KEYS.map((k,i)=>{
    const vals=kfCurrent.frames.map(f=>f.color[k]||0);
    const max=Math.max(...vals,1);
    const min=Math.min(...vals,0);
    return`<div class="kf-channel-slider">
      <span>${LABELS[i]}</span>
      <input type="range" min="${min}" max="${max}" value="${live[i]}"
        oninput="live[${i}]=+this.value">
      <span style="font-size:12px;text-align:right">${live[i]}</span></div>`}).join('');
  // Draw keyframe points on timeline
  kfCurrent.frames.forEach((f,i)=>{
    const pct=kfCurrent.duration?(f.time/kfCurrent.duration*100):0;
    const dot=document.createElement('div');dot.style.cssText=
      `position:absolute;top:2px;left:${pct}%;width:8px;height:8px;`+
      `border-radius:50%;background:var(--accent);cursor:pointer;z-index:2;`+
      `border:1px solid #fff`;
    dot.title=`KF ${i}: ${f.time}s`;
    dot.addEventListener('click',()=>{live=arr(f.color);buildSliders();
      $('liveSwatch').style.background=css(live)});
    tf.appendChild(dot)});
  $('kfStatus').textContent=`${kfCurrent.frames.length} frames, ${kfCurrent.duration}s`}

// Preview keyframe animation
function previewKeyframe(){
  if(kfPreviewInterval)clearInterval(kfPreviewInterval);
  const frames=kfCurrent.frames,dur=kfCurrent.duration*1000;
  if(frames.length<2)return showStatus('need 2+ frames');
  let t=0;
  kfPreviewInterval=setInterval(()=>{
    t+=50;if(t>=dur){clearInterval(kfPreviewInterval);t=0}
    // Interpolate
    const frac=t/dur;let ci=0;
    for(;ci<frames.length-2;ci++)if(frac*(frames.length-1)<=ci+1)break;
    const f0=frames[ci],f1=frames[ci+1];
    const segFrac=frac*(frames.length-1)-ci;
    const c=KEYS.map(k=>f0.color[k]+(f1.color[k]-f0.color[k])*segFrac);
    setLive(c)},50)}

// Animation management

function renderAnimations(){
  $('animList').innerHTML=animations.map((a,i)=>`
    <div class="kf-anim-card">
      <h3>${esc(a.name||'Animation '+(i+1))}
        <button onclick="playAnimation(${i})" style="float:right">▶</button>
        <button onclick="deleteAnimation(${i})" style="float:right;margin-left:4px">✕</button></h3>
      <div class="kf-info">${a.frames?.length||0} frames · ${a.duration||30}s
        · ${a.loopMode||'Loop'} · speed ${a.speed||1}x · ${a.defaultInterpolation||'Linear'}</div>
      <div class="row" style="margin-top:4px">
        <button onclick="renameAnimation(${i})">Rename</button>
        <button onclick="editAnimation(${i})">Edit</button></div></div>`).join('')
    ||'<p class="muted">No animations. Go to Keyframes tab to create one.</p>';
  // Also save to cfg
  cfg.keyframeAnimations=animations}

function showNewAnim(){$('newAnimForm').style.display='block'}
function hideNewAnim(){$('newAnimForm').style.display='none'}

async function saveNewAnimation(){
  const name=$('newAnimName').value.trim()||'Animation '+(animations.length+1);
  const loop=$('animLoopMode').value;
  const speed=parseFloat($('animSpeed').value)||1;
  const dur=parseInt($('animDuration').value)||30;
  const interp=$('animInterp').value;
  const anim={name,frames:[],defaultInterpolation:interp,loopMode:loop,
    speed,startTime:0,duration:dur};
  // Create two default keyframes
  anim.frames.push({time:0,color:obj([0,0,0,0,0,0])});
  anim.frames.push({time:dur,color:obj(live)});
  animations.push(anim);
  cfg.keyframeAnimations=animations;
  hideNewAnim();renderAnimations();
  // Auto-save
  try{await api('PUT','/api/config',cfg);showStatus('animation saved')}
  catch(e){showStatus('error: '+e.message)}}

function deleteAnimation(i){
  if(!confirm('Delete "'+animations[i].name+'"?'))return;
  animations.splice(i,1);cfg.keyframeAnimations=animations;
  renderAnimations()}

function renameAnimation(i){
  const n=prompt('Rename:',animations[i].name);
  if(n){animations[i].name=n;cfg.keyframeAnimations=animations;
    renderAnimations()}}

function editAnimation(i){
  const a=animations[i];
  // Switch to keyframe editor with this animation's data
  kfCurrent={frames:a.frames.map(f=>({...f})),duration:a.duration||30,
    interpolation:a.defaultInterpolation||'Linear',
    loopMode:a.loopMode||'Loop',speed:a.speed||1};
  renderKeyframeEditor();
  // Navigate to keyframe tab
  document.querySelectorAll('.tab').forEach(x=>x.classList.remove('active'));
  document.querySelectorAll('.section').forEach(x=>x.classList.remove('active'));
  document.querySelector('[data-tab="keyframe"]').classList.add('active');
  $('sec-keyframe').classList.add('active')}

// ── Presets ───────────────────────────────────────────────────
function renderPresets(){
  const presets=cfg.keyframeAnimations||[];
  $('presetList').innerHTML=presets.map((a,i)=>{
    const first=a.frames?.[0];
    const swatch=first?css(arr(first.color)):'#333';
    const dur=a.duration||30;
    return`<div class="kf-anim-card" style="border-left:3px solid ${swatch}">
      <div style="display:flex;gap:6px;align-items:center">
        <div class="swatch" style="width:40px;height:40px;background:${swatch};flex:none"></div>
        <div style="flex:1">
          <strong style="font-size:13px">${esc(a.name||'Preset '+(i+1))}</strong>
          <div class="kf-info">${a.frames?.length||0} frames · ${dur}s ·
            ${a.loopMode||'Loop'} · speed ${a.speed||1}x</div></div>
        <button onclick="playPreset(${i})" class="primary">▶</button>
        <button onclick="stopAnimation()">■</button></div></div>`}).join('')
    ||'<p class="muted" style="font-size:12px">No presets loaded.</p>'}

async function playPreset(i){
  const a=cfg.keyframeAnimations?.[i];
  if(!a)return showStatus('no preset at index '+i);
  const speedVal=parseFloat($('presetSpeed').value)||1;
  const anim={...a,speedMultiplier:speedVal};
  try{await post('/api/keyframe',anim);showStatus('playing: '+a.name)}
  catch(e){showStatus('error: '+e.message)}}

function applyPresetSpeed(){
  const speed=$('presetSpeed').value;
  showStatus('speed set to '+speed+'x — play a preset to apply')}

async function playAnimation(i){
  try{await post('/api/keyframe',animations[i]);showStatus('playing: '+animations[i].name)}
  catch(e){showStatus('error: '+e.message)}}

// Stop animation
async function stopAnimation(){
  try{await post('/api/stop');showStatus('animation stopped')}
  catch(e){showStatus('error: '+e.message)}}

// Schedule
let schedEntries=[];

function renderSchedule(){
  schedEntries=cfg.schedule||[];
  const fadeOpts=(cfg.fades||[]).map((f,i)=>
    `<option value="fade_${i}">${esc(f.name||'Fade '+(i+1))}</option>`).join('');
  const animOpts=(animations||[]).map((a,i)=>
    `<option value="anim_${i}">${esc(a.name||'Animation '+(i+1))}</option>`).join('');
  $('schedule').innerHTML=schedEntries.map((e,i)=>`
    <div class="schedule-entry">
      <div class="row">
        <input type="checkbox" ${e.enabled?'checked':''}
          onchange="schedEntries[${i}].enabled=this.checked;dirty()">
        <input type="time" value="${e.time}"
          onchange="schedEntries[${i}].time=this.value;dirty()">
        <select onchange="
          if(this.value.startsWith('fade_')){
            schedEntries[${i}].type='fade';
            schedEntries[${i}].fadeIndex=+this.value.split('_')[1];
            delete schedEntries[${i}].animIndex}
          else{
            schedEntries[${i}].type='keyframe';
            schedEntries[${i}].animIndex=+this.value.split('_')[1];
            delete schedEntries[${i}].fadeIndex}
          dirty()">
          <optgroup label="Fades">${fadeOpts}</optgroup>
          <optgroup label="Animations">${animOpts}</optgroup>
        </select>
        <button onclick="schedEntries.splice(${i},1);renderSchedule();dirty()">✕</button></div>
      <div class="row" style="font-size:11px;color:var(--muted)">
        ${DAYS.map(d=>`<label><input type="checkbox" ${
          (e.days||[]).includes(d)?'checked':''}
          onchange="toggleDay(${i},'${d}',this.checked)">${d[0].toUpperCase()}</label>`).join(' ')}</div></div>`).join('')
    ||'<p class="muted" style="font-size:12px">No scheduled entries.</p>'}

function toggleDay(i,d,on){
  const days=[...(schedEntries[i].days||[])];
  const idx=days.indexOf(d);on?idx<0&&days.push(d):idx>=0&&days.splice(idx,1);
  schedEntries[i].days=days;dirty()}

function addScheduleEntry(){
  if(!(cfg.fades?.length||animations.length))return showStatus('add fades or animations first');
  const isAnim=confirm('Schedule as animation? (Cancel for fade)')&&animations.length;
  schedEntries.push({enabled:true,time:'07:00',type:isAnim?'keyframe':'fade',
    days:DAYS.slice(),fadeIndex:isAnim?0:(cfg.fades?.length||1)-1,
    animIndex:isAnim?0:-1});
  renderSchedule()}

// Color library rendering
function renderLibrary(){
  const layout=$('libLayout').value||'default';
  const colors=colorLib.filter(c=>(c.layout||'default')===layout);
  $('colorPalette').innerHTML=colors.map(c=>
    `<div class="library-swatch" title="${esc(c.name||'Color')}"
      onclick="addColorToKeyframe('${c.id}')"
      style="background:${css(c.color)}">
      <div class="del" onclick="event.stopPropagation();removeFromLibrary('${c.id}')">×</div></div>`).join('')
    ||'<p class="muted" style="font-size:11px">No colors saved.</p>'}

async function addColorToKeyframe(id){
  const c=colorLib.find(x=>x.id===id);
  if(!c)return;
  if(!kfCurrent.frames.length)kfCurrent.frames.push({time:0,color:obj([0,0,0,0,0,0])});
  const lastTime=kfCurrent.frames.length?Math.max(...kfCurrent.frames.map(f=>f.time)):0;
  kfCurrent.frames.push({time:lastTime,color:obj(c.color)});
  live=obj(c.color);buildSliders();
  renderKeyframeEditor();showStatus('color added as keyframe')}

// Settings
function readSettings(){
  cfg.node={ip:$('setNodeIp').value.trim(),universe:+$('setUni').value||0};
  cfg.fixture={layout:$('setLayout').value.trim().toUpperCase(),
    address:+$('setAddr').value||1,count:+$('setCount').value||1}}

function populatePresets(presets){
  const sel=$('setPreset');sel.innerHTML='<option value="">custom</option>'+
    presets.map(p=>`<option value="${p.layout}">${esc(p.name)}</option>`).join('')}

function populateLayouts(){
  const sel=$('libLayout');sel.innerHTML=['default','RGB','RGBA','RGBW','RGBAW','RGBAWUV',
    'RGRGRGRG','BRGABRGA','RGBARGBA','RGBWRGBW'].map(l=>
    `<option value="${l}">${l}</option>`).join('')}

// Node info
async function discover(){$('saveMsg').textContent='Discovering...';
  try{await post('/api/discover');showStatus('ArtPoll sent')}
  catch(e){showStatus('error: '+e.message)}}

function fmtDur(s){const h=Math.floor(s/3600),m=Math.floor(s/60)%60;
  return h?`${h}h ${m}m`:`${m}m ${s%60}s`}

let lastState=null;
async function refresh(){
  let s;try{s=await api('GET','/api/state')}
  catch(e){$('status').textContent='unreachable';return}
  const h=s.host;
  $('status').textContent=`${h.platform} ${h.hostname} ${h.ip}`+
    (h.rssi!==undefined?` Wi-Fi ${h.rssi}dBm`:'');
  const l=s.link;
  $('nodeBadge').textContent=l.state;$('nodeBadge').className='badge '+l.state;
  $('nodeIp').textContent=l.target;$('nodeUni').textContent=l.universe;
  $('nodeFrames').textContent=l.framesSent;$('nodeErrors').textContent=l.sendErrors;
  const now=Date.now();
  if(s.nodes?.length){
    $('nodeLat').textContent=fmtDur(Math.max(...s.nodes.map(n=>
      now-n.ageMs))/1000);
    $('nodeList').innerHTML=s.nodes.map(n=>
      `<div class="row" style="margin:4px 0"><span style="font-size:12px">${n.ip} ${n.shortName}</span>
      <button onclick="useNode('${n.ip}')" style="font-size:11px">Use</button></div>`).join('')
  }else{$('nodeList').innerHTML='<p class="muted" style="font-size:11px">No nodes</p>'}
  const o=s.output,c=arr(o.color);
  $('outSwatch').style.background=css(c);
  $('outLabel').textContent=(o.fade?o.fade.name:'static')+
    (o.fade?` ${fmtDur(o.fade.remainingS)}`:'');
  $('outProgress').style.width=(o.progress||0)+'%';
  // Check if animation running
  if(o.keyframe?.playing||o.keyframe?.done){
    $('outLabel').textContent='KF: '+(o.keyframe.name||'playing')+' '+fmtDur(o.keyframe.elapsedS)}
  const cl=s.clock;
  $('schedClock').textContent=cl.synced?
    `Time ${cl.time} (${DAYS[cl.weekday]})`+
    (s.nextRun?` · next in ${fmtDur(s.nextRun.inSeconds)}`:''):
    'Clock not synced';
  if(cfg){
    if(!cfg.keyframeAnimations)cfg.keyframeAnimations=[];
    populatePresets(s.fixturePresets||[]);
    $('setNodeIp').value=cfg.node.ip;$('setUni').value=cfg.node.universe;
    $('setLayout').value=cfg.fixture.layout;
    $('setAddr').value=cfg.fixture.address;$('setCount').value=cfg.fixture.count}
  lastState=s;return s}

async function useNode(ip){
  cfg.node.ip=ip;try{await api('PUT','/api/config',cfg);
    showStatus('switched to '+ip)}catch(e){showStatus('error: '+e.message)}}

// Initialization
async function init(){
  cfg=await api('GET','/api/config');
  if(!cfg.keyframeAnimations)cfg.keyframeAnimations=[];
  animations=cfg.keyframeAnimations;
  const s=await refresh();
  if(s)live=arr(s.output.color);
  buildSliders();renderSchedule();renderAnimations();renderPresets();
  populateLayouts();await refreshLibrary();
  initKeyframeEditor();
  refreshSystem();setInterval(refresh,2000);setInterval(refreshSystem,10000)}

init().catch(e=>showStatus(e.message));
// System tab functions
async function refreshSystem(){
  try{const s=await api('GET','/api/system/status');
    $('sysActive').textContent='Slot '+s.activeSlot;
    $('sysUpload').textContent='Slot '+s.uploadSlot;
    $('sysBoot').textContent=s.bootCounter;
    $('sysWifi').textContent=s.wifiConnected?'Connected':'Disconnected';
  }catch(e){console.error('System status failed',e)}}

async function switchSlot(){
  if(!confirm('Switch active slot and reboot? The other slot will boot.'))return;
  $('saveMsg').textContent='Switching slot...';
  try{await post('/api/system/switch',{});showStatus('Slot switched')}
  catch(e){showStatus('error: '+e.message)}}

async function swapUpload(){
  if(!confirm('Swap active/upload slots and reboot?'))return;
  $('saveMsg').textContent='Swapping slots...';
  try{await post('/api/system/swap-upload',{});showStatus('Slots swapped')}
  catch(e){showStatus('error: '+e.message)}}

async function factoryReset(){
  if(!confirm('CLEAR ALL SETTINGS? This cannot be undone.'))return;
  $('saveMsg').textContent='Factory resetting...';
  try{await post('/api/system/factory-reset',{});showStatus('Reset')}
  catch(e){showStatus('error: '+e.message)}}

</script></body></html>)HTML";

const std::size_t kWebUiPageLength = sizeof kWebUiPage - 1;

} // namespace auto_artnet
