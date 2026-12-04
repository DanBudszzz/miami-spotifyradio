#pragma once
// The settings page. Its texts follow the console's language ("lang" in /api/status: es or en).
static const char WEB_UI[]=R"HTML(<!doctype html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#3B146B"><title>YT Music radio</title>
<style>
:root{--card:rgba(52,16,96,.52);--card2:rgba(40,10,78,.5);--line:rgba(255,190,220,.16);--text:#fff4f8;--mute:#e0bfd6;--acc:#C9349B;--acc2:#FF9B55;--pink:#F36A78;--sun:#FFB458;--ok:#5ef2c0;--warn:#FFB458;--glass:blur(16px) saturate(1.25)}
*{box-sizing:border-box}html,body{margin:0}html{background:#9a7fd6}
body{color:var(--text);font:16px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;opacity:0;transition:opacity .2s;min-height:100vh}body.ready{opacity:1}
body:before{content:'';position:fixed;inset:0;z-index:-2;background:#b58ad8 url(/bg.jpg) center bottom/cover no-repeat}
body:after{content:'';position:fixed;inset:0;z-index:-1;background:linear-gradient(180deg,rgba(59,20,107,.32) 0%,rgba(59,20,107,.06) 40%,rgba(59,20,107,.12) 100%)}
.wrap{max-width:880px;margin:0 auto;padding:22px 18px 70px}
header{display:flex;align-items:center;gap:14px;margin-bottom:18px}
.logo{width:48px;height:48px;border-radius:50%;background:linear-gradient(135deg,var(--acc),var(--pink) 55%,var(--sun));display:grid;place-items:center;flex:none;box-shadow:0 0 0 6px rgba(243,106,120,.18),0 6px 24px rgba(201,52,155,.5)}
.logo svg{width:20px;height:20px;fill:#fff;margin-left:3px}
header h1{font-size:24px;margin:0;line-height:1.1;font-weight:800;letter-spacing:.02em;text-transform:uppercase;font-stretch:condensed;text-shadow:0 2px 14px rgba(59,20,107,.8)}
header small{color:var(--mute);font-size:13px;text-shadow:0 1px 6px rgba(26,8,51,.9)}
.pill{margin-left:auto;display:flex;align-items:center;gap:8px;padding:7px 12px;border-radius:99px;background:var(--card);border:1px solid var(--line);font-size:13px;color:var(--mute);white-space:nowrap;-webkit-backdrop-filter:var(--glass);backdrop-filter:var(--glass)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--warn)}.pill.on .dot{background:var(--ok);box-shadow:0 0 8px var(--ok)}
.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:20px;margin:16px 0;-webkit-backdrop-filter:var(--glass);backdrop-filter:var(--glass);box-shadow:0 14px 40px rgba(20,4,40,.35)}
.now{position:relative;overflow:hidden;display:flex;gap:20px;align-items:center;padding:22px}
.now .bgart{position:absolute;inset:-40px;background-size:cover;background-position:center;filter:blur(40px) saturate(1.3);opacity:.3;z-index:0}
.now>*:not(.bgart){position:relative;z-index:1}
.cover{width:150px;height:150px;border-radius:16px;background:rgba(59,20,107,.7) center/cover;flex:none;box-shadow:0 10px 30px rgba(20,4,40,.6)}
.info{flex:1;min-width:0}.eyebrow{font-size:12px;letter-spacing:.12em;text-transform:uppercase;color:var(--sun);font-weight:700}
.title{font-size:24px;font-weight:800;margin:4px 0 2px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.artist{color:#f7dbe8;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.state{color:var(--mute);font-size:13px;margin-top:6px}.err{color:#ffb3b3;font-size:13px;margin-top:4px}
.controls{display:flex;align-items:center;gap:10px;margin-top:14px;flex-wrap:wrap}
button{font:inherit;color:var(--text);background:rgba(255,255,255,.08);border:1px solid var(--line);border-radius:12px;padding:10px 16px;cursor:pointer}
button:hover,button:focus-visible{background:rgba(255,255,255,.16)}button:disabled{opacity:.5;cursor:default}
.ib{width:46px;height:46px;padding:0;border-radius:50%;display:grid;place-items:center}.ib svg{width:20px;height:20px;fill:currentColor}
.big{width:58px;height:58px;background:linear-gradient(135deg,var(--pink),var(--sun));color:#3B146B;border:0;box-shadow:0 6px 20px rgba(255,155,85,.45)}.big:hover{background:linear-gradient(135deg,var(--pink),var(--sun));filter:brightness(1.08)}.big svg{width:24px;height:24px}
.vol{display:flex;align-items:center;gap:8px;margin-left:auto;color:var(--mute);font-size:13px}.vol svg{width:18px;height:18px;fill:currentColor}
input[type=range]{accent-color:var(--pink);width:130px}
.primary{background:linear-gradient(135deg,var(--acc),var(--pink) 55%,var(--acc2));border:0;font-weight:700;padding:13px 22px;box-shadow:0 6px 22px rgba(201,52,155,.4)}.primary:hover{filter:brightness(1.08);background:linear-gradient(135deg,var(--acc),var(--pink) 55%,var(--acc2))}
.link{background:none;border:0;color:var(--mute);padding:6px 8px;text-decoration:underline}.link:hover{background:none;color:var(--text)}
h2{font-size:19px;margin:0 0 4px;font-weight:800;letter-spacing:.02em}.sub{color:var(--mute);margin:0 0 16px;font-size:14px}
.tabs{display:flex;gap:6px;background:rgba(20,4,40,.45);border:1px solid var(--line);padding:5px;border-radius:14px;margin-bottom:18px;width:max-content;max-width:100%}
.tabs button{border:0;background:none;color:var(--mute);border-radius:10px;padding:8px 16px}.tabs button.sel{background:linear-gradient(135deg,rgba(201,52,155,.85),rgba(243,106,120,.85));color:#fff}
.hidden{display:none!important}
.steps{display:grid;gap:12px;margin:6px 0 16px}.step{display:flex;gap:12px;align-items:flex-start}.n{width:26px;height:26px;border-radius:50%;background:linear-gradient(135deg,var(--acc),var(--pink));display:grid;place-items:center;font-size:13px;font-weight:700;flex:none;font-style:normal}
.code{font:700 34px/1.1 ui-monospace,Menlo,monospace;letter-spacing:4px;color:var(--sun);background:rgba(20,4,40,.55);border:1px dashed rgba(255,180,88,.5);border-radius:14px;padding:14px 18px;display:inline-block;margin:4px 0}
a{color:var(--sun)}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:14px;max-height:620px;overflow:auto;padding:4px 6px 4px 2px}
.tile{min-width:0;background:var(--card2);border:1px solid var(--line);border-radius:16px;padding:10px;cursor:pointer;transition:transform .12s,border-color .12s;position:relative}
.tile:hover{transform:translateY(-2px);border-color:rgba(243,106,120,.6)}.tile img,.tile .ph{width:100%;aspect-ratio:1;border-radius:11px;object-fit:cover;background:rgba(123,32,143,.5);display:block}
.tile b{display:block;margin-top:8px;font-size:14px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.tile span{font-size:12px;color:var(--mute);display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.tile.active{border-color:var(--pink);box-shadow:0 0 0 2px rgba(243,106,120,.45),0 8px 26px rgba(201,52,155,.35)}.tile .badge{position:absolute;top:16px;left:16px;background:linear-gradient(135deg,var(--pink),var(--sun));color:#3B146B;font-size:11px;font-weight:800;padding:3px 8px;border-radius:99px}
.row{display:flex;gap:10px;flex-wrap:wrap}.row input{flex:1;min-width:220px}
input[type=url],input[type=search]{font:inherit;color:var(--text);background:rgba(20,4,40,.5);border:1px solid var(--line);border-radius:12px;padding:12px 14px}
.bar{display:flex;align-items:center;gap:8px;margin-top:16px;flex-wrap:wrap}
details summary{cursor:pointer;list-style:none;display:flex;align-items:center;gap:8px}details summary::-webkit-details-marker{display:none}
details summary:after{content:'▾';color:var(--mute);margin-left:auto}details[open] summary:after{content:'▴'}
.q{list-style:none;padding:0;margin:14px 0 0;max-height:420px;overflow:auto}.q li{display:flex;align-items:center;gap:12px;padding:8px;border-radius:12px;cursor:pointer}
.q li:hover{background:rgba(255,255,255,.08)}.q img{width:44px;height:44px;border-radius:8px;object-fit:cover;background:rgba(123,32,143,.5);flex:none}
.q .t{min-width:0}.q .t b,.q .t span{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.q .t b{font-weight:500;font-size:14px}.q .t span{font-size:12px;color:var(--mute)}
.songs{max-height:520px}.songs li .go{margin-left:auto;flex:none;width:36px;height:36px;border-radius:50%;display:grid;place-items:center;background:linear-gradient(135deg,var(--pink),var(--sun));color:#3B146B;opacity:.85}.songs li .go svg{width:16px;height:16px;fill:currentColor}.songs li:hover .go{opacity:1}.q li.cur{background:rgba(243,106,120,.18)}.q li.cur b{color:var(--sun);font-weight:700}
.help{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px;color:var(--mute);font-size:14px}.help div{background:rgba(20,4,40,.4);border:1px solid var(--line);border-radius:14px;padding:14px}.help b{color:var(--text);display:block;margin-bottom:4px}
.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%);background:rgba(59,20,107,.92);border:1px solid rgba(243,106,120,.6);color:#ffe3ea;padding:12px 18px;border-radius:12px;max-width:90vw;opacity:0;transition:opacity .2s;pointer-events:none}.toast.show{opacity:1}
@media(max-width:620px){body:before{background-position:86% bottom}.now{flex-direction:column;text-align:center}.controls{justify-content:center}.vol{margin:6px auto 0}.cover{width:180px;height:180px}.info{width:100%}.pill span{display:none}.grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.wrap{padding:14px 12px 50px}.card{padding:16px}}
</style>
<div class="wrap">
<header><div class="logo"><svg viewBox="0 0 24 24"><path d="M8 5v14l11-7z"/></svg></div><div><h1 id="station">YT Music</h1><small data-t="tagline"></small></div><div class="pill" id="pill"><i class="dot"></i><span id="gameTxt"></span></div></header>

<section class="card now"><div class="bgart" id="bgart"></div><div class="cover" id="cover"></div><div class="info">
<div class="eyebrow" data-t="nowPlaying"></div><div class="title" id="title"></div><div class="artist" id="artist"></div><div class="state" id="state"></div><div class="err" id="error"></div>
<div class="controls"><button class="ib" data-action="prev" id="bPrev"><svg viewBox="0 0 24 24"><path d="M6 6h2v12H6zm3.5 6 8.5 6V6z"/></svg></button>
<button class="ib big" id="bPlay"><svg viewBox="0 0 24 24" id="playIcon"><path d="M8 5v14l11-7z"/></svg></button>
<button class="ib" data-action="next" id="bNext"><svg viewBox="0 0 24 24"><path d="M16 6h2v12h-2zM6 18l8.5-6L6 6z"/></svg></button>
<div class="vol"><svg viewBox="0 0 24 24"><path d="M3 9v6h4l5 5V4L7 9zm13.5 3A4.5 4.5 0 0 0 14 8v8a4.5 4.5 0 0 0 2.5-4z"/></svg><input id="volume" type="range" min="0" max="200" value="100"><span id="volumeText">100%</span></div></div>
</div></section>

<section class="card"><h2 data-t="choose"></h2><p class="sub" data-t="chooseSub"></p>
<div class="tabs"><button id="tabMine" class="sel" data-t="tabMine"></button><button id="tabFind" data-t="tabFind"></button><button id="tabLink" data-t="tabLink"></button></div>
<div id="paneMine">
 <div id="out"><p data-t="signInWhy"></p><button class="primary" id="login" data-t="signIn"></button></div>
 <div id="flow" class="hidden"><div class="steps">
  <div class="step"><i class="n">1</i><div><span data-t="step1"></span> <a id="codeurl" target="_blank" rel="noopener"></a></div></div>
  <div class="step"><i class="n">2</i><div><span data-t="step2"></span><br><span class="code" id="code"></span> <button class="link" id="copy" data-t="copy"></button></div></div>
  <div class="step"><i class="n">3</i><div data-t="step3"></div></div></div>
  <button id="cancel" data-t="cancel"></button></div>
 <div id="in" class="hidden"><div class="grid" id="playlists"></div><div class="bar"><button class="link" id="refresh" data-t="refresh"></button><button class="link" id="logout" data-t="signOut"></button></div></div>
 <p class="state" id="accState"></p><p class="err" id="accError"></p>
</div>
<div id="paneFind" class="hidden"><p class="sub" data-t="findSub"></p><form class="row" id="findForm"><input id="q" type="search" autocomplete="off" enterkeyhint="search"><button class="primary" id="findBtn" data-t="find"></button></form>
 <p class="state" id="findState"></p><ul class="q songs" id="results"></ul></div>
<div id="paneLink" class="hidden"><p class="sub" data-t="linkSub"></p><div class="row"><input id="url" type="url" placeholder="https://music.youtube.com/playlist?list=…"><button class="primary" id="load" data-t="play"></button></div></div>
</section>

<section class="card"><details id="queueBox"><summary><h2 data-t="queue"></h2><span class="sub" id="qCount" style="margin:0"></span></summary><ul class="q" id="list"></ul></details></section>

<section class="card"><h2 data-t="howTitle"></h2><div class="help" style="margin-top:12px"><div><b data-t="how1t"></b><span data-t="how1"></span></div><div><b data-t="how2t"></b><span data-t="how2"></span></div><div><b data-t="how3t"></b><span data-t="how3"></span></div></div></section>
</div><div class="toast" id="toast"></div>
<script>
const T={es:{tagline:'YouTube Music en la radio de Miami Simulator',nowPlaying:'Sonando ahora',nothing:'Nada sonando',pick:'Elige una playlist abajo',connected:'Radio conectada',waiting:'Esperando Miami Simulator',offline:'Sin conexión con la PS5',
choose:'¿Qué quieres escuchar?',chooseSub:'Elige una playlist: su nombre será el de la emisora en la rueda.',tabMine:'Mis playlists',tabLink:'Pegar enlace',tabFind:'Buscar',findSub:'Busca una canción o un artista y tócala: suena ahora y luego la radio sigue con tu playlist.',find:'Buscar',findPh:'Canción o artista…',searching:'Buscando…',noResults:'Sin resultados',nowOn:'Sonando ahora en la radio',
signInWhy:'Conecta tu cuenta de YouTube para ver tus playlists, también las privadas y «Música que me gusta».',signIn:'Conectar con YouTube',
step1:'En el móvil o el ordenador abre',step2:'Escribe este código:',step3:'Elige tu cuenta y acepta. Esta página se actualiza sola.',copy:'Copiar',copied:'Copiado',cancel:'Cancelar',
refresh:'Actualizar',signOut:'Cerrar sesión',confirmOut:'¿Cerrar la sesión de YouTube en la consola?',loadingPl:'Cargando tus playlists…',noPl:'No se pudieron leer tus playlists',emptyPl:'No hay playlists en tu cuenta',playing:'Sonando',
linkSub:'Pega el enlace de una playlist o canción de YouTube o YouTube Music (pública u oculta).',play:'Reproducir',queue:'Cola',songs:'canciones',
howTitle:'Cómo escucharla',how1t:'1 · Sube a un vehículo',how1:'Abre la rueda de radio: la emisora es la última, con el icono de YT Music.',how2t:'2 · Cambia de canción',how2:'Con la rueda abierta, L2 / R2. Conduciendo, L3 + derecha / izquierda.',how3t:'3 · Todo desde aquí',how3:'La PS5 descarga y reproduce el audio; esta página solo la controla.'},
en:{tagline:'YouTube Music on the Miami Simulator radio',nowPlaying:'Now playing',nothing:'Nothing playing',pick:'Pick a playlist below',connected:'Radio connected',waiting:'Waiting for Miami Simulator',offline:'No connection to the PS5',
choose:'What do you want to hear?',chooseSub:'Pick a playlist: its name becomes the station name on the wheel.',tabMine:'My playlists',tabLink:'Paste a link',tabFind:'Search',findSub:'Search for a song or an artist and tap it: it plays now, then the radio goes on with your playlist.',find:'Search',findPh:'Song or artist…',searching:'Searching…',noResults:'No results',nowOn:'Now playing on the radio',
signInWhy:'Connect your YouTube account to see your playlists, private ones and “Liked music” too.',signIn:'Connect with YouTube',
step1:'On your phone or computer open',step2:'Enter this code:',step3:'Pick your account and allow. This page updates by itself.',copy:'Copy',copied:'Copied',cancel:'Cancel',
refresh:'Refresh',signOut:'Sign out',confirmOut:'Sign out of YouTube on the console?',loadingPl:'Loading your playlists…',noPl:'Could not read your playlists',emptyPl:'No playlists in your account',playing:'Playing',
linkSub:'Paste a link to a YouTube or YouTube Music playlist or song (public or unlisted).',play:'Play',queue:'Queue',songs:'songs',
howTitle:'How to listen',how1t:'1 · Get in a vehicle',how1:'Open the radio wheel: the station is the last one, with the YT Music icon.',how2t:'2 · Change songs',how2:'With the wheel open, L2 / R2. While driving, L3 + right / left.',how3t:'3 · Everything from here',how3:'The PS5 downloads and plays the audio; this page only controls it.'}};
let LANG=(navigator.language||'').startsWith('es')?'es':'en';const t=k=>T[LANG][k]||k;
const $=id=>document.getElementById(id);
function applyLang(){document.documentElement.lang=LANG;document.querySelectorAll('[data-t]').forEach(e=>e.textContent=t(e.dataset.t));$('q').placeholder=t('findPh');}
let toastT;function toast(m){let e=$('toast');e.textContent=m;e.classList.add('show');clearTimeout(toastT);toastT=setTimeout(()=>e.classList.remove('show'),4000);}
async function post(path,data){let r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json','X-VI-YTM':'1'},body:JSON.stringify(data||{})});if(!r.ok)throw Error(await r.text());}
const fail=e=>toast(e.message);
const thumb=id=>id?'https://i.ytimg.com/vi/'+encodeURIComponent(id)+'/mqdefault.jpg':'';
function tab(n){['Mine','Find','Link'].forEach(k=>{$('tab'+k).classList.toggle('sel',k===n);$('pane'+k).classList.toggle('hidden',k!==n);});if(n==='Find')$('q').focus();}
$('tabMine').onclick=()=>tab('Mine');$('tabFind').onclick=()=>tab('Find');$('tabLink').onclick=()=>tab('Link');
const GO='<svg viewBox="0 0 24 24"><path d="M8 5v14l11-7z"/></svg>';let findN=0;
$('findForm').onsubmit=async e=>{e.preventDefault();let q=$('q').value.trim();if(!q)return;let n=++findN,box=$('results');$('findState').textContent=t('searching');$('findBtn').disabled=true;
 try{let r=await(await fetch('/api/search?q='+encodeURIComponent(q),{cache:'no-store'})).json();if(n!==findN)return;box.replaceChildren();$('findState').textContent=r.songs.length?'':(r.error||t('noResults'));
  r.songs.forEach(x=>{let li=document.createElement('li');let img=document.createElement('img');img.loading='lazy';img.referrerPolicy='no-referrer';img.src=thumb(x.id);let d=document.createElement('div');d.className='t';let b=document.createElement('b');b.textContent=x.title;let sp=document.createElement('span');sp.textContent=x.artist;d.append(b,sp);let g=document.createElement('i');g.className='go';g.innerHTML=GO;li.append(img,d,g);
   li.onclick=()=>post('/api/playnow',{id:x.id,title:x.title,artist:x.artist}).then(()=>toast(t('nowOn')+': '+x.title)).catch(fail);box.appendChild(li);});}
 catch(err){if(n===findN)$('findState').textContent=t('noResults');}finally{if(n===findN)$('findBtn').disabled=false;}};
$('load').onclick=()=>{let u=$('url').value.trim();if(u)post('/api/load',{url:u}).catch(fail);};
document.querySelectorAll('[data-action]').forEach(b=>b.onclick=()=>post('/api/action',{action:b.dataset.action}).catch(fail));
let playing=false;$('bPlay').onclick=()=>post('/api/action',{action:playing?'pause':'resume'}).catch(fail);
$('volume').oninput=e=>$('volumeText').textContent=e.target.value+'%';
$('volume').onchange=e=>post('/api/action',{action:'volume',value:+e.target.value}).catch(fail);
$('login').onclick=()=>post('/api/account/login').catch(fail);
$('copy').onclick=()=>{navigator.clipboard&&navigator.clipboard.writeText($('code').textContent).then(()=>{$('copy').textContent=t('copied');setTimeout(()=>$('copy').textContent=t('copy'),1500);});};
$('cancel').onclick=$('logout').onclick=e=>{if(e.currentTarget.id==='logout'&&!confirm(t('confirmOut')))return;post('/api/account/logout').then(()=>{$('playlists').replaceChildren();loaded=false;}).catch(fail);};
let loaded=false,current='';
async function playlists(){let box=$('playlists');box.textContent=t('loadingPl');try{let r=await(await fetch('/api/account/playlists',{cache:'no-store'})).json();box.replaceChildren();if(r.error)$('accError').textContent=r.error;
 if(!r.playlists.length)box.textContent=t('emptyPl');
 r.playlists.forEach(p=>{let d=document.createElement('div');d.className='tile';d.dataset.id=p.id;let img=document.createElement('img');img.loading='lazy';img.referrerPolicy='no-referrer';if(p.thumb)img.src=p.thumb;let b=document.createElement('b');b.textContent=p.title;let s=document.createElement('span');s.textContent=p.subtitle;let g=document.createElement('i');g.className='badge hidden';g.textContent=t('playing');d.append(img,g,b,s);
  d.onclick=()=>post('/api/load',{url:'https://music.youtube.com/playlist?list='+encodeURIComponent(p.id),name:p.title}).catch(fail);box.appendChild(d);});mark();loaded=true;}catch(e){box.textContent=t('noPl');}}
$('refresh').onclick=playlists;
function mark(){document.querySelectorAll('.tile').forEach(d=>{let on=current.includes('list='+d.dataset.id);d.classList.toggle('active',on);d.querySelector('.badge').classList.toggle('hidden',!on);});}
const PLAY='<path d="M8 5v14l11-7z"/>',PAUSE='<path d="M6 5h4v14H6zm8 0h4v14h-4z"/>';
let queueKey='',lastLang='',coverId='';
async function update(){try{let s=await(await fetch('/api/status',{cache:'no-store'})).json();
 if(s.lang&&s.lang!==lastLang){lastLang=LANG=s.lang;applyLang();queueKey='';if(loaded)playlists();}document.body.classList.add('ready');
 $('station').textContent=s.name||'YT Music';document.title=(s.name||'YT Music')+' · radio';
 let cur=s.queue[s.index];let has=!!(cur&&s.title);
 $('title').textContent=has?s.title:t('nothing');$('artist').textContent=has?(cur.artist||''):t('pick');
 let id=has?cur.id:'';if(id!==coverId){coverId=id;let u=thumb(id);$('cover').style.backgroundImage=u?'url("'+u+'")':'';$('bgart').style.backgroundImage=u?'url("'+u+'")':'';}
 $('state').textContent=s.state;$('error').textContent=s.error;
 playing=!s.paused&&!s.stopped&&s.queue.length>0;$('playIcon').innerHTML=playing?PAUSE:PLAY;
 $('pill').classList.toggle('on',!!s.game_ready);$('gameTxt').textContent=s.game_ready?t('connected'):t('waiting');
 current=s.url||'';mark();
 let a=s.account;$('accState').textContent=a.signed_in||a.code?'':a.state;$('accError').textContent=a.error;let flow=!a.signed_in&&!!a.code;
 $('out').classList.toggle('hidden',a.signed_in||flow);$('flow').classList.toggle('hidden',!flow);$('in').classList.toggle('hidden',!a.signed_in);
 if(flow){$('code').textContent=a.code;$('codeurl').textContent=a.url.replace(/^https?:\/\//,'');$('codeurl').href=a.url;}
 if(a.signed_in&&!loaded){loaded=true;playlists();}if(!a.signed_in)loaded=false;
 let vol=$('volume');if(document.activeElement!==vol){vol.value=s.volume;$('volumeText').textContent=s.volume+'%';}
 $('qCount').textContent=s.queue.length?s.queue.length+' '+t('songs'):'';
 let key=JSON.stringify([s.queue.length,s.queue[0]&&s.queue[0].id,s.index,LANG]);if(key!==queueKey){queueKey=key;let list=$('list');list.replaceChildren();s.queue.forEach((q,i)=>{let li=document.createElement('li');li.className=i===s.index?'cur':'';let img=document.createElement('img');img.loading='lazy';img.referrerPolicy='no-referrer';img.src=thumb(q.id);let d=document.createElement('div');d.className='t';let b=document.createElement('b');b.textContent=q.title;let sp=document.createElement('span');sp.textContent=q.artist||'';d.append(b,sp);li.append(img,d);li.onclick=()=>post('/api/action',{action:'play',value:i}).catch(fail);list.appendChild(li);});
  let c=list.querySelector('.cur');if(c&&$('queueBox').open)c.scrollIntoView({block:'nearest'});}
}catch(e){document.body.classList.add('ready');$('pill').classList.remove('on');$('gameTxt').textContent=t('offline');}setTimeout(update,1500);}
applyLang();update();setTimeout(()=>document.body.classList.add('ready'),1200);
</script></html>)HTML";
