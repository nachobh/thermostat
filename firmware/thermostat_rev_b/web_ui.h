#pragma once

#include <pgmspace.h>

// Interfaz completa en flash: no requiere SPIFFS, CDN ni servidor adicional.
const char THERMOSTAT_WEB_UI[] PROGMEM = R"THERMOSTAT(<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#10262a">
<title>Termostato · Control</title>
<style>
:root{color-scheme:dark;--bg:#0b171a;--panel:#15292d;--panel2:#1c3438;--line:#345056;--text:#f3f5ef;--muted:#acc3c2;--mint:#9be7c9;--mintdark:#102e29;--amber:#f3c879;--red:#f4a39e}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(circle at 80% -10%,#285050 0,transparent 42%),var(--bg);color:var(--text);font:16px/1.45 system-ui,-apple-system,Segoe UI,sans-serif}button,input{font:inherit}button{cursor:pointer}button:disabled{cursor:not-allowed;opacity:.45}button:focus-visible,input:focus-visible{outline:3px solid var(--amber);outline-offset:3px}.wrap{width:min(1060px,100%);margin:auto;padding:28px clamp(16px,4vw,40px) 48px}.top{display:flex;align-items:center;justify-content:space-between;gap:16px;margin-bottom:26px}.eyebrow{margin:0;color:var(--mint);font-size:.74rem;font-weight:800;letter-spacing:.18em;text-transform:uppercase}.top h1{margin:2px 0 0;font-size:clamp(1.7rem,4vw,2.45rem);letter-spacing:-.045em}.linkstate{display:flex;align-items:center;gap:9px;color:var(--muted);font-size:.85rem;text-align:right}.dot{width:9px;height:9px;border-radius:50%;background:var(--amber);box-shadow:0 0 0 5px #f3c87922}.dot.ok{background:var(--mint);box-shadow:0 0 0 5px #9be7c922}.dot.bad{background:var(--red);box-shadow:0 0 0 5px #f4a39e22}.grid{display:grid;grid-template-columns:minmax(0,1.15fr) minmax(300px,.85fr);gap:18px}.card{border:1px solid var(--line);background:linear-gradient(155deg,#1d373a,var(--panel) 60%);border-radius:24px;padding:clamp(20px,3vw,30px);box-shadow:0 20px 50px #0002}.hero{min-height:326px;display:flex;flex-direction:column;justify-content:space-between}.label{margin:0;color:var(--muted);font-size:.8rem;font-weight:750;letter-spacing:.11em;text-transform:uppercase}.reading{display:flex;align-items:flex-start;margin:10px 0 4px;font-size:clamp(5rem,13vw,8.6rem);font-weight:550;line-height:1;letter-spacing:-.09em;font-variant-numeric:tabular-nums}.reading .unit{margin:.16em 0 0 .12em;color:var(--mint);font-size:.28em;letter-spacing:0}.reading .missing{font-size:.55em;letter-spacing:-.04em}.herofoot{display:flex;gap:16px;justify-content:space-between;align-items:end;flex-wrap:wrap}.secondary{font-size:1.15rem;font-weight:700}.sub{color:var(--muted);font-size:.84rem}.topright{text-align:right}.setpoint{display:flex;flex-direction:column;justify-content:space-between}.setvalue{margin:17px 0 14px;font-size:clamp(3.2rem,7vw,5rem);font-weight:650;letter-spacing:-.07em;font-variant-numeric:tabular-nums}.setvalue small{font-size:.36em;color:var(--muted);letter-spacing:0}.stepper{display:grid;grid-template-columns:64px 1fr 64px;gap:10px}.stepper button,.setform button{border:1px solid var(--line);background:var(--panel2);color:var(--text);border-radius:15px;min-height:58px;font-size:1.8rem}.stepper button:hover,.setform button:hover{background:#2a4c4d}.stepper span{display:grid;place-items:center;color:var(--muted);font-size:.9rem;text-align:center}.setform{display:flex;gap:10px;margin-top:19px}.setform input{min-width:0;flex:1;border:1px solid var(--line);border-radius:13px;background:#0e2226;color:var(--text);padding:12px 14px}.setform button{min-height:48px;padding:0 18px;font-size:.9rem;font-weight:750}.section{grid-column:1/-1}.sectionhead{display:flex;align-items:end;justify-content:space-between;gap:16px;margin:14px 0 12px}.sectionhead h2{margin:0;font-size:1.23rem}.sectionhead p{margin:0;color:var(--muted);font-size:.82rem}.modes{display:grid;grid-template-columns:repeat(4,1fr);gap:10px}.mode{min-height:100px;padding:15px;border:1px solid var(--line);border-radius:18px;background:var(--panel);color:var(--text);text-align:left;transition:background .15s,border-color .15s}.mode:hover{background:var(--panel2)}.mode.active{border-color:var(--mint);background:var(--mintdark)}.mode .icon{display:block;margin-bottom:10px;color:var(--mint);font-size:1.45rem;line-height:1}.mode b{font-size:.98rem}.lower{display:grid;grid-template-columns:1fr 1fr;gap:18px;margin-top:18px}.controlrow,.outputrow{display:flex;justify-content:space-between;align-items:center;gap:14px}.controlrow+.controlrow,.outputrow+.outputrow{border-top:1px solid var(--line);padding-top:15px;margin-top:15px}.controlrow h3,.outputrow h3{margin:0;font-size:1rem}.controlrow p,.outputrow p{margin:2px 0 0;color:var(--muted);font-size:.8rem}.pill{border:1px solid var(--line);background:var(--panel2);border-radius:999px;color:var(--text);padding:10px 17px;font-size:.86rem;font-weight:700;white-space:nowrap}.pill.active{border-color:var(--mint);background:var(--mintdark);color:var(--mint)}.pill.danger{border-color:#b97571;color:var(--red)}.indicator{font-size:.8rem;font-weight:800;letter-spacing:.05em;color:var(--muted);text-transform:uppercase}.indicator.on{color:var(--mint)}.notice{border:1px solid #84643a;background:#40341f;color:#ffe1a5;border-radius:14px;padding:12px 15px;margin:0 0 18px}.notice[hidden]{display:none}.toast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%);width:min(500px,calc(100% - 32px));padding:13px 17px;border-radius:14px;background:#e8f5ea;color:#173229;box-shadow:0 10px 35px #0007;font-weight:650;z-index:4}.toast.error{background:#fbe1dd;color:#572821}.toast[hidden]{display:none}dialog{border:1px solid var(--line);border-radius:22px;background:#193034;color:var(--text);padding:26px;width:min(420px,calc(100% - 32px));box-shadow:0 25px 80px #0009}dialog::backdrop{background:#061012c9}dialog h2{margin:0 0 8px}dialog p{color:var(--muted);margin:0 0 22px}.dialogactions{display:flex;justify-content:flex-end;gap:10px}.dialogactions button{border:1px solid var(--line);border-radius:12px;padding:10px 15px;background:var(--panel2);color:var(--text)}.dialogactions .accept{background:var(--mint);border-color:var(--mint);color:#102e29;font-weight:800}.foot{margin:20px 0 0;color:var(--muted);font-size:.78rem}
.settingsform{display:grid;gap:12px;margin-top:12px}.settingsform label{display:grid;gap:5px;color:var(--muted);font-size:.9rem}.settingsform input,.settingsform select{width:100%;border:1px solid var(--line);border-radius:12px;background:#0e2226;color:var(--text);padding:9px 12px;font:inherit}.settingsactions{display:flex;gap:8px;flex-wrap:wrap}.settingsform .sub{margin:0}[hidden]{display:none!important}
@media(max-width:730px){.grid,.lower{grid-template-columns:1fr}.section{grid-column:1}.modes{grid-template-columns:repeat(2,1fr)}.hero{min-height:260px}.reading{font-size:clamp(5rem,21vw,7rem)}.top{align-items:flex-start}.sectionhead{align-items:flex-start;flex-direction:column;gap:3px}}
@media(prefers-reduced-motion:reduce){*{scroll-behavior:auto!important;transition:none!important}}
</style>
</head>
<body>
<main class="wrap">
  <header class="top"><div><p class="eyebrow">Control local</p><h1>Climatización</h1></div><div class="linkstate"><span id="dot" class="dot" aria-hidden="true"></span><span id="connection">Conectando…</span></div></header>
  <p id="notice" class="notice" role="status" hidden></p>
  <div class="grid">
    <section class="card hero" aria-label="Ambiente"><div><p class="label">Temperatura ambiente</p><div class="reading"><span id="room">—</span><span class="unit">°C</span></div></div><div class="herofoot"><div><div id="humidity" class="secondary">— %</div><div class="sub">Humedad relativa</div></div><div class="topright"><div id="clock" class="secondary">—</div><div class="sub">Hora local</div></div></div></section>
    <section class="card setpoint" aria-label="Consigna"><div><p class="label">Temperatura deseada</p><div class="setvalue"><span id="setpoint">—</span> <small>°C</small></div><div class="stepper"><button id="minus" type="button" aria-label="Bajar consigna medio grado">−</button><span>Pasos de 0,5 °C</span><button id="plus" type="button" aria-label="Subir consigna medio grado">+</button></div></div><form id="setform" class="setform"><input id="setinput" type="number" min="15" max="30" step="0.5" inputmode="decimal" aria-label="Consigna entre 15 y 30 grados" placeholder="15–30 °C" required><button type="submit">Fijar</button></form></section>
    <section class="section" aria-label="Modo"><div class="sectionhead"><h2>Modo de funcionamiento</h2><p>Las órdenes térmicas respetan la espera de protección</p></div><div class="modes"><button class="mode" data-mode="auto" type="button"><span class="icon">◎</span><b>Automático</b></button><button type="button" class="mode" data-mode="auto_heat"><b>AUTO calor</b></button><button type="button" class="mode" data-mode="auto_cool"><b>AUTO frío</b></button><button class="mode" data-mode="heat" type="button"><span class="icon">☀</span><b>Calor</b></button><button class="mode" data-mode="cool" type="button"><span class="icon">❄</span><b>Frío</b></button><button class="mode" data-mode="fan" type="button"><span class="icon">✳</span><b>Solo ventilación</b></button></div></section>
  </div>
  <div class="lower"><section class="card" aria-label="Controles"><div class="sectionhead"><h2>Controles</h2></div><div class="controlrow"><div><h3>Termostato</h3><p id="powerdetail">Estado del sistema</p></div><button id="power" class="pill" type="button">—</button></div><div class="controlrow"><div><h3>Ventilador manual</h3><p id="fandetail">Independiente del modo</p></div><button id="fan" class="pill" type="button">—</button></div></section><section class="card" aria-label="Salidas"><div class="sectionhead"><h2>Estado de salidas</h2></div><div class="outputrow"><div><h3>Compresor</h3><p>Borne 4</p></div><span id="outcool" class="indicator">—</span></div><div class="outputrow"><div><h3>Calefacción</h3><p>Borne 1</p></div><span id="outheat" class="indicator">—</span></div><div class="outputrow"><div><h3>Ventilador</h3><p>Circulación</p></div><span id="outfan" class="indicator">—</span></div></section></div>
  <div class="lower">
    <section class="card" aria-label="Ajustes">
      <div class="sectionhead"><h2>Ajustes</h2></div>
      <form id="settingsform" class="settingsform">
        <label>Espera de protección (min)<input id="protection" type="number" min="5" max="30" step="1" required></label>
        <label>Margen de temperatura en AUTO (± °C)<input id="margin" type="number" min="0.1" max="3" step="0.1" required></label>
        <div class="settingsactions"><button id="savesettings" class="pill" type="submit" disabled>Guardar ajustes</button></div>
      </form>
    </section>
    <section class="card" aria-label="Pantalla DWIN">
      <div class="sectionhead"><h2>Pantalla DWIN</h2></div>
      <p id="displaystatus" class="sub">—</p>
      <div class="settingsactions">
        <button id="showclock" class="pill" type="button">Mostrar reloj</button>
        <button id="hideclock" class="pill" type="button">Ocultar reloj</button>
        <button id="screenoff" class="pill" type="button">Apagar pantalla</button>
        <button id="screenon" class="pill" type="button">Encender pantalla</button>
      </div>
      <form id="displayform" class="settingsform">
        <label>Retraso para mostrar el reloj (min; 0 = nunca)<input id="clockdelay" type="number" min="0" max="1440" step="1" required></label>
        <label>Retraso para apagar la retroiluminación (min; 0 = nunca)<input id="screenoffdelay" type="number" min="0" max="1440" step="1" required></label>
        <div class="settingsactions"><button id="savedisplay" class="pill" type="submit" disabled>Guardar tiempos</button></div>
      </form>
      <p class="sub">El primer toque después de apagar la retroiluminación solo la despierta. El siguiente toque vuelve a la pantalla principal.</p>
    </section>
    <section class="card">
      <h2>Calibración de temperatura</h2>
      <p id="rawroom">—</p>
      <form id="calibrationform" class="settingsform">
        <label>Corrección (°C)<input id="tempoffset" type="number" step="0.1" min="-5" max="5" required></label>
        <button id="savecalibration" class="pill" type="submit">Guardar corrección</button>
      </form>
    </section>
    <section id="timersection" class="card" aria-label="Temporizador">
      <div class="sectionhead"><h2>Temporizador</h2></div>
      <div id="timerstatus" class="secondary">—</div>
      <ul id="tasklist"></ul>
      <form id="timerform" class="settingsform">
        <label>Acción<select id="timeraction"><option value="off">Apagar</option><option value="on">Encender</option></select></label>
        <label>Dentro de (min)<input id="timerminutes" type="number" min="1" max="1440" step="1" value="30" required></label>
        <div class="settingsactions"><button id="starttimer" class="pill" type="submit" disabled>Programar</button><button id="stoptimer" class="pill" type="button" hidden>Cancelar todas las tareas</button></div>
        <p class="sub">Hasta ocho tareas puntuales. Se borran al reiniciar.</p>
      </form>
      <h3>Horario semanal</h3>
      <p id="weeklyclock" class="sub"></p>
      <form id="weeklyform" class="settingsform">
        <label>Día<select id="weekday"></select></label>
        <label>Hora<select id="weekhour"></select></label>
        <label>Acción<select id="weekaction"><option value="0">Sin acción</option><option value="1">Apagar</option><option value="2">Encender</option></select></label>
        <button class="pill" type="submit">Guardar hora</button>
      </form>
      <ul id="weeklylist"></ul>
    </section>
  </div>
  <p class="foot">Interfaz servida directamente por el termostato. Los cambios se actualizan automáticamente.</p>
</main>
<button id="forcestart" class="pill" type="button" hidden>Adelantar arranque</button>
<div id="toast" class="toast" role="status" hidden></div>
<dialog id="confirm"><h2>Confirmar activación</h2><p id="confirmtext"></p><div class="dialogactions"><button id="cancel" type="button">Cancelar</button><button id="accept" class="accept" type="button">Activar</button></div></dialog>
<script>
(()=>{'use strict';
const $=id=>document.getElementById(id),state={data:null,busy:false,timer:0,pending:null,settingsDirty:false,displaySettingsDirty:false};
const modeNames={auto:'Automático',auto_heat:'AUTO calor',auto_cool:'AUTO frío',heat:'Calor',cool:'Frío',fan:'Solo ventilación'};
function toast(message,error=false){const el=$('toast');el.textContent=message;el.classList.toggle('error',error);el.hidden=false;clearTimeout(state.timer);state.timer=setTimeout(()=>el.hidden=true,4500)}
function clockText(value){if(!value)return 'Sin sincronizar';const match=value.match(/(\d\d:\d\d):\d\d$/);return match?match[1]:value}
function indicator(id,on){const el=$(id);el.textContent=on?'Activo':'Apagado';el.classList.toggle('on',!!on)}
function renderSettings(s){
  if(!state.calibrationDirty)$('tempoffset').value=(s.temperature_offset_tenths/10).toFixed(1);
  $('rawroom').textContent=s.raw_room_temp==null?'Sensor sin lectura':'Promedio antes de corregir: '+s.raw_room_temp.toFixed(1)+' °C';
  $('savecalibration').disabled=state.busy;
  if(!state.settingsDirty){
    $('protection').value=s.protection_minutes;
    $('margin').value=(s.margin_tenths/10).toFixed(1);
  }
  $('savesettings').disabled=state.busy;
  if(!state.displaySettingsDirty){$('clockdelay').value=s.clock_delay_minutes;$('screenoffdelay').value=s.screen_off_minutes}
  $('savedisplay').disabled=state.busy;
  $('displaystatus').textContent=s.display_asleep?'Retroiluminación apagada (estado solicitado)':'Retroiluminación encendida (estado solicitado)';
  $('showclock').disabled=state.busy;$('hideclock').disabled=state.busy;$('screenoff').disabled=state.busy;$('screenon').disabled=state.busy;
  $('timersection').hidden=!s.timer_supported;
  const running=s.timer_action==='on'||s.timer_action==='off';
  const minutes=Math.floor(s.timer_seconds/60);
  const seconds=String(s.timer_seconds%60).padStart(2,'0');
  $('timerstatus').textContent=running?(s.timer_action==='on'?'Encenderá':'Apagará')+' en '+minutes+':'+seconds:'Sin temporizador';
  $('starttimer').disabled=state.busy||!s.timer_supported;
  $('stoptimer').hidden=!running;
  $('stoptimer').disabled=state.busy;
}
function render(s){state.data=s;$('forcestart').hidden=!s.can_force_start;$('forcestart').disabled=state.busy;renderSettings(s);$('dot').className='dot ok';$('connection').textContent='Conectado';$('room').textContent=s.sensor_ok&&s.room_temp!==null?s.room_temp.toFixed(1):'—';$('room').classList.toggle('missing',!s.sensor_ok);$('humidity').textContent=s.sensor_ok&&s.humidity!==null?s.humidity.toFixed(1)+' %':'— %';$('clock').textContent=clockText(s.clock);$('setpoint').textContent=s.setpoint.toFixed(1);$('power').textContent=s.power_on?'Apagar':'Encender';$('power').classList.toggle('danger',s.power_on);$('powerdetail').textContent=s.power_on?'Control activo':'Salidas desactivadas';$('fan').textContent=s.fan_forced?'Desactivar':'Activar';$('fan').classList.toggle('active',s.fan_forced);$('fandetail').textContent=s.fan_forced?'Ventilación solicitada':'Control automático';indicator('outcool',s.outputs.compressor);indicator('outheat',s.outputs.heating);indicator('outfan',s.outputs.fan);document.querySelectorAll('[data-mode]').forEach(el=>{el.classList.toggle('active',el.dataset.mode===s.mode);el.disabled=state.busy||!s.power_on});$('fan').disabled=state.busy||!s.power_on;$('power').disabled=state.busy;$('minus').disabled=state.busy||s.setpoint<=15;$('plus').disabled=state.busy||s.setpoint>=30;$('setinput').disabled=state.busy;const note=$('notice');let msg='';if(!s.sensor_ok)msg='Sensor sin lectura reciente. Las activaciones térmicas están bloqueadas.';else if(!s.power_on)msg='Termostato apagado. Las salidas permanecen desactivadas.';else if(s.wait_seconds>0&&!s.outputs.heating&&!s.outputs.compressor)msg='Espera de protección: '+Math.ceil(s.wait_seconds/60)+' min aprox.';note.textContent=msg;note.hidden=!msg}
async function refresh(){try{const res=await fetch('/api/status',{cache:'no-store'});if(!res.ok)throw Error('Estado no disponible');render(await res.json());if(state.data.timer_supported)await refreshSchedule()}catch(e){$('dot').className='dot bad';$('connection').textContent='Sin conexión';toast('No se puede conectar con el termostato',true)}}
async function command(path,success,method='GET'){if(state.busy)return;state.busy=true;if(state.data)render(state.data);try{const options={method,cache:'no-store'};if(method==='POST'){const parts=path.split('?');path=parts[0];options.headers={'Content-Type':'application/x-www-form-urlencoded'};options.body=parts[1]||''}const res=await fetch(path,options);const message=await res.text();if(!res.ok)throw Error(message||'Orden rechazada');await refresh();toast(success||message);return true}catch(e){toast(e.message||'No se pudo aplicar la orden',true);await refresh()}finally{state.busy=false;if(state.data)render(state.data)}}
function confirmAction(text,run){const d=$('confirm');state.pending=run;$('confirmtext').textContent=text;if(typeof d.showModal==='function')d.showModal();else if(window.confirm(text))run()}
$('cancel').onclick=()=>{$('confirm').close();state.pending=null};$('accept').onclick=()=>{const run=state.pending;$('confirm').close();state.pending=null;if(run)run()};
$('forcestart').onclick=()=>confirmAction('¿Saltar el tiempo adicional de espera? Se mantienen cinco minutos mínimos y debe haber demanda.',()=>command('/api/force-start?confirm=true','Arranque confirmado','POST'));
$('power').onclick=()=>{if(state.data)command('/power?on='+(!state.data.power_on),state.data.power_on?'Termostato apagado':'Termostato encendido')};
$('minus').onclick=()=>{if(state.data)command('/temp?temp='+(state.data.setpoint-.5),'Consigna actualizada')};$('plus').onclick=()=>{if(state.data)command('/temp?temp='+(state.data.setpoint+.5),'Consigna actualizada')};
$('setform').onsubmit=e=>{e.preventDefault();const n=Number($('setinput').value);if(!Number.isFinite(n)||n<15||n>30||Math.round(n*2)!==n*2){toast('Elige entre 15 y 30 °C en pasos de 0,5 °C',true);return}command('/temp?temp='+n,'Consigna actualizada');$('setinput').value=''};
document.querySelectorAll('[data-mode]').forEach(el=>el.onclick=()=>{const m=el.dataset.mode;if(m.startsWith('auto'))return command('/api/mode?mode='+m,modeNames[m],'POST');if(state.data&&state.data.mode===m)return;confirmAction('¿Activar '+modeNames[m].toLowerCase()+'? El equipo respetará la espera de protección.',()=>command('/api/mode?mode='+m+'&confirm=true',modeNames[m]+' solicitado','POST'))});
$('fan').onclick=()=>{if(!state.data)return;if(state.data.fan_forced)command('/fan?fan=auto','Ventilador en automático');else confirmAction('¿Activar el ventilador manual?',()=>command('/fan?fan=true&confirm=true','Ventilador solicitado'))};
$('calibrationform').oninput=()=>{state.calibrationDirty=true};
$('calibrationform').onsubmit=async e=>{
  e.preventDefault();
  const offset=Math.round(Number($('tempoffset').value)*10);
  if(await command('/api/calibration?offset_tenths='+offset,'Corrección guardada','POST')){
    state.calibrationDirty=false;
    await refresh();
  }
};
$('settingsform').oninput=()=>{state.settingsDirty=true};
$('settingsform').onsubmit=async e=>{
  e.preventDefault();
  const minutes=$('protection').value;
  const margin=Math.round(Number($('margin').value)*10);
  if(await command('/api/settings?protection_minutes='+minutes+'&margin_tenths='+margin,'Ajustes guardados','POST')){
    state.settingsDirty=false;
    if(state.data)renderSettings(state.data);
  }
};
$('displayform').oninput=()=>{state.displaySettingsDirty=true};
$('displayform').onsubmit=async e=>{
  e.preventDefault();
  const clock=$('clockdelay').value,off=$('screenoffdelay').value;
  if(off!=='0'&&clock!=='0'&&Number(off)<=Number(clock)){toast('El apagado debe ser posterior al cambio al reloj',true);return}
  if(await command('/api/display/settings?clock_delay_minutes='+clock+'&screen_off_minutes='+off,'Tiempos de pantalla guardados','POST')){
    state.displaySettingsDirty=false;
    if(state.data)renderSettings(state.data);
  }
};
$('showclock').onclick=()=>command('/api/display?action=clock','Orden de mostrar reloj enviada','POST');
$('hideclock').onclick=()=>command('/api/display?action=home','Orden de ocultar reloj enviada','POST');
$('screenoff').onclick=()=>command('/api/display?action=off','Orden de apagar retroiluminación enviada','POST');
$('screenon').onclick=()=>command('/api/display?action=on','Orden de encender pantalla enviada','POST');
$('timerform').onsubmit=e=>{
  e.preventDefault();
  const action=$('timeraction').value,minutes=$('timerminutes').value;
  const run=()=>command('/api/timer?action='+action+'&minutes='+minutes,'Temporizador programado','POST');
  if(action==='on')confirmAction('¿Programar el encendido dentro de '+minutes+' min?',run);
  else run();
};
$('stoptimer').onclick=()=>command('/api/timer?action=cancel','Temporizador cancelado','POST');
const weekdays=['Domingo','Lunes','Martes','Miércoles','Jueves','Viernes','Sábado'];
for(const [i,name] of weekdays.entries())$('weekday').add(new Option(name,i));
for(let i=0;i<24;i++)$('weekhour').add(new Option(String(i).padStart(2,'0')+':00',i));
function addTask(list,label,verb,remove){
  const item=document.createElement('li'),button=document.createElement('button');
  button.type='button';
  button.textContent=verb;
  button.onclick=remove;
  item.append(label+' ',button);
  $(list).append(item);
}
async function refreshSchedule(){
  const res=await fetch('/api/schedule',{cache:'no-store'});
  if(!res.ok)return;
  const data=await res.json();
  $('weeklyclock').textContent=data.clock_valid?'Los cambios se aplican al llegar la hora.':'Horario en espera de una hora válida.';
  $('tasklist').replaceChildren();
  $('weeklylist').replaceChildren();
  for(const task of data.timers.sort((a,b)=>a.seconds-b.seconds||a.id-b.id)){
    const remaining=Math.floor(task.seconds/60)+':'+String(task.seconds%60).padStart(2,'0');
    addTask('tasklist',(task.action==='on'?'Encender':'Apagar')+' en '+remaining,'Cancelar',
      ()=>command('/api/timer?action=cancel&id='+task.id,'Tarea cancelada','POST'));
  }
  for(const day of [1,2,3,4,5,6,0]){
    data.weekly[day].forEach((action,hour)=>{
      if(!action)return;
      addTask('weeklylist',weekdays[day]+' '+String(hour).padStart(2,'0')+':00 · '+(action===1?'Apagar':'Encender'),'Quitar',
        ()=>command('/api/schedule?day='+day+'&hour='+hour+'&action=0','Hora borrada','POST'));
    });
  }
}
$('weeklyform').onsubmit=e=>{
  e.preventDefault();
  const run=()=>command('/api/schedule?day='+$('weekday').value+'&hour='+$('weekhour').value+'&action='+$('weekaction').value,'Horario guardado','POST');
  if($('weekaction').value==='2')confirmAction('¿Programar el encendido semanal?',run);
  else run();
};
refresh();setInterval(()=>{if(!state.busy)refresh()},3000);
})();
</script>
</body>
</html>)THERMOSTAT";
