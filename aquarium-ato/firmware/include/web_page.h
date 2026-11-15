#pragma once
#include <pgmspace.h>
// Single-page phone-friendly UI served at http://tank-ato.local/ (same look as the fish feeder)
static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tank Top-Off</title>
<style>
:root{--bg:#f3f6f8;--card:#fff;--ink:#14212b;--mute:#5d6b76;--line:#dbe3e8;--acc:#0a7d8c;--acc2:#e6f4f6;--warn:#b3261e;--warnbg:#fdecea;--ok:#2e7d32}
@media (prefers-color-scheme:dark){:root{--bg:#0e1519;--card:#172127;--ink:#e4ecf0;--mute:#93a3ad;--line:#26343c;--acc:#3fb5c4;--acc2:#16323a;--warn:#ff8a80;--warnbg:#3a1b19;--ok:#81c784}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:560px;margin:0 auto;padding:16px}
h1{font-size:20px;margin:4px 0 14px}h2{font-size:15px;margin:0 0 10px}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px;margin-bottom:12px}
.big{font-size:30px;font-weight:700;line-height:1.1}.mute{color:var(--mute)}.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
button{font:inherit;border:1px solid var(--line);background:var(--card);color:var(--ink);padding:9px 14px;border-radius:9px;cursor:pointer}
button.p{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}button.w{color:var(--warn)}
input,select{font:inherit;padding:7px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--ink);width:100%}
.banner{border-radius:10px;padding:10px 12px;margin-bottom:12px;background:var(--warnbg);color:var(--warn);display:none}
.msg{background:var(--acc2);border-radius:10px;padding:8px 12px;margin-bottom:12px}
table{width:100%;border-collapse:collapse}td{padding:5px 0;border-bottom:1px solid var(--line)}
details summary{cursor:pointer;font-weight:600}.grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.tanks{display:grid;grid-template-columns:1fr 1fr;gap:12px}@media (max-width:420px){.tanks{grid-template-columns:1fr}}
.tanks .card{margin:0}.pill{display:inline-block;border-radius:99px;padding:2px 9px;font-size:13px;font-weight:600;background:var(--acc2);color:var(--acc)}
.pill.bad{background:var(--warnbg);color:var(--warn)}.pill.run{background:var(--acc);color:#fff}
.sens{display:flex;justify-content:space-between;font-size:13px;margin-top:8px}.dot{display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:5px;background:var(--line)}
.dot.wet{background:var(--acc)}.dot.dry{background:var(--line);outline:1px solid var(--mute)}
.al{color:var(--warn);font-size:13px;margin-top:6px}
</style></head><body><main>
<h1>&#x1F4A7; Tank Top-Off</h1>
<div id="err" class="banner"></div>
<div id="msg" class="msg" style="display:none"></div>
<div id="latch" class="banner"></div>

<div class="tanks" id="tanks"></div>
<div style="height:12px"></div>

<div class="card">
  <div class="row" style="justify-content:space-between">
    <div><h2 style="margin:0">Reservoir</h2><div class="mute" id="resTxt">-</div></div>
    <span id="resPill" class="pill">-</span>
  </div>
</div>

<div class="card">
  <h2>History</h2>
  <table id="log"></table>
  <div class="row" style="margin-top:10px"><button onclick="api('/api/log/clear')">Clear log</button></div>
</div>

<div class="card"><details><summary>Settings</summary>
  <div class="grid2" style="margin-top:10px">
    <label>Pump rate (mL/min)<input id="mlPerMin" type="number" min="1"></label>
    <label>Fill-too-long alert (s)<input id="maxFillS" type="number" min="30"></label>
    <label>Chatter limit (edges/h)<input id="chatterEdges" type="number" min="4"></label>
    <label>Reservoir sensor<select id="hasReservoir"><option value="1">fitted</option><option value="0">not fitted</option></select></label>
  </div>
  <label style="display:block;margin-top:8px">Time zone (POSIX TZ, e.g. EST5EDT,M3.2.0,M11.1.0)<input id="tz"></label>
  <div class="row" style="margin-top:10px"><button class="p" onclick="saveSettings()">Save</button>
    <button class="w" onclick="if(confirm('Erase WiFi and reboot into the TankATO-Setup portal?'))api('/api/wifi/reset')">Reset WiFi</button></div>
  <p class="mute" id="net" style="margin-bottom:0"></p>
</details></div>
<p class="mute" style="text-align:center;font-size:13px">Monitor only: the pumps are switched by the sensors and relays, not by this page.</p>
</main>
<script>
const $=id=>document.getElementById(id);let st=null,settingsLoaded=false;
function flash(m){const e=$('msg');e.textContent=m;e.style.display=m?'block':'none';if(m)setTimeout(()=>flash(''),4000)}
async function api(p,body){
  try{const r=await fetch(p,{method:'POST',headers:{'Content-Type':'application/json'},body:body?JSON.stringify(body):''});
    const j=await r.json();flash(j.msg||'');poll()}catch(e){flash('request failed')}}
function fmtT(t){if(!t)return'(no clock)';const d=new Date(t*1000);return d.toLocaleDateString([], {month:'short',day:'numeric'})+' '+d.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'})}
function fmtS(s){return s>=60?Math.floor(s/60)+' min '+(s%60)+' s':s+' s'}
function tankCard(k){
  const bad=k.alerts.length>0;
  const pill=k.running?'<span class="pill run">filling '+fmtS(k.runS)+'</span>':(bad?'<span class="pill bad">check</span>':'<span class="pill">level OK</span>');
  const s=(lbl,dry)=>'<span><i class="dot '+(dry?'dry':'wet')+'"></i>'+lbl+': '+(dry?'dry':'water')+'</span>';
  return '<div class="card"><div class="row" style="justify-content:space-between"><h2 style="margin:0">'+k.name+'</h2>'+pill+'</div>'+
    '<div class="big" style="margin-top:8px">'+k.mlToday+'<span class="mute" style="font-size:15px"> mL today</span></div>'+
    '<div class="mute">'+k.fillsToday+' fill'+(k.fillsToday==1?'':'s')+' &middot; '+k.minutesToday.toFixed(1)+' pump min</div>'+
    '<div class="sens">'+s('High',k.highDry)+s('Fill',k.fillDry)+'</div>'+
    (bad?'<div class="al">&#9888; '+k.alerts.join(', ')+'</div>':'')+'</div>'}
function saveSettings(){api('/api/settings',{mlPerMin:+$('mlPerMin').value,maxFillS:+$('maxFillS').value,
  chatterEdges:+$('chatterEdges').value,hasReservoir:$('hasReservoir').value=='1',tz:$('tz').value})}
async function poll(){
  try{st=await (await fetch('/api/status')).json();$('err').style.display='none'}
  catch(e){$('err').textContent='Monitor offline';$('err').style.display='block';return}
  $('tanks').innerHTML=st.tanks.map(tankCard).join('');
  const r=st.reservoir;
  $('resTxt').textContent=r.fitted?(r.empty?'Refill the bucket: the pumps are running dry':'Water above the low sensor'):'No reservoir sensor fitted';
  $('resPill').className='pill'+(r.fitted&&r.empty?' bad':'');$('resPill').textContent=r.fitted?(r.empty?'EMPTY':'OK'):'n/a';
  const l=$('latch');
  if(st.latched.length){l.innerHTML='Alerts since last check: <b>'+st.latched.join(', ')+'</b> <button style="margin-left:8px" onclick="api(\'/api/ack\')">Acknowledge</button>';l.style.display='block'}
  else l.style.display='none';
  $('log').innerHTML=st.log.length?st.log.map(e=>'<tr><td class="mute">'+fmtT(e.t)+'</td><td>'+e.who+'</td><td>'+
    (e.what=='fill'?'filled '+fmtS(e.s):e.what=='alert'?'<b style="color:var(--warn)">'+e.alert+'</b>':e.what=='cleared'?'cleared: '+e.alert:'monitor started')+'</td></tr>').join(''):'<tr><td class="mute">nothing yet</td></tr>';
  if(!settingsLoaded){const s=st.settings;$('mlPerMin').value=s.mlPerMin;$('maxFillS').value=s.maxFillS;
    $('chatterEdges').value=s.chatterEdges;$('hasReservoir').value=s.hasReservoir?'1':'0';$('tz').value=s.tz;settingsLoaded=true}
  $('net').textContent='IP '+st.ip+' · WiFi '+st.rssi+' dBm · up '+Math.floor(st.uptimeS/3600)+' h';
}
poll();setInterval(poll,2500);
</script></body></html>)HTML";
