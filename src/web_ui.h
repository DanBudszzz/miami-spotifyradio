#pragma once
// The settings page. Its texts follow the console's language ("lang" in /api/status: es or en).
static const char WEB_UI[]=R"HTML(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#0b1a12"><title>Miami SpotifyRadio</title>
<style>
:root{--card:rgba(10,32,22,.72);--card2:rgba(6,24,16,.66);--line:rgba(30,215,96,.20);--text:#eafff3;--mute:#9fd3b5;--acc:#1ed760;--acc2:#0fa84a;--warn:#ffcc66;--err:#ff9c9c;--ok:#5ef2c0;--glass:blur(18px) saturate(1.3)}
*{box-sizing:border-box}html,body{margin:0}html{background:#06140d}
body{color:var(--text);font:16px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;opacity:0;transition:opacity .2s;min-height:100vh}
body:before{content:'';position:fixed;inset:0;z-index:-2;background:#071b12 url(/bg.jpg) center bottom/cover no-repeat;filter:saturate(.35) brightness(.55) hue-rotate(60deg)}
body:after{content:'';position:fixed;inset:0;z-index:-1;background:radial-gradient(1200px 600px at 20% -10%,rgba(30,215,96,.18),transparent 60%),linear-gradient(180deg,rgba(4,16,10,.55),rgba(4,16,10,.2) 40%,rgba(4,16,10,.65))}
body.ready{opacity:1}
.wrap{max-width:900px;margin:0 auto;padding:22px 18px 70px}
header{display:flex;align-items:center;gap:14px;margin-bottom:18px}
.logo{width:54px;height:54px;border-radius:14px;flex:none;box-shadow:0 0 0 3px rgba(30,215,96,.25),0 8px 26px rgba(0,0,0,.5)}
header h1{font-size:22px;margin:0;line-height:1.1;font-weight:800;letter-spacing:.01em;text-transform:uppercase}
header small{color:var(--mute);font-size:13px}
.pill{margin-left:auto;display:flex;align-items:center;gap:8px;padding:7px 12px;border-radius:99px;background:var(--card2);border:1px solid var(--line);font-size:13px;color:var(--mute);white-space:nowrap}
.dot{width:9px;height:9px;border-radius:50%;background:var(--warn)}.pill.on .dot{background:var(--acc);box-shadow:0 0 10px var(--acc)}
.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:20px;margin:16px 0;-webkit-backdrop-filter:var(--glass);backdrop-filter:var(--glass);box-shadow:0 16px 44px rgba(0,10,5,.45)}
.now{position:relative;overflow:hidden;display:flex;gap:20px;align-items:center;padding:22px}
.bgart{position:absolute;inset:-50px;background-size:cover;background-position:center;filter:blur(46px) saturate(1.4);opacity:.28;z-index:0}
.now>*:not(.bgart){position:relative;z-index:1}
.cover{width:148px;height:148px;border-radius:16px;background:#08251a center/cover;flex:none;box-shadow:0 12px 34px rgba(0,0,0,.55);display:grid;place-items:center;color:#0b1a12;font-size:38px}
.info{flex:1;min-width:0}.eyebrow{font-size:11px;letter-spacing:.14em;text-transform:uppercase;color:var(--acc);font-weight:800}
.title{font-size:24px;font-weight:800;margin:5px 0 2px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.artist,.album{color:#cdeeda;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.state{color:var(--mute);font-size:13px;margin-top:7px}.err{color:var(--err);font-size:13px;margin-top:4px}
.controls{display:flex;align-items:center;gap:10px;margin-top:14px;flex-wrap:wrap}
button{font:inherit;color:var(--text);background:rgba(255,255,255,.07);border:1px solid var(--line);border-radius:12px;padding:10px 16px;cursor:pointer}
button:hover,button:focus-visible{background:rgba(30,215,96,.16)}button:disabled{opacity:.45;cursor:default}
.ib{width:46px;height:46px;padding:0;border-radius:50%;display:grid;place-items:center}.ib svg{width:20px;height:20px;fill:currentColor}
.big{width:58px;height:58px;background:linear-gradient(135deg,var(--acc),var(--acc2));color:#04130a;border:0;box-shadow:0 8px 24px rgba(30,215,96,.4)}
.big svg{width:24px;height:24px}
.vol{display:flex;align-items:center;gap:8px;margin-left:auto;color:var(--mute);font-size:13px}
input[type=range]{accent-color:var(--acc);width:130px}
.primary{background:linear-gradient(135deg,var(--acc),var(--acc2));border:0;color:#04130a;font-weight:800;padding:13px 24px;box-shadow:0 8px 26px rgba(30,215,96,.35)}
.qr{width:210px;height:210px;background:#fff;border-radius:16px;padding:10px;display:block;margin:6px 0 12px}
.link{background:none;border:0;color:var(--mute);padding:6px 8px;text-decoration:underline}.link:hover{background:none;color:var(--text)}
h2{font-size:19px;margin:0 0 4px;font-weight:800}.sub{color:var(--mute);margin:0 0 16px;font-size:14px}
.tabs{display:flex;gap:6px;background:rgba(4,16,10,.6);border:1px solid var(--line);padding:5px;border-radius:14px;margin-bottom:16px;width:max-content;max-width:100%}
.tabs button{border:0;background:none;color:var(--mute);border-radius:10px;padding:8px 16px}.tabs button.sel{background:rgba(30,215,96,.2);color:#fff}
.hidden{display:none!important}
input[type=text],input[type=url],input[type=search]{width:100%;font:inherit;color:var(--text);background:rgba(0,0,0,.35);border:1px solid var(--line);border-radius:12px;padding:12px 14px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:12px}
.pl{background:rgba(0,0,0,.25);border:1px solid var(--line);border-radius:14px;overflow:hidden;cursor:pointer;text-align:left;padding:0}
.pl img,.pl .ph{width:100%;aspect-ratio:1;object-fit:cover;display:block;background:#0a2a1c}
.pl .ph{display:grid;place-items:center;color:var(--acc);font-size:30px}
.pl b{display:block;padding:8px 10px 2px;font-size:14px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.pl span{display:block;padding:0 10px 10px;color:var(--mute);font-size:12px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
ul.songs{list-style:none;margin:0;padding:0}
ul.songs li{display:flex;gap:12px;align-items:center;padding:8px 6px;border-radius:12px;cursor:pointer}
ul.songs li:hover{background:rgba(30,215,96,.12)}
ul.songs img{width:46px;height:46px;border-radius:8px;object-fit:cover;background:#0a2a1c}
ul.songs .t{min-width:0}ul.songs b{display:block;font-size:15px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
ul.songs span{color:var(--mute);font-size:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.note{color:var(--mute);font-size:13px}.mono{font-family:ui-monospace,Menlo,monospace}
.kv{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}.kv dt{color:var(--mute)}.kv dd{margin:0}
.steps{display:grid;gap:10px;margin:10px 0}.step{display:flex;gap:12px;align-items:flex-start}.n{width:26px;height:26px;border-radius:50%;background:rgba(30,215,96,.22);color:var(--acc);display:grid;place-items:center;font-size:13px;font-weight:800;flex:none;font-style:normal}
a{color:var(--acc)}
#toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%) translateY(80px);background:#0d2c1e;border:1px solid var(--line);color:var(--text);padding:11px 18px;border-radius:99px;opacity:0;transition:.25s;pointer-events:none;z-index:9}
#toast.on{opacity:1;transform:translateX(-50%) translateY(0)}
</style>
<div class="wrap">
<header><img class="logo" src="/logo.png" alt=""><div><h1>Miami SpotifyRadio</h1><small id="sub">Spotify in the game radio</small></div><button class="link" id="langBtn" title="Language / Idioma">Español</button><span class="pill" id="pill"><i class="dot"></i><span id="pillText">…</span></span></header>

<section class="card hidden" id="setup">
  <h2 data-i18n="setupTitle">Primero, una app de Spotify</h2>
  <p class="sub" data-i18n="setupSub">Cada instalación usa su propia app gratuita de Spotify (la consola no puede guardar un secreto compartido). Se tarda un minuto y solo hay que hacerlo una vez.</p>
  <div class="steps">
    <div class="step"><i class="n">1</i><div data-i18n="setup1">Entra en developer.spotify.com/dashboard y crea una app. Nombre libre, tipo «Web».</div></div>
    <div class="step"><i class="n">2</i><div><span data-i18n="setup2">En Redirect URIs añade exactamente:</span> <span class="mono">http://127.0.0.1:9201/callback</span></div></div>
    <div class="step"><i class="n">3</i><div data-i18n="setup3">Marca Web API, guarda, y copia el Client ID aquí.</div></div>
  </div>
  <input type="text" id="clientId" placeholder="Client ID (32 characters)" data-i18n-ph="clientPh" autocomplete="off" spellcheck="false">
  <p style="margin:12px 0 0"><button class="primary" id="saveClient" data-i18n="save">Guardar</button></p>
  <p class="err" id="setupErr"></p>
</section>

<section class="card now">
  <div class="bgart" id="art"></div>
  <div class="cover" id="cover">♪</div>
  <div class="info">
    <div class="eyebrow" id="eyebrow" data-i18n="now">Ahora en la radio</div>
    <div class="title" id="title">—</div>
    <div class="artist" id="artist"></div>
    <div class="state" id="state"></div>
    <div class="err" id="err"></div>
    <div class="controls">
      <button class="ib" data-action="prev" title="Previous" data-i18n-title="prev"><svg viewBox="0 0 24 24"><path d="M6 6h2v12H6zm3.5 6 8.5 6V6z"/></svg></button>
      <button class="ib big" id="bPlay" title="Play/pause" data-i18n-title="playPause"><svg viewBox="0 0 24 24" id="playIcon"><path d="M8 5v14l11-7z"/></svg></button>
      <button class="ib" data-action="next" title="Next" data-i18n-title="next"><svg viewBox="0 0 24 24"><path d="M16 6h2v12h-2zM6 18l8.5-6L6 6z"/></svg></button>
      <label class="vol"><span data-i18n="volume">Volumen</span><input type="range" id="volume" min="0" max="200" step="5"></label>
    </div>
  </div>
</section>

<section class="card hidden" id="login">
  <h2 data-i18n="connectTitle">Conecta tu Spotify</h2>
  <p class="sub" data-i18n="connectSub">Entra con el móvil o el ordenador: la sesión se queda en la PS5 y se renueva sola.</p>
  <button class="primary" id="loginBtn" data-i18n="connect">Conectar con Spotify</button>
  <p class="note hidden" id="loginNote"></p>
  <details style="margin-top:16px" id="pasteWrap"><summary class="note" data-i18n="pasteSummary">Ya he entrado, tengo la dirección de vuelta</summary>
    <p class="note" data-i18n="pasteHelp">Pega aquí la dirección a la que te llevó Spotify (empieza por http://127.0.0.1:9201/callback). Solo se usa el código; se comprueba contra esta consola.</p>
    <input type="url" id="paste" placeholder="http://127.0.0.1:9201/callback?code=…" spellcheck="false">
    <p style="margin:10px 0 0"><button id="pasteGo" data-i18n="send">Enviar</button></p>
  </details>
  <p class="err" id="loginErr"></p>
</section>

<div class="tabs" id="tabs"><button data-tab="pl" class="sel" data-i18n="tabPl">Mis playlists</button><button data-tab="find" data-i18n="tabFind">Buscar</button><button data-tab="phone" data-i18n="tabPhone">Mi móvil</button></div>

<section class="card" id="pl"><div class="grid" id="playlists"></div><p class="note" id="plState"></p></section>

<section class="card hidden" id="find">
  <input type="search" id="q" placeholder="Song or artist" data-i18n-ph="qPh" autocomplete="off">
  <p class="note" id="findState" style="margin:8px 0 0"></p>
  <ul class="songs" id="songs"></ul>
</section>

<section class="card hidden" id="phone">
  <h2 data-i18n="phoneTitle">El móvil pone el audio</h2>
  <p class="sub" data-i18n="phoneSub">Spotify ya no entrega las claves de audio a clientes no oficiales, así que la consola no puede descargar las canciones. Tu móvil las reproduce y manda el sonido por Wi-Fi: la radio del juego suena igual, y L2/R2 cambian de canción.</p>
  <dl class="kv">
    <dt data-i18n="castState">Conexión</dt><dd id="castState">—</dd>
    <dt data-i18n="castPeer">Móvil</dt><dd id="castPeer">—</dd>
    <dt data-i18n="castFormat">Formato</dt><dd id="castFormat">—</dd>
    <dt data-i18n="castFrames">Audio recibido</dt><dd id="castFrames">—</dd>
    <dt data-i18n="castDrop">Descartado</dt><dd id="castDrop">—</dd>
    <dt data-i18n="port">Port</dt><dd class="mono">9100/tcp</dd>
  </dl>
  <div class="steps" style="margin-top:16px">
    <div class="step"><i class="n">1</i><div data-i18n="phone1">Abre Spotify en el móvil, pon una canción y dale al play.</div></div>
    <div class="step"><i class="n">2</i><div data-i18n="phone2">Con «ps5-cast-sender» abierto (o tu emisor PCM), el audio llega a la consola.</div></div>
    <div class="step"><i class="n">3</i><div data-i18n="phone3">En el juego, coge un coche y elige la última emisora de la rueda.</div></div>
  </div>
  <p class="note" data-i18n="phoneNote">Las playlists y la búsqueda de esta página mandan el «play» a tu Spotify: si el móvil no tiene Spotify abierto, nada suena.</p>
</section>
</div>
<div id="toast"></div>
<script>
const T={
es:{now:"Ahora en la radio",volume:"Volumen",connectTitle:"Conecta tu Spotify",connectSub:"Entra con el móvil o el ordenador: la sesión se queda en la PS5 y se renueva sola.",connect:"Conectar con Spotify",pasteSummary:"Ya he entrado desde el móvil, tengo la dirección de vuelta",pasteHelp:"Pega aquí la dirección a la que te llevó Spotify (empieza por http://127.0.0.1:9201/callback). Solo se usa el código; se comprueba contra esta consola.",send:"Enviar",tabPl:"Mis playlists",tabFind:"Buscar",tabPhone:"Mi móvil",setupTitle:"Primero, una app de Spotify",setupSub:"Cada instalación usa su propia app gratuita de Spotify (la consola no puede guardar un secreto compartido). Se tarda un minuto y solo hay que hacerlo una vez.",setup1:"Entra en developer.spotify.com/dashboard y crea una app. Nombre libre, tipo «Web».",setup2:"En Redirect URIs añade exactamente:",setup3:"Marca Web API, guarda, y copia el Client ID aquí.",save:"Guardar",qPh:"Canción o artista",clientPh:"Client ID (32 caracteres)",prev:"Anterior",next:"Siguiente",playPause:"Reproducir o pausar",port:"Puerto",phoneTitle:"El móvil pone el audio",phoneSub:"Spotify ya no entrega las claves de audio a clientes no oficiales, así que la consola no puede descargar las canciones. Tu móvil las reproduce y manda el sonido por Wi-Fi: la radio del juego suena igual, y L2/R2 cambian de canción.",castState:"Conexión",castPeer:"Móvil",castFormat:"Formato",castFrames:"Audio recibido",castDrop:"Descartado",phone1:"Abre Spotify en el móvil, pon una canción y dale al play.",phone2:"Con «ps5-cast-sender» abierto (o tu emisor PCM), el audio llega a la consola.",phone3:"En el juego, coge un coche y elige la última emisora de la rueda.",phoneNote:"Las playlists y la búsqueda de esta página mandan el «play» a tu Spotify: si el móvil no tiene Spotify abierto, nada suena.",signedOut:"Sin cuenta",signedIn:"Conectado",waiting:"Esperando",paused:"En pausa",playing:"Reproduciendo",noPl:"No se pudieron cargar las playlists.",loading:"Cargando…",noResults:"Nada encontrado.",browser:"Escanea el código con el móvil, entra en Spotify y, cuando la página falle al volver, copia la dirección (empieza por http://127.0.0.1:9201/callback) y pégala abajo. O abre este enlace:",copied:"Copiado",nowOn:"Suena",confirmOut:"¿Desconectar Spotify de esta consola?",off:"Desconectar",phoneReady:"Móvil conectado",phoneOff:"Sin móvil",frames:"{n} s de audio",premium:"Premium",free:"Cuenta gratuita (solo escuchar)",openPhone:"Abre Spotify en el móvil y dale al play para que suene en el juego."},
en:{now:"Now on the radio",volume:"Volume",connectTitle:"Connect your Spotify",connectSub:"Sign in on your phone or computer: the session stays on the PS5 and renews itself.",connect:"Connect with Spotify",pasteSummary:"I signed in on my phone and have the return address",pasteHelp:"Paste the address Spotify sent you to (it starts with http://127.0.0.1:9201/callback). Only the code is used, checked against this console.",send:"Send",tabPl:"My playlists",tabFind:"Search",tabPhone:"My phone",setupTitle:"First, a Spotify app",setupSub:"Every install uses its own free Spotify app (the console cannot keep a shared secret). It takes a minute, once.",setup1:"Open developer.spotify.com/dashboard and create an app. Any name, type Web.",setup2:"Under Redirect URIs add exactly:",setup3:"Tick Web API, save, and paste the Client ID here.",save:"Save",qPh:"Song or artist",clientPh:"Client ID (32 characters)",prev:"Previous",next:"Next",playPause:"Play or pause",port:"Port",phoneTitle:"Your phone provides the audio",phoneSub:"Spotify no longer gives audio keys to third-party clients, so the console cannot fetch the songs. Your phone plays them and streams the sound over Wi-Fi: the in-game radio sounds the same, and L2/R2 change songs.",castState:"Link",castPeer:"Phone",castFormat:"Format",castFrames:"Audio received",castDrop:"Dropped",phone1:"Open Spotify on your phone, pick a song and press play.",phone2:"With ps5-cast-sender running (or your own PCM sender) the audio reaches the console.",phone3:"In the game, get in a car and pick the last station on the wheel.",phoneNote:"The playlists and search here tell your Spotify to play: if Spotify is not open on the phone, nothing sounds.",signedOut:"No account",signedIn:"Connected",waiting:"Waiting",paused:"Paused",playing:"Playing",noPl:"Could not load the playlists.",loading:"Loading…",noResults:"Nothing found.",browser:"Scan this with your phone, sign in, and when the page fails to come back copy the address (it starts with http://127.0.0.1:9201) and paste it below. Or open this link:",copied:"Copied",nowOn:"Playing",confirmOut:"Disconnect Spotify from this console?",off:"Disconnect",phoneReady:"Phone connected",phoneOff:"No phone",frames:"{n} s of audio",premium:"Premium",free:"Free account (listening only)",openPhone:"Open Spotify on your phone and press play so it sounds in the game."}};
let LANG='en',S=null,loadedPl=false,tab='pl',findN=0;
const $=id=>document.getElementById(id);
const t=k=>(T[LANG]&&T[LANG][k])||T.en[k]||k;
function toast(m){let e=$('toast');e.textContent=m;e.classList.add('on');clearTimeout(window._to);window._to=setTimeout(()=>e.classList.remove('on'),2200);}
async function post(path,obj){let r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json','X-VI-SPR':'1'},cache:'no-store',body:JSON.stringify(obj||{})});let j=await r.json().catch(()=>({}));if(!r.ok||j.error)throw new Error(j.error||('HTTP '+r.status));return j;}
function fail(e){toast(e.message||String(e));}
function fmtFrames(n){return t('frames').replace('{n}',(n/48000).toFixed(1));}
function applyLang(){
 document.documentElement.lang=LANG;
 document.querySelectorAll('[data-i18n]').forEach(e=>{const k=e.dataset.i18n;if(t(k))e.textContent=t(k);});
 document.querySelectorAll('[data-i18n-ph]').forEach(e=>{e.placeholder=t(e.dataset.i18nPh);});
 document.querySelectorAll('[data-i18n-title]').forEach(e=>{e.title=t(e.dataset.i18nTitle);});
 $('sub').textContent=LANG==='es'?'Spotify en la radio del juego':'Spotify in the game radio';
 $('langBtn').textContent=LANG==='es'?'English':'Español';
}
$('saveClient').onclick=()=>post('/api/client_id',{client_id:$('clientId').value.trim()}).then(()=>{$('setup').classList.add('hidden');toast('OK');}).catch(e=>$('setupErr').textContent=e.message);
$('langBtn').onclick=()=>{const next=LANG==='es'?'en':'es';post('/api/lang',{lang:next}).then(()=>{LANG=next;applyLang();}).catch(fail);};
$('loginBtn').onclick=()=>post('/api/account/login').then(j=>{
  let n=$('loginNote');n.classList.remove('hidden');
  n.innerHTML='<img class="qr" src="/api/qr.svg?text='+encodeURIComponent(j.url)+'" alt="QR"><br>'+t('browser')+
    '<br><a class="mono" href="'+j.url+'" target="_blank" rel="noreferrer">'+j.url+'</a>';
  $('pasteWrap').open=true;
}).catch(e=>$('loginErr').textContent=e.message);
$('pasteGo').onclick=()=>post('/api/account/token',{query:$('paste').value.trim()}).then(()=>{toast('OK');$('loginErr').textContent='';}).catch(e=>$('loginErr').textContent=e.message);
document.querySelectorAll('[data-action]').forEach(b=>b.onclick=()=>post('/api/action',{action:b.dataset.action}).catch(fail));
$('bPlay').onclick=()=>post('/api/action',{action:(S&&!S.paused)?'pause':'resume'}).catch(fail);
$('volume').onchange=e=>post('/api/action',{action:'volume',value:+e.target.value}).catch(fail);
document.querySelectorAll('[data-tab]').forEach(b=>b.onclick=()=>{tab=b.dataset.tab;document.querySelectorAll('[data-tab]').forEach(x=>x.classList.toggle('sel',x===b));['pl','find','phone'].forEach(id=>$(id).classList.toggle('hidden',id!==tab));if(tab==='pl'&&!loadedPl)playlists();if(tab==='find')$('q').focus();});
async function playlists(){
 let box=$('playlists');box.innerHTML='';$('plState').textContent=t('loading');
 try{let r=await(await fetch('/api/account/playlists',{cache:'no-store'})).json();
  $('plState').textContent=r.error||'';
  (r.playlists||[]).forEach(p=>{
   let b=document.createElement('button');b.className='pl';
   let img=document.createElement(p.image?'img':'div');img.className=p.image?'':'ph';
   if(p.image){img.loading='lazy';img.src=p.image;}else img.textContent='♪';
   let n=document.createElement('b');n.textContent=p.title;
   let s=document.createElement('span');s.textContent=(p.owner?p.owner+' · ':'')+(p.tracks||0);
   b.append(img,n,s);
   b.onclick=()=>post('/api/load',{uri:'spotify:playlist:'+p.id,name:p.title}).then(()=>toast(t('nowOn')+': '+p.title)).catch(fail);
   box.appendChild(b);});
  loadedPl=true;}catch(e){$('plState').textContent=t('noPl');}
}
let findTimer;
$('q').oninput=e=>{clearTimeout(findTimer);let q=e.target.value.trim();findTimer=setTimeout(()=>find(q),300);};
async function find(q){let n=++findN;let box=$('songs');box.innerHTML='';$('findState').textContent='';
 if(!q)return;
 try{let r=await(await fetch('/api/search?q='+encodeURIComponent(q),{cache:'no-store'})).json();if(n!==findN)return;
  $('findState').textContent=(r.songs&&r.songs.length)?'':(r.error||t('noResults'));
  (r.songs||[]).forEach(x=>{let li=document.createElement('li');let img=document.createElement('img');img.src=x.image||'/logo.png';img.alt='';
   let d=document.createElement('div');d.className='t';let b=document.createElement('b');b.textContent=x.title;let sp=document.createElement('span');sp.textContent=x.artist;
   d.append(b,sp);li.append(img,d);
   li.onclick=()=>post('/api/playnow',{uri:x.uri}).then(()=>toast(t('nowOn')+': '+x.title)).catch(fail);
   box.appendChild(li);});}catch(e){$('findState').textContent=e.message;}}
function setCover(url){let c=$('cover');if(url){c.style.backgroundImage='url("'+url+'")';c.textContent='';$('art').style.backgroundImage='url("'+url+'")';}else{c.style.backgroundImage='';c.textContent='♪';$('art').style.backgroundImage='';}}
async function update(){
 try{let s=await(await fetch('/api/status',{cache:'no-store'})).json();S=s;
  if(s.lang&&s.lang!==LANG){LANG=s.lang;applyLang();}
  let a=s.account||{},c=s.casting||{};
  $('setup').classList.toggle('hidden',!!a.configured);
  $('login').classList.toggle('hidden',!a.configured||!!a.signed_in);
  let pill=$('pill'),pt=$('pillText');
  if(a.signed_in){pill.classList.add('on');pt.textContent=a.user||t('signedIn');}else{pill.classList.remove('on');pt.textContent=t('signedOut');}
  $('title').textContent=s.title||(a.signed_in?(c.connected?t('phoneReady'):'—'):'—');
  $('artist').textContent=s.artist||'';
  $('state').textContent=s.state||'';
  $('err').textContent=s.error||a.error||'';
  setCover(s.cover||'');
  $('playIcon').innerHTML=s.paused?'<path d="M8 5v14l11-7z"/>':'<path d="M7 5h4v14H7zm6 0h4v14h-4z"/>';
  $('volume').value=s.volume;
  $('castState').textContent=c.connected?t('phoneReady'):t('phoneOff');
  $('castState').style.color=c.connected?'var(--ok)':'var(--warn)';
  $('castPeer').textContent=c.peer||'—';
  $('castFormat').textContent=c.rate?(c.rate+' Hz · '+(c.channels||2)+' ch'):'—';
  $('castFrames').textContent=c.frames?fmtFrames(c.frames):'—';
  $('castDrop').textContent=c.dropped?String(c.dropped):'0';
  if(a.signed_in&&tab==='pl'&&!loadedPl&&!a.error)playlists();
 }catch(e){}
}
document.body.classList.add('ready');
update();setInterval(update,2000);
</script>
)HTML";
