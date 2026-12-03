#pragma once
static const char WEB_UI[]=R"HTML(<!doctype html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>VI Radio</title><style>body{background:#10121b;color:#eef1ff;font:17px system-ui;max-width:760px;margin:40px auto;padding:20px}h1{color:#ffa7d6}input,button{font:inherit;border:1px solid #55596e;border-radius:10px;padding:12px;background:#222639;color:white}input{box-sizing:border-box;width:100%;margin-bottom:12px}button{cursor:pointer;margin:4px}button:hover{background:#414b70}.card{padding:22px;background:#1a1e2c;border-radius:18px;margin:18px 0}.muted{color:#aab3c9}li{padding:10px;cursor:pointer}li.active{color:#ffabd7;font-weight:bold}#list{max-height:400px;overflow:auto}.error{color:#ffb3ab}#code{font:700 34px ui-monospace,monospace;letter-spacing:3px;color:#ffd36b;margin:10px 0}.pl{display:flex;align-items:center;gap:14px;padding:10px;border-radius:12px;cursor:pointer}.pl:hover{background:#262b40}.pl img{width:64px;height:64px;object-fit:cover;border-radius:8px;background:#222639}.pl b{display:block}.pl.active b{color:#ffabd7}#playlists{max-height:460px;overflow:auto}.hidden{display:none}a{color:#9fc3ff}</style>
<h1>VI Radio</h1><p class="muted">YouTube Music en la radio del juego · PS5 · emisora: <b id="station">YT Music</b></p>
<section class="card"><h2>Cuenta de YouTube</h2>
<div id="out"><p class="muted">Inicia sesión para escuchar tus playlists, también las privadas y «Música que me gusta». Sin sesión puedes usar cualquier playlist pública más abajo.</p><button id="login">Iniciar sesión con YouTube</button></div>
<div id="flow" class="hidden"><p>En el móvil o el ordenador abre <a id="codeurl" target="_blank" rel="noopener"></a> e introduce este código:</p><div id="code"></div><p class="muted">Elige tu cuenta y acepta. Esta página se actualiza sola.</p><button id="cancel">Cancelar</button></div>
<div id="in" class="hidden"><p>Sesión iniciada. Elige qué playlist suena; su nombre será el de la emisora en la rueda.</p><button id="refresh">Actualizar mis playlists</button><button id="logout">Cerrar sesión</button><div id="playlists"></div></div>
<p id="accState" class="muted"></p><p id="accError" class="error"></p></section>
<section class="card"><label for="url">Playlist o canción por enlace</label><input id="url" type="url" placeholder="https://music.youtube.com/playlist?list=…"><button id="load">Cargar playlist</button></section>
<section class="card"><h2 id="title">Esperando música</h2><p id="state" class="muted"></p><p id="error" class="error"></p><button data-action="prev">⏮ Anterior</button><button data-action="pause">Pausa</button><button data-action="resume">Reproducir</button><button data-action="next">Siguiente ⏭</button><button data-action="stop">Detener</button><p><label>Volumen <span id="volumeText">100</span>%<input id="volume" type="range" min="0" max="200" value="100"></label></p><p id="game" class="muted">Esperando Miami Simulator</p></section>
<section class="card"><h2>Cola</h2><ol id="list"></ol></section>
<p class="muted">En un vehículo, elige la emisora en la rueda de radio (es la última, con el icono de YT Music). Con la rueda abierta, L2 / R2 cambian de canción; en marcha, L3 + derecha/izquierda. La consola descarga y reproduce el audio; esta página solo la controla.</p><script>
const $=id=>document.getElementById(id);
async function post(path,data){let r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json','X-VI-YTM':'1'},body:JSON.stringify(data||{})});if(!r.ok)throw Error(await r.text());}
const fail=e=>$('error').textContent=e.message;
$('load').onclick=()=>post('/api/load',{url:$('url').value}).catch(fail);
document.querySelectorAll('[data-action]').forEach(b=>b.onclick=()=>post('/api/action',{action:b.dataset.action}).catch(fail));
$('volume').oninput=e=>$('volumeText').textContent=e.target.value;
$('volume').onchange=e=>post('/api/action',{action:'volume',value:+e.target.value}).catch(fail);
$('login').onclick=()=>post('/api/account/login').catch(e=>$('accError').textContent=e.message);
$('cancel').onclick=$('logout').onclick=e=>{if(e.target.id==='logout'&&!confirm('¿Cerrar la sesión de YouTube en la consola?'))return;post('/api/account/logout').then(()=>{$('playlists').replaceChildren();loaded=false;}).catch(e=>$('accError').textContent=e.message);};
let loaded=false,current='';
async function playlists(){$('playlists').textContent='Cargando tus playlists…';try{let r=await(await fetch('/api/account/playlists',{cache:'no-store'})).json();let box=$('playlists');box.replaceChildren();if(r.error)$('accError').textContent=r.error;r.playlists.forEach(p=>{let d=document.createElement('div');d.className='pl';d.dataset.id=p.id;let img=document.createElement('img');img.loading='lazy';img.referrerPolicy='no-referrer';if(p.thumb)img.src=p.thumb;let t=document.createElement('div');let b=document.createElement('b');b.textContent=p.title;let s=document.createElement('span');s.className='muted';s.textContent=p.subtitle;t.append(b,s);d.append(img,t);d.onclick=()=>post('/api/load',{url:'https://music.youtube.com/playlist?list='+encodeURIComponent(p.id),name:p.title}).catch(fail);box.appendChild(d);});mark();loaded=true;}catch(e){$('playlists').textContent='No se pudieron leer tus playlists';}}
$('refresh').onclick=playlists;
function mark(){document.querySelectorAll('.pl').forEach(d=>d.classList.toggle('active',current.includes('list='+d.dataset.id)));}
let queueKey='';async function update(){try{let s=await(await fetch('/api/status',{cache:'no-store'})).json();
$('title').textContent=s.title||'Esperando música';$('state').textContent=s.state;$('error').textContent=s.error;$('station').textContent=s.name||'YT Music';
$('game').textContent=s.game_ready?'Radio conectada al juego · bloques reproducidos: '+s.audio_blocks:'Esperando que el juego prepare la radio';
if(!$('url').value)$('url').value=s.url;current=s.url||'';mark();
let a=s.account;$('accState').textContent=a.state;$('accError').textContent=a.error;let flow=!a.signed_in&&!!a.code;
$('out').classList.toggle('hidden',a.signed_in||flow);$('flow').classList.toggle('hidden',!flow);$('in').classList.toggle('hidden',!a.signed_in);
if(flow){$('code').textContent=a.code;$('codeurl').textContent=a.url;$('codeurl').href=a.url;}
if(a.signed_in&&!loaded){loaded=true;playlists();}if(!a.signed_in)loaded=false;
let vol=$('volume');if(document.activeElement!==vol){vol.value=s.volume;$('volumeText').textContent=s.volume;}
let key=JSON.stringify([s.queue,s.index]);if(key!==queueKey){queueKey=key;let list=$('list');list.replaceChildren();s.queue.forEach((t,i)=>{let li=document.createElement('li');li.textContent=t.artist?t.title+' — '+t.artist:t.title;li.className=i===s.index?'active':'';li.onclick=()=>post('/api/action',{action:'play',value:i}).catch(fail);list.appendChild(li);});}
}catch(e){$('state').textContent='Sin conexión con el payload';}setTimeout(update,1500);}update();</script></html>)HTML";
