// Interface web embarquée (une seule page, pensée pour le téléphone)
#pragma once
#include <Arduino.h>

static const char UI_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#1d1f23">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Tourelle">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon.png">
<link rel="icon" href="/icon.png">
<title>Tourelle laser</title>
<style>
:root{--bg:#1d1f23;--card:#282b31;--line:#3a3e46;--tx:#e8e9ec;--mut:#9aa0aa;--ac:#d9734a;--ok:#5fbf7f;--bad:#e06060}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:16px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;
 padding:env(safe-area-inset-top) 0 calc(64px + env(safe-area-inset-bottom)) 0}
header{display:flex;align-items:center;justify-content:space-between;padding:14px 16px 6px}
h1{font-size:19px;margin:0}
#chip{font-size:13px;color:var(--mut);text-align:right}
main{max-width:560px;margin:0 auto;padding:0 12px}
section{display:none}section.on{display:block}
.card{background:var(--card);border-radius:14px;padding:14px;margin:10px 0}
.card h2,summary{font-size:15px;margin:0 0 10px;color:var(--mut);font-weight:600}
details.card summary{cursor:pointer;margin:0}details.card[open] summary{margin-bottom:10px}
label{display:block;font-size:14px;color:var(--mut);margin:10px 0 4px}
.row{display:flex;gap:8px;align-items:center}.row>*{flex:1}.row>.fix{flex:0 0 auto}
input,select,button{font:inherit;color:var(--tx);background:#1f2227;border:1px solid var(--line);border-radius:10px;padding:10px;width:100%;min-height:44px}
input[type=range]{padding:0;border:0;background:none;accent-color:var(--ac);flex:1 1 auto;min-width:0}
input[type=checkbox]{width:22px;min-height:22px;height:22px;accent-color:var(--ac)}
button{cursor:pointer;font-weight:600}
button.pri{background:var(--ac);border-color:var(--ac);color:#fff}
button.bad{border-color:var(--bad);color:var(--bad)}
button.sm{width:auto;min-height:38px;padding:6px 10px;font-size:14px}
.cross{display:grid;grid-template-columns:repeat(5,1fr);gap:6px;max-width:330px;margin:12px auto 4px}.cross button{min-height:46px;padding:0;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
button.act{background:var(--ac);border-color:var(--ac);color:#fff}
output{flex:0 0 76px;text-align:right;white-space:nowrap;color:var(--tx);font-variant-numeric:tabular-nums}
canvas{width:100%;border-radius:10px;background:#15171a;touch-action:none;display:block}
small,.mut{color:var(--mut);font-size:13px}
p.hint{color:var(--mut);font-size:14px;margin:0 0 8px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#16181b;border-top:1px solid var(--line);padding-bottom:env(safe-area-inset-bottom)}
nav button{border:0;border-radius:0;background:none;color:var(--mut);font-size:12px;font-weight:500;min-height:60px;padding:6px 2px}
nav button.on{color:var(--ac)}
nav button b{display:block;font-size:20px;font-weight:400}
.days{display:flex;gap:4px}.days button{padding:0;min-height:36px;font-size:13px}
.big{font-size:30px;font-weight:700;font-variant-numeric:tabular-nums}
#wiz{display:none;background:#33291f;border:1px solid var(--ac);border-radius:14px;padding:14px;margin:10px 0}
#wiz.on{display:block}#wiz h2{margin:0 0 6px;font-size:17px;color:var(--tx)}#wiz p{margin:6px 0;font-size:15px}#wiz ol{margin:6px 0;padding-left:20px;font-size:15px}
#wstep{color:var(--ac);font-size:13px;font-weight:600}
.sch,.li{border-top:1px solid var(--line);padding-top:10px;margin-top:10px}.sch:first-child,.li:first-child{border:0;margin:0;padding:0}
</style></head><body>
<header><h1>Tourelle laser</h1><div id="chip">…</div></header>
<main>
<div id="wiz"><div id="wstep"></div><h2 id="wtitle"></h2><div id="wbody"></div>
 <div class="row" style="margin-top:10px"><button class="sm" id="wprev">Précédent</button><button class="sm pri" id="wnext">Suivant</button><button class="sm fix" id="wskip">Quitter</button></div></div>

<section id="t0" class="on">
 <div class="card"><h2>Jeu</h2>
  <div class="big" id="rem">Au repos</div><div class="mut" id="remSub">&nbsp;</div>
  <canvas id="map0" width="540" height="330" style="margin-top:8px"></canvas>
  <small>Vue de dessus, en mètres. Touchez pour viser. Cercle : la surface de jeu.</small>
  <label>Où jouer</label><select id="where"></select>
  <label>Taille de la surface de jeu</label><div class="row"><input type="range" min="0.5" max="4" step="0.25" data-k="playSize"><output data-u=" m"></output></div>
  <button id="shw" style="margin-top:8px">Montrer la surface au laser</button>
  <label>Style</label><select data-k="pattern" id="pat"></select>
  <label>Intensité</label><div class="row"><input type="range" min="10" max="100" step="5" data-k="intensity"><output data-u=" %"></output></div>
  <label>Durée</label><div class="row"><input type="range" min="0" max="12" step="1" id="dur"><output id="durO"></output></div>
  <div class="row" style="margin-top:14px"><button class="pri" id="go">Lancer</button><button class="bad" id="stop">Arrêter</button></div>
 </div>
 <div class="card"><h2>Visée manuelle</h2>
  <div class="row"><button id="las">Laser</button><button id="park">Repos</button></div>
  <label>Gauche / droite</label><div class="row"><input type="range" min="-90" max="90" id="pan"><output data-u="°"></output></div>
  <label>Bas / haut</label><div class="row"><input type="range" min="-90" max="30" id="tilt"><output data-u="°"></output></div>
  <div class="cross" data-m="aim"></div>
 </div>
 <div class="card"><h2>Prochain programme</h2><div id="next" class="mut">Aucun programme actif</div></div>
</section>

<section id="t1">
 <div class="card"><h2>Ma pièce</h2>
  <canvas id="mapR" width="540" height="360"></canvas>
  <div id="rm0">
   <small>Vue de dessus, en mètres. Touchez pour viser, ou utilisez la croix.</small>
   <div class="cross" data-m="aim"></div>
   <div class="row" style="margin-top:8px"><button id="las2">Laser</button></div>
   <div class="mut" id="zinfo" style="margin:10px 0 8px"></div>
   <div class="row"><button class="pri" id="rgo">Régler ma pièce</button><button id="ztrace">Montrer le contour</button></div>
  </div>
  <div id="rm1" style="display:none">
   <label id="rmn"></label>
   <p id="rmt" style="margin:4px 0 0"></p>
   <div class="cross" data-m="raw"></div>
   <small>Petite flèche : un petit pas. Double flèche : un grand pas.</small>
   <div class="row" style="margin-top:10px"><button class="pri" id="rok">C'est là</button></div>
   <div class="row" id="rsel" style="margin-top:8px;display:none"><button id="rins">Ajouter un angle après</button><button class="bad" id="rdel">Supprimer</button><button id="rdes">Désélectionner</button></div>
   <div class="row" style="margin-top:8px"><button id="rend">Enregistrer</button><button id="rnew">Tout refaire</button><button class="bad" id="rno">Annuler</button></div>
   <div class="row" style="margin-top:8px"><button id="las3">Laser</button></div>
  </div>
 </div>
 <div class="card"><h2>Endroits de jeu</h2>
  <p class="hint">Des endroits nommés où lancer un jeu. Visez l'endroit, puis « Placer ici ».</p>
  <div id="spots"></div>
 </div>
 <div class="card"><h2>Zones interdites</h2>
  <p class="hint">Rectangles où le laser se coupe pendant un jeu. Visez un coin : « Coin 1 ». Visez le coin opposé : « Coin 2 ».</p>
  <div id="forb"></div>
 </div>
</section>

<section id="t2">
 <div class="card"><h2>Programmes</h2><div id="sched"></div>
  <button id="sadd" style="margin-top:12px">Ajouter un programme</button>
  <small>Heure de la tourelle : <span id="clock">…</span></small>
 </div>
</section>

<section id="t3">
 <div class="card"><h2>Tourelle</h2>
  <label>Hauteur au-dessus du sol (m)</label><input type="number" min="0.3" max="4" step="0.05" data-k="height">
  <label>Puissance du laser</label><div class="row"><input type="range" min="5" max="100" step="5" data-k="laserPower"><output data-u=" %"></output></div>
  <label>Laser éteint et retour au repos après (minutes sans rien toucher, 0 = jamais)</label><input type="number" min="0" max="30" data-k="laserTimeout">
 </div>
 <div class="card"><h2>Mise à jour</h2>
  <div>Installée : <b id="ver">…</b> · Disponible : <b id="lat">…</b></div>
  <div class="mut" id="ust">…</div>
  <div class="row" style="margin-top:10px"><button id="uchk">Vérifier</button><button id="uinst">Installer</button></div>
  <small>Automatique chaque nuit. « Installer » force la réinstallation.</small>
 </div>
 <div class="card"><h2>Réseau</h2>
  <div class="mut" id="net">…</div>
  <label>Nom sur le réseau</label><input type="text" id="host" maxlength="32" autocapitalize="off" autocomplete="off">
  <small>Adresse : http://<span id="hostx">…</span>.local</small>
  <label>Fuseau horaire</label><select id="tzs"><option value="CET-1CEST,M3.5.0,M10.5.0/3">Europe/Paris</option><option value="GMT0BST,M3.5.0/1,M10.5.0">Europe/Londres</option><option value="UTC0">UTC</option><option value="EST5EDT,M3.2.0,M11.1.0">Amérique/New York</option><option value="">Autre (POSIX)…</option></select>
  <input type="text" id="tz" style="margin-top:8px;display:none" placeholder="CET-1CEST,M3.5.0,M10.5.0/3">
  <button id="nsave" style="margin-top:10px">Enregistrer et redémarrer</button>
  <details style="margin-top:12px"><summary>Changer de Wi-Fi</summary>
   <input type="text" id="ssid" placeholder="Nom du réseau" autocapitalize="off"><input type="password" id="wpass" placeholder="Mot de passe" style="margin-top:8px">
   <button id="wsave" style="margin-top:10px">Changer et redémarrer</button>
  </details>
 </div>
 <details class="card" id="calib"><summary>Calibration des servos</summary>
  <p class="hint">À faire une fois, au montage.</p>
  <button id="cal">Servos au neutre</button>
  <small>Pour monter les palonniers : activez, débranchez l'USB sans désactiver, montez fourche droit devant et tête à 45° vers le bas, rebranchez.</small>
 </details>
 <div class="card"><h2>Maintenance</h2>
  <button id="wgo">Relancer le guide de mise en route</button>
  <button id="rb" style="margin-top:8px">Redémarrer</button>
  <button id="fac" class="bad" style="margin-top:8px">Réinitialisation d'usine</button>
  <small>Efface tous les réglages, les zones, les programmes et le Wi-Fi.</small>
 </div>
</section>
</main>

<nav>
 <button data-t="0" class="on"><b>&#9654;</b>Jeu</button><button data-t="1"><b>&#9634;</b>Zones</button>
 <button data-t="2"><b>&#9719;</b>Programmes</button><button data-t="3"><b>&#9881;</b>Réglages</button>
</nav>

<script>
const P=["Proie","Calme","Nerveux","Cache-cache"],D=["L","M","M","J","V","S","D"],DN=["lun.","mar.","mer.","jeu.","ven.","sam.","dim."];
const DUR=[10,20,30,45,60,90,120,180,240,300,420,600,900];
let C={},S={},aimT=0,aimAt=0,drag=false,rm=null,cl=[0,0];
const $=q=>document.querySelector(q),$$=q=>document.querySelectorAll(q);
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const fmtD=s=>s<60?s+' s':(s%60?Math.floor(s/60)+' min '+s%60+' s':s/60+' min');
const durI=s=>{let b=0;DUR.forEach((v,i)=>{if(Math.abs(v-s)<Math.abs(DUR[b]-s))b=i});return b};
const spotName=i=>(C.spotNames&&C.spotNames[i-1])||('Endroit '+i);
async function api(p,b,ms){try{const o=b===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)};
 if(ms){const c=new AbortController();o.signal=c.signal;setTimeout(()=>c.abort(),ms)}
 const r=await fetch('/api/'+p,o);return await r.json()}catch(e){return null}}
// Ordre de visée : s'il reste sans réponse, on le renvoie une fois, sauf si un ordre plus récent est parti.
// Un ordre donne la position à atteindre : le renvoyer ne fait pas bouger deux fois.
let seq=0;
async function send(p,b){const n=++seq;let r=await api(p,b,1500);if(!r&&n==seq)r=await api(p,b,1500);return r}
function outs(){$$('input[type=range]').forEach(e=>{const o=e.parentNode.querySelector('output');if(o&&o.id!='durO')o.textContent=e.value+(o.dataset.u||'')});$('#durO').textContent=fmtD(DUR[+$('#dur').value])}
// Rectangle englobant la zone autorisée, et fenêtre de la carte
function bbox(){const n=C.zone.length/2;if(n>=3){let a=[1e9,-1e9,1e9,-1e9];for(let i=0;i<n;i++){const p=C.zone[2*i],t=C.zone[2*i+1];a=[Math.min(a[0],p),Math.max(a[1],p),Math.min(a[2],t),Math.max(a[3],t)]}return a}
 return[Math.min(C.rect[0],C.rect[1]),Math.max(C.rect[0],C.rect[1]),Math.min(C.rect[2],C.rect[3]),Math.max(C.rect[2],C.rect[3])]}
function limits(){let a=[90,-90,30,-90];outline().forEach(q=>{a=[Math.min(a[0],q[0]),Math.max(a[1],q[0]),Math.min(a[2],q[1]),Math.max(a[3],q[1])]});
 $('#pan').min=Math.max(-90,Math.floor(a[0]-5));$('#pan').max=Math.min(90,Math.ceil(a[1]+5));$('#tilt').min=Math.max(-90,Math.floor(a[2]-5));$('#tilt').max=Math.min(30,Math.ceil(a[3]+5))}
function fill(){
 $$('[data-k]').forEach(e=>{const v=C[e.dataset.k];if(v===undefined)return;if(e.type=='checkbox')e.checked=v;else e.value=v});
 $('#dur').value=durI(C.duration);
 $('#host').value=C.host;$('#hostx').textContent=C.host;$('#ssid').value=C.wifiSsid;
 const o=[...$('#tzs').options].find(o=>o.value==C.tz);$('#tzs').value=o?C.tz:'';$('#tz').value=C.tz;$('#tz').style.display=o?'none':'block';
 wheres($('#where'),true);$('#where').value=C.where;limits();outs();sched();forb();spots();
}
async function save(o){const r=await api('config',o);if(r&&r.rect){C=r;limits();nextSched()}else alert('Non enregistré : la tourelle n\'a pas répondu. Réessayez.')}
function pats(sel,rnd){sel.innerHTML=(rnd?'<option value="-1">Au hasard</option>':'')+P.map((n,i)=>`<option value="${i}">${n}</option>`).join('')}
function wheres(sel,aim){let h='<option value="-1">Au hasard, dans la zone autorisée</option><option value="0">Au centre de la zone autorisée</option>';
 for(let i=1;i<=4;i++)if(C.spotMask>>(i-1)&1)h+=`<option value="${i}">${esc(spotName(i))}</option>`;
 if(aim)h+='<option value="9">Là où vise la tourelle</option>';sel.innerHTML=h}
function durs(sel){sel.innerHTML=DUR.map(v=>`<option value="${v}">${fmtD(v)}</option>`).join('')}
// Endroits de jeu
function spots(){const h=$('#spots');h.innerHTML='';for(let i=1;i<=4;i++){const on=C.spotMask>>(i-1)&1,d=document.createElement('div');d.className='li';
 d.innerHTML=`<input type="text" maxlength="16" placeholder="Nom (ex. Tapis du salon)" value="${esc((C.spotNames&&C.spotNames[i-1])||'')}"><div class="row" style="margin-top:6px"><button class="sm ${on?'act':''}" data-o="set">${on?'Replacer ici':'Placer ici'}</button>${on?'<button class="sm" data-o="go">Y aller</button>':''}<button class="sm bad" data-o="clear">Effacer</button></div>`;
 const upd=r=>{if(r&&r.rect){C=r;spots();wheres($('#where'),true);$('#where').value=C.where;sched();redraw()}};
 d.querySelector('input').onchange=async e=>upd(await api('spot',{i,op:'name',name:e.target.value}));
 d.onclick=async e=>{const o=e.target.dataset.o;if(!o)return;if(o=='go'){aimT=0;aim(C.spots[2*i-2],C.spots[2*i-1]);redraw();return}upd(await api('spot',{i,op:o}))};h.appendChild(d)}}
// Programmes
let scT=0;
function sched(){
 const h=$('#sched');h.innerHTML='';
 C.sched.forEach((s,i)=>{
  const d=document.createElement('div');d.className='sch';
  d.innerHTML=`<div class="row"><input class="fix" type="checkbox" ${s.on?'checked':''} data-f="on"><input type="time" value="${String(s.hour).padStart(2,'0')}:${String(s.minute).padStart(2,'0')}" data-f="time"><button class="sm bad fix" data-f="del">Suppr.</button></div>
  <div class="days" style="margin-top:8px">${D.map((n,j)=>`<button class="${s.days>>j&1?'act':''}" data-d="${j}">${n}</button>`).join('')}</div>
  <div class="row" style="margin-top:8px"><div><label>Style</label><select data-f="pattern"></select></div><div><label>Durée</label><select data-f="duration"></select></div></div>
  <div class="row"><div><label>Où jouer</label><select data-f="where"></select></div><div><label>Surface (m, 0 = comme Jeu)</label><input type="number" min="0" max="4" step="0.25" value="${s.size||0}" data-f="size"></div></div>
  <div class="row"><div><label>Intensité (%)</label><input type="number" min="10" max="100" step="5" value="${s.intensity}" data-f="intensity"></div><div><label>Départ décalé au hasard, jusqu'à (min)</label><input type="number" min="0" max="120" value="${s.jitter}" data-f="jitter"></div></div>`;
  const q=f=>d.querySelector(`select[data-f=${f}]`);pats(q('pattern'),true);q('pattern').value=s.pattern;durs(q('duration'));q('duration').value=DUR[durI(s.duration)];wheres(q('where'),false);q('where').value=s.where||0;
  // C.sched est remplacé à chaque enregistrement : on modifie toujours le programme i de la liste actuelle
  // Enregistré dès la saisie (après une courte pause), sans attendre qu'on quitte le champ
  const chg=e=>{const f=e.target.dataset.f,s=C.sched[i];if(!f||f=='del'||!s)return;
   if(f=='on')s.on=e.target.checked;else if(f=='time'){if(!e.target.value)return;const[a,b]=e.target.value.split(':');s.hour=+a||0;s.minute=+b||0}else{if(e.target.value==='')return;s[f]=+e.target.value}
   clearTimeout(scT);if(e.type=='change')save({sched:C.sched});else scT=setTimeout(()=>save({sched:C.sched}),700)};
  d.addEventListener('input',chg);d.addEventListener('change',chg);
  d.addEventListener('click',e=>{const t=e.target;
   if(t.dataset.d!==undefined){const s=C.sched[i];s.days^=1<<+t.dataset.d;t.classList.toggle('act');save({sched:C.sched})}
   else if(t.dataset.f=='del'){C.sched.splice(i,1);save({sched:C.sched}).then(sched)}});
  h.appendChild(d)});
 if(!C.sched.length)h.innerHTML='<div class="mut">Aucun programme pour l\'instant.</div>';
}
$('#sadd').onclick=()=>{if(C.sched.length>=12)return;C.sched.push({on:true,days:127,hour:18,minute:0,pattern:-1,intensity:50,duration:120,jitter:0,size:0,where:-1});save({sched:C.sched}).then(sched)};
function nextSched(){
 if(!C.sched||!S.time)return;
 const [hh,mm]=S.time.split(':').map(Number),now=S.wday*1440+hh*60+mm;let best=null;
 C.sched.forEach(s=>{if(!s.on)return;for(let j=0;j<7;j++){if(!(s.days>>j&1))continue;let t=j*1440+s.hour*60+s.minute;if(t<=now)t+=10080;if(!best||t<best.t)best={t,s,j}}});
 const m=best?best.t-now:0,dans=m<60?`${m} min`:m<1440?`${Math.floor(m/60)} h ${String(m%60).padStart(2,'0')}`:`${Math.floor(m/1440)} j ${Math.floor(m%1440/60)} h`;
 $('#next').textContent=best?`${DN[best.j]} à ${String(best.s.hour).padStart(2,'0')}:${String(best.s.minute).padStart(2,'0')}, dans ${dans} — ${best.s.pattern<0?'au hasard':P[best.s.pattern]}, ${fmtD(best.s.duration)}`:'Aucun programme actif';
}
// Zones interdites
function forb(){
 const h=$('#forb');h.innerHTML='';
 for(let i=0;i<4;i++){const a=C.forbMask>>i&1,b=C.forbMask>>(i+4)&1;
  const d=document.createElement('div');d.className='row';d.style.marginTop='8px';
  d.innerHTML=`<span class="fix" style="width:74px">Zone ${i+1}<br><small>${a&&b?'active':(a||b?'1 coin':'vide')}</small></span><button class="sm ${a?'act':''}" data-o="a">Coin 1</button><button class="sm ${b?'act':''}" data-o="b">Coin 2</button><button class="sm bad" data-o="clear">Effacer</button>`;
  d.onclick=async e=>{const o=e.target.dataset.o;if(!o)return;const r=await api('forbid',{i,op:o});if(r){C=r;forb()}};
  h.appendChild(d)}
}
// Centre du jeu pour le choix en cours, ou null (au hasard)
function centre(){if(S.playing&&S.centerPan!==undefined)return[S.centerPan,S.centerTilt];const w=+$('#where').value,b=bbox();
 if(w==-1)return null;if(w==9)return[S.pan,Math.min(S.tilt,-3)];if(w>=1&&w<=4&&(C.spotMask>>(w-1)&1))return[C.spots[2*w-2],C.spots[2*w-1]];
 const n=C.zone.length/2;if(n>=3){let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(let i=0;i<n;i++){const q=a2f(C.zone[2*i],C.zone[2*i+1]);x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])}
  const a=f2a((x0+x1)/2,(y0+y1)/2);return[a[0],Math.min(a[1],-3)]}
 return[(b[0]+b[1])/2,Math.min((b[2]+b[3])/2,-3)]}
// Conversion angles <-> sol (mètres). Repère au sol : x vers la droite, y vers l'avant, tourelle en (0,0).
const KD=Math.PI/180;
function a2f(p,t){const h=C.height||2,d=Math.min(h/Math.tan(-Math.min(t,-4)*KD),12);return[d*Math.sin(p*KD),d*Math.cos(p*KD)]}
function f2a(x,y){const h=C.height||2;return[Math.atan2(x,y)/KD,-Math.atan2(h,Math.max(Math.hypot(x,y),0.01))/KD]}
// Suite de points (en angles) le long d'un contour fermé. sol : les côtés sont des droites au sol
// (les murs d'une pièce) ; sinon des droites en angles, qui sont courbes au sol.
function seg(pts,n,sol){const o=[];for(let i=0;i<pts.length;i++){let a=pts[i],b=pts[(i+1)%pts.length];if(sol){a=a2f(a[0],a[1]);b=a2f(b[0],b[1])}
 for(let j=0;j<n;j++){const x=a[0]+(b[0]-a[0])*j/n,y=a[1]+(b[1]-a[1])*j/n;o.push(sol?f2a(x,y):[x,y])}}return o}
function outline(){const n=C.zone.length/2;if(n>=3){const q=[];for(let i=0;i<n;i++)q.push([C.zone[2*i],C.zone[2*i+1]]);return seg(q,10,true)}
 const b=bbox();return seg([[b[0],b[2]],[b[1],b[2]],[b[1],b[3]],[b[0],b[3]]],12)}
// Carte : vue de dessus en mètres, cadrée sur la zone autorisée ; o.disk : surface de jeu.
// Course réelle de la tourelle, arrondie vers l'intérieur au quart de degré
function lim(){const l=C.lim||[-90,90,-90,30];return[Math.ceil(l[0]*4)/4,Math.floor(l[1]*4)/4,Math.ceil(l[2]*4)/4,Math.floor(l[3]*4)/4]}
function draw(cv,o){
 const g=cv.getContext('2d'),W=cv.width,H=cv.height;let PX;
 g.clearRect(0,0,W,H);g.lineWidth=1;g.font='13px system-ui';
 {
  const f=outline().map(q=>a2f(q[0],q[1]));
  let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
  f.forEach(q=>{x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])});
  const m=0.25,sc=Math.min(W/(x1-x0+2*m),H/(y1-y0+2*m)),xm=(x0+x1)/2,ym=y0-m+H/2/sc;
  cv._plan={sc,xm,ym};
  const FX=(x,y)=>[W/2+(x-xm)*sc,H/2-(y-ym)*sc];
  PX=(p,t)=>{const q=a2f(p,t);return FX(q[0],q[1])};
  // Quadrillage d'un mètre
  g.strokeStyle='#30343b';
  for(let x=Math.floor(xm-W/2/sc);x<=xm+W/2/sc;x++){const X=FX(x,0)[0];g.beginPath();g.moveTo(X,0);g.lineTo(X,H);g.stroke()}
  for(let y=Math.floor(ym-H/2/sc);y<=ym+H/2/sc;y++){const Y=FX(0,y)[1];g.beginPath();g.moveTo(0,Y);g.lineTo(W,Y);g.stroke()}
  // Échelle, et la tourelle si elle est dans le cadre
  g.strokeStyle='#9aa0aa';g.lineWidth=2;g.beginPath();g.moveTo(10,H-12);g.lineTo(10+sc,H-12);g.stroke();
  g.fillStyle='#9aa0aa';g.fillText('1 m',10+sc/2-10,H-18);
  const T=FX(0,0);if(T[0]>-10&&T[0]<W+10&&T[1]>-10&&T[1]<H+10){g.fillStyle='#9aa0aa';g.beginPath();g.moveTo(T[0],T[1]-9);g.lineTo(T[0]+8,T[1]+6);g.lineTo(T[0]-8,T[1]+6);g.closePath();g.fill();g.fillText('tourelle',T[0]+12,Math.min(T[1]+4,H-30))}
  g.lineWidth=1;
 }
 const path=pts=>{g.beginPath();pts.forEach((q,i)=>{const c=PX(q[0],q[1]);i?g.lineTo(c[0],c[1]):g.moveTo(c[0],c[1])});g.closePath()};
 // Zone autorisée
 g.strokeStyle='#5fbf7f';g.fillStyle='rgba(95,191,127,.12)';g.lineWidth=2;path(outline());g.fill();g.stroke();
 const n=C.zone.length/2;
 if(n>0&&n<3){g.fillStyle='#5fbf7f';for(let i=0;i<n;i++){const c=PX(C.zone[2*i],C.zone[2*i+1]);g.beginPath();g.arc(c[0],c[1],4,0,7);g.fill()}}
 // Zones interdites
 g.strokeStyle='#e06060';g.fillStyle='rgba(224,96,96,.28)';
 for(let i=0;i<4;i++)if((C.forbMask>>i&1)&&(C.forbMask>>(i+4)&1)){const q=C.forb.slice(4*i,4*i+4),a=Math.min(q[0],q[2]),b=Math.max(q[0],q[2]),c=Math.min(q[1],q[3]),d=Math.max(q[1],q[3]);
  path(seg([[a,c],[b,c],[b,d],[a,d]],8));g.fill();g.stroke()}
 // Surface de jeu : un vrai cercle, puisque la vue est en mètres
 if(o.disk&&cv._plan){const c=centre();if(c){const q=a2f(c[0],c[1]),P=cv._plan,x=W/2+(q[0]-P.xm)*P.sc,y=H/2-(q[1]-P.ym)*P.sc;
  g.strokeStyle='#d9734a';g.fillStyle='rgba(217,115,74,.15)';g.lineWidth=2;g.setLineDash([6,4]);g.beginPath();g.arc(x,y,C.playSize/2*P.sc,0,7);g.fill();g.stroke();g.setLineDash([])}}
 // Endroits de jeu
 g.font='12px system-ui';
 for(let i=1;i<=4;i++)if(C.spotMask>>(i-1)&1){const c=PX(C.spots[2*i-2],C.spots[2*i-1]),x=c[0],y=c[1];
  g.fillStyle='#d9734a';g.beginPath();g.moveTo(x,y-6);g.lineTo(x+6,y);g.lineTo(x,y+6);g.lineTo(x-6,y);g.closePath();g.fill();
  g.fillStyle='#e8e9ec';g.fillText(spotName(i),Math.min(x+9,W-90),y+4)}
 // Visée actuelle
 if(S.pan!==undefined){const c=PX(S.pan,S.tilt);g.beginPath();g.arc(c[0],c[1],7,0,7);g.fillStyle=S.laser?'#ff4030':'#9aa0aa';g.fill();g.strokeStyle='#fff';g.lineWidth=1.5;g.stroke()}
}
function redraw(){if(!C.rect)return;draw($('#map0'),{disk:true});rm?drawRoom():draw($('#mapR'),{})}
function aim(p,t){const n=Date.now();aimAt=n;S.pan=+p;S.tilt=+t;$('#pan').value=p;$('#tilt').value=t;outs();if(n-aimT<120)return;aimT=n;send('aim',{pan:+p,tilt:+t})}
function mapAim(e,cv){const r=cv.getBoundingClientRect(),fx=(e.clientX-r.left)/r.width,fy=(e.clientY-r.top)/r.height;let p,t;
 {const P=cv._plan,q=f2a(P.xm+(fx-.5)*cv.width/P.sc,Math.max(P.ym-(fy-.5)*cv.height/P.sc,0.02));p=q[0];t=q[1]}
 const L=lim();
 p=Math.max(L[0],Math.min(L[1],Math.round(p*4)/4));t=Math.max(L[2],Math.min(L[3],Math.round(t*4)/4));
 S.pan=p;S.tilt=t;aim(p,t);redraw()}
// Montre la surface de jeu au laser : il en fait vite le tour pendant 1,5 s
const show=()=>{if(!S.playing&&+$('#where').value!=-1)api('surface',{where:+$('#where').value,size:C.playSize})};
// Fin d'une visée : on envoie la position finale
async function aimEnd(){aimT=0;await send('aim',{pan:S.pan,tilt:S.tilt})}
// Toucher une carte vise l'endroit touché (sauf « Ma pièce » pendant son réglage : on y sélectionne un point)
['#map0','#mapR'].forEach(q=>{const cv=$(q);cv.addEventListener('pointerdown',e=>{if(rm)return;drag=q;mapAim(e,cv)});cv.addEventListener('pointermove',e=>{if(drag==q)mapAim(e,cv)})});
addEventListener('pointerup',()=>{if(drag&&drag!='nu'){const m0=drag=='#map0';drag=false;aimEnd(m0)}});
['pan','tilt'].forEach(k=>{$('#'+k).addEventListener('input',()=>aim($('#pan').value,$('#tilt').value));$('#'+k).addEventListener('change',()=>aimEnd(true))});
// État
let pollAt=0;
async function poll(){pollAt=Date.now();
 const s=await api('state');if(!s){$('#chip').textContent='Hors ligne';return}if(Date.now()-aimAt<2500&&S.pan!==undefined){s.pan=S.pan;s.tilt=S.tilt}S=s;
 $('#chip').innerHTML=(s.playing?'En jeu':s.calib||s.raw?'Calibration':s.tracing?'Tracé du contour':'Au repos')+'<br>'+(s.time||'heure inconnue');
 $('#rem').textContent=s.playing?`${Math.floor(s.remaining/60)}:${String(s.remaining%60).padStart(2,'0')}`:'Au repos';
 $('#remSub').textContent=s.playing?P[s.pattern]:'\u00a0';
 ['#las','#las2','#las3'].forEach(q=>{$(q).classList.toggle('act',s.laser);$(q).textContent=s.laser?'Laser allumé':'Laser éteint'});
 $('#cal').classList.toggle('act',s.calib);$('#cal').textContent=s.calib?'Servos au neutre : actif':'Servos au neutre';
 if(!drag&&document.activeElement!=$('#pan')&&document.activeElement!=$('#tilt')){$('#pan').value=Math.round(s.pan);$('#tilt').value=Math.round(s.tilt);outs()}
 $('#ver').textContent=s.version;$('#lat').textContent=s.latest||'—';$('#ust').textContent=s.updStatus;
 $('#net').textContent=`${s.ssid} · ${s.ip} · ${s.rssi} dBm`;$('#clock').textContent=s.time?DN[s.wday]+' '+s.time:'pas encore synchronisée';
 const n=C.zone?C.zone.length/2:0;$('#zinfo').textContent=n>=3?`Pièce réglée : ${n} angles`:'Pièce pas encore réglée';
 if(!drag)redraw();nextSched();
}
// Actions
document.addEventListener('input',()=>{outs();redraw()});
document.addEventListener('change',e=>{const k=e.target.dataset.k;if(!k)return;save({[k]:e.target.type=='checkbox'?e.target.checked:+e.target.value}).then(()=>{redraw();if(k=='playSize')show()})});
$('#where').onchange=()=>save({where:+$('#where').value}).then(redraw);
$('#shw').onclick=show;
$('#dur').onchange=()=>save({duration:DUR[+$('#dur').value]});
$('#go').onclick=()=>api('play',{pattern:+$('#pat').value,intensity:C.intensity,duration:DUR[+$('#dur').value],size:C.playSize,where:+$('#where').value}).then(poll);
$('#stop').onclick=$('#park').onclick=()=>api('stop',{}).then(poll);
$('#las').onclick=$('#las2').onclick=$('#las3').onclick=()=>api('laser',{on:!S.laser}).then(poll);
// Croix de visée : par direction, un petit pas (0,5°) et un grand (5°). Maintenu, le pas se répète.
const ST=[.5,5];let crT=0;
function aimStep(dp,dt){const L=lim(),r=v=>Math.round(v*2)/2;aimT=0;aim(Math.max(L[0],Math.min(L[1],r(S.pan+dp))),Math.max(L[2],Math.min(L[3],r(S.tilt+dt))));redraw()}
// Réglage de la pièce : les servos sont pilotés directement (niveaux, 1 = 90°)
function rawStep(dp,dt){const c=v=>Math.max(-1,Math.min(1,v));
 cl=[c(cl[0]+dp/90*(Math.sign(C.calPan[1]-C.calPan[0])||1)),c(cl[1]+dt/90*(Math.sign(C.calTilt[1]-C.calTilt[0])||1))];send('raw',{pan:cl[0],tilt:cl[1]});drawRoom()}
$$('.cross').forEach(c=>{const raw=c.dataset.m=='raw';
 [[0,1,1,3,1,'\u25B2'],[0,1,0,3,2,'\u25B2'],[-1,0,1,1,3,'\u25C0'],[-1,0,0,2,3,'\u25C0'],[1,0,0,4,3,'\u25B6'],[1,0,1,5,3,'\u25B6'],[0,-1,0,3,4,'\u25BC'],[0,-1,1,3,5,'\u25BC']].forEach(([dx,dy,big,col,row,ch])=>{
  const b=document.createElement('button');b.textContent=big?ch+ch:ch;b.style.gridColumn=col;b.style.gridRow=row;
  const go=()=>(raw?rawStep:aimStep)(dx*ST[big],dy*ST[big]);
  b.addEventListener('pointerdown',e=>{e.preventDefault();try{b.setPointerCapture(e.pointerId)}catch(x){}clearTimeout(crT);drag='nu';go();const again=()=>{go();crT=setTimeout(again,big?300:150)};crT=setTimeout(again,500)});
  ['pointerup','pointercancel','lostpointercapture'].forEach(ev=>b.addEventListener(ev,()=>{if(drag=='nu'){clearTimeout(crT);drag=false}}));
  b.addEventListener('contextmenu',e=>e.preventDefault());
  c.appendChild(b)})});
$('#cal').onclick=()=>api('calib',{on:!S.calib}).then(poll);
// Ma pièce : le pied du meuble, puis les angles de la pièce. Elle se dessine à chaque point validé.
// Chaque point se reprend : on le touche sur le dessin, le laser y va, puis on le déplace, on le
// supprime ou on insère un angle après lui. rm.sel : -1 = pied du meuble, 0.. = angle, null = aucun.
const RT=[['Pied du meuble','Amenez le point au sol, au pied du meuble, juste sous la tourelle, puis « C\'est là ».'],
 ['Pile à gauche de la tourelle','Amenez le point au pied du mur, pile à gauche de la tourelle : sur la même ligne que le pied du meuble.'],
 ['Pile à droite de la tourelle','Même chose à droite : au pied du mur, sur la même ligne que le pied du meuble.'],
 ['Angle suivant','Continuez le tour de la pièce, angle après angle, toujours au sol. Pour corriger un point, touchez-le sur le dessin.'],
 ['8 angles, c\'est le maximum','Touchez un point sur le dessin pour le corriger, ou enregistrez.']];
// Niveaux des servos -> sol en mètres, pendant le réglage : les points 1 et 2 sont à -90° et +90°
function l2f(l){const d=rm.down||cl,sT=C.calTilt[1]-C.calTilt[0],sP=Math.sign(C.calPan[1]-C.calPan[0])||1;
 const P=rm.pts,p=P.length>1?-90+(l[0]-P[0][0])/(P[1][0]-P[0][0])*180:P.length?-90+(l[0]-P[0][0])/sP*90:(l[0]-d[0])/sP*90;
 return a2f(p,-90+(l[1]-d[1])/sT*90)}
// La pièce déjà enregistrée, remise en niveaux de servo pour être reprise point par point
function roomLoad(){const n=C.zone.length/2,lp=p=>C.calPan[0]+(p+90)/180*(C.calPan[1]-C.calPan[0]),lt=t=>C.calTilt[0]+(t+90)/90*(C.calTilt[1]-C.calTilt[0]);
 const r={down:null,pts:[],sel:null,px:[]};if(n>=3){r.down=[lp(0),lt(-90)];for(let i=0;i<n;i++)r.pts.push([lp(C.zone[2*i]),lt(C.zone[2*i+1])])}return r}
function drawRoom(){const cv=$('#mapR'),g=cv.getContext('2d'),W=cv.width,H=cv.height;g.clearRect(0,0,W,H);
 let P=rm.pts.map(l2f),A=l2f(cl);
 let x0=-.5,x1=.5,y0=-.5,y1=.5;P.concat([A]).forEach(q=>{x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])});
 const m=.4,sc=Math.min(W/(x1-x0+2*m),H/(y1-y0+2*m)),F=q=>[W/2+(q[0]-(x0+x1)/2)*sc,H/2-(q[1]-(y0+y1)/2)*sc];
 g.lineWidth=1;g.strokeStyle='#30343b';
 for(let x=Math.floor(x0-m);x<=x1+m;x++){const X=F([x,0])[0];g.beginPath();g.moveTo(X,0);g.lineTo(X,H);g.stroke()}
 for(let y=Math.floor(y0-m);y<=y1+m;y++){const Y=F([0,y])[1];g.beginPath();g.moveTo(0,Y);g.lineTo(W,Y);g.stroke()}
 g.font='13px system-ui';g.strokeStyle='#9aa0aa';g.fillStyle='#9aa0aa';g.lineWidth=2;g.beginPath();g.moveTo(10,H-12);g.lineTo(10+sc,H-12);g.stroke();g.fillText('1 m',10+sc/2-10,H-18);
 const T=F([0,0]);g.beginPath();g.moveTo(T[0],T[1]-9);g.lineTo(T[0]+8,T[1]+6);g.lineTo(T[0]-8,T[1]+6);g.closePath();g.fill();
 g.fillText(rm.down?'tourelle, pied du meuble':'tourelle',T[0]+16,T[1]+4);
 rm.px=[];
 if(rm.down){rm.px.push([-1,T[0],T[1]]);g.strokeStyle=rm.sel===-1?'#d9734a':'#5fbf7f';g.lineWidth=rm.sel===-1?3:2;g.strokeRect(T[0]-13,T[1]-14,26,26)}
 if(P.length){g.strokeStyle='#5fbf7f';g.lineWidth=2;g.fillStyle='rgba(95,191,127,.12)';g.beginPath();P.forEach((q,i)=>{const c=F(q);i?g.lineTo(c[0],c[1]):g.moveTo(c[0],c[1])});
  if(P.length>2){g.closePath();g.fill()}g.stroke();
  P.forEach((q,i)=>{const c=F(q),on=rm.sel===i;rm.px.push([i,c[0],c[1]]);g.fillStyle=on?'#d9734a':'#5fbf7f';g.beginPath();g.arc(c[0],c[1],on?8:5,0,7);g.fill();g.fillText(i+1,c[0]+10,c[1]-7)})}
 const a=F(A);g.beginPath();g.arc(a[0],a[1],6,0,7);g.fillStyle='#ff4030';g.fill();g.strokeStyle='#fff';g.lineWidth=1.5;g.stroke()}
function rshow(){const on=!!rm;$('#rm0').style.display=on?'none':'';$('#rm1').style.display=on?'':'none';if(!on){redraw();return}
 const n=(rm.down?1:0)+rm.pts.length,sel=rm.sel;let t;
 if(sel===-1)t=['Pied du meuble sélectionné','Replacez le point au pied du meuble avec la croix, puis « Placer ici ».'];
 else if(sel!==null)t=[`Angle ${sel+1} sélectionné`,'Le laser est dessus. Déplacez-le avec la croix puis « Placer ici », ou choisissez ci-dessous.'];
 else if(rm.pts.length>=3&&rm.pts.length<8)t=[`Pièce : ${rm.pts.length} angles`,'Touchez un point sur le dessin pour le corriger. Pour ajouter un angle à la fin du tour, visez-le puis « C\'est là ».'];
 else{t=RT[rm.pts.length>=8?4:Math.min(n,3)];t=[`Point ${Math.min(n+1,9)} : ${t[0]}`,t[1]]}
 $('#rmn').textContent=t[0];$('#rmt').textContent=t[1];
 $('#rok').textContent=sel===null?'C\'est là':'Placer ici';$('#rok').disabled=sel===null&&rm.pts.length>=8;
 $('#rsel').style.display=sel===null?'none':'';$('#rins').disabled=sel===null||sel<0||rm.pts.length>=8;$('#rdel').disabled=sel===null||sel<2;
 $('#rend').disabled=!rm.down||rm.pts.length<3;drawRoom()}
const rawGo=()=>send('raw',{pan:cl[0],tilt:cl[1]});
$('#rgo').onclick=async()=>{const s=await api('state')||S;cl=[s.lvPan||0,s.lvTilt||0];rm=roomLoad();await api('laser',{on:true});await rawGo();rshow();poll()};
$('#rok').onclick=()=>{const k=rm.sel;if(k===-1||!rm.down)rm.down=cl.slice();else if(k!==null)rm.pts[k]=cl.slice();else rm.pts.push(cl.slice());rm.sel=null;rshow()};
$('#rins').onclick=()=>{rm.pts.splice(rm.sel+1,0,cl.slice());rm.sel=null;rshow()};
$('#rdel').onclick=()=>{rm.pts.splice(rm.sel,1);rm.sel=null;rshow()};
$('#rdes').onclick=()=>{rm.sel=null;rshow()};
$('#rnew').onclick=()=>{if(confirm('Effacer tous les points et recommencer la pièce ?')){rm={down:null,pts:[],sel:null,px:[]};rshow()}};
// Toucher un point du dessin le sélectionne, et le laser y va
$('#mapR').addEventListener('pointerdown',e=>{if(!rm)return;const cv=$('#mapR'),r=cv.getBoundingClientRect(),x=(e.clientX-r.left)*cv.width/r.width,y=(e.clientY-r.top)*cv.height/r.height;
 let best=null,bd=34*34;rm.px.forEach(q=>{const d=(q[1]-x)**2+(q[2]-y)**2;if(d<bd||(d==bd&&q[0]>=0)){bd=d;best=q[0]}});
 if(best===null)return;rm.sel=best;cl=(best<0?rm.down:rm.pts[best]).slice();rawGo();rshow()});
$('#rend').onclick=async()=>{const r=await api('room',{down:rm.down,pts:rm.pts});if(!r||r.error){alert(r?r.error+'.':'Tourelle injoignable.');return}
 C=r;rm=null;limits();await api('stop',{});rshow();poll()};
$('#rno').onclick=async()=>{rm=null;await api('stop',{});rshow();poll()};
const zone=op=>async()=>{const r=await api('zone',{op});if(r&&r.rect){C=r;limits()}poll()};
$('#ztrace').onclick=zone('trace');
$('#uchk').onclick=async()=>{$('#ust').textContent='Vérification…';await api('update',{install:false});setTimeout(poll,4000)};
$('#uinst').onclick=async()=>{if(!confirm('Installer la dernière version publiée ? La tourelle redémarrera.'))return;$('#ust').textContent='Installation…';await api('update',{install:true})};
$('#tzs').onchange=()=>{$('#tz').style.display=$('#tzs').value?'none':'block'};
$('#nsave').onclick=async()=>{await api('network',{host:$('#host').value,tz:$('#tzs').value||$('#tz').value});alert('Enregistré. La tourelle redémarre ; elle sera joignable sous son nouveau nom dans quelques secondes.')};
$('#wsave').onclick=async()=>{if(!$('#ssid').value)return;if(!confirm('Changer de réseau Wi-Fi et redémarrer ?'))return;await api('wifi',{ssid:$('#ssid').value,pass:$('#wpass').value})};
$('#rb').onclick=()=>{if(confirm('Redémarrer la tourelle ?'))api('reboot',{})};
$('#fac').onclick=async()=>{if(!confirm('Tout effacer : réglages, zones, endroits, programmes et Wi-Fi ? La tourelle redémarrera sur son propre réseau « Tourelle-Laser ».'))return;await api('factory',{});alert('Réinitialisée. Reconnectez-vous au réseau « Tourelle-Laser » pour la configurer.')};
function tab(n){$$('nav button').forEach(x=>x.classList.toggle('on',x.dataset.t==n));$$('section').forEach((s,i)=>s.classList.toggle('on',i==n))}
$$('nav button').forEach(b=>b.onclick=()=>tab(b.dataset.t));
// Guide de mise en route : un bandeau qui mène d'onglet en onglet
const WZ=[
 [0,"Bienvenue","<p>Ce guide règle la tourelle en quelques étapes.</p><p><b>Sécurité :</b> ne regardez jamais dans le faisceau, et ne le pointez jamais vers des yeux, un miroir, une vitre ou un écran.</p>"],
 [3,"Montage","<p>Dans <b>Calibration des servos</b>, palonniers pas encore vissés : « Servos au neutre », débranchez l'USB, montez fourche et tête sur leurs repères, rebranchez.</p><p>À sauter si la tourelle est déjà montée.</p>"],
 [3,"Hauteur","<p>Dans <b>Tourelle</b>, indiquez la hauteur de la tourelle au-dessus du sol. Les distances en dépendent.</p>"],
 [1,"Ma pièce","<p>« Régler ma pièce » : amenez le point laser au pied du meuble, puis au pied du mur pile à gauche et pile à droite de la tourelle (sur la même ligne), puis dans chaque angle de la pièce. Validez à chaque fois avec « C'est là ».</p><p>La pièce se dessine au fur et à mesure. Le laser ne sortira pas de ce contour.</p>"],
 [1,"Zones interdites","<p>Des rectangles à éviter : canapé, lit, miroir, écran, gamelle…</p><ol><li>Visez un coin : « Coin 1 ».</li><li>Visez le coin opposé : « Coin 2 ».</li></ol><p>À sauter s'il n'y a rien à éviter.</p>"],
 [1,"Endroits de jeu","<p>Des endroits nommés où lancer un jeu : « Tapis du salon », « Couloir »…</p><ol><li>Visez l'endroit sur la carte.</li><li>Donnez-lui un nom, puis « Placer ici ».</li></ol>"],
 [0,"C'est prêt","<p>Choisissez où jouer et la taille de la surface, puis « Lancer ». Les jeux automatiques se règlent dans Programmes.</p>"]];
let wi=-1;
function wiz(n){wi=n;const on=n>=0&&n<WZ.length;$('#wiz').classList.toggle('on',on);if(!on)return;
 $('#wstep').textContent=n==0?'Mise en route':`Étape ${n} sur ${WZ.length-1}`;$('#wtitle').textContent=WZ[n][1];$('#wbody').innerHTML=WZ[n][2];
 $('#wprev').style.visibility=n?'visible':'hidden';$('#wnext').textContent=n==WZ.length-1?'Terminer':'Suivant';tab(WZ[n][0]);if(n==1)$('#calib').open=true;scrollTo(0,0)}
function wend(){wiz(-1);save({setupDone:true})}
$('#wnext').onclick=()=>wi==WZ.length-1?wend():wiz(wi+1);$('#wprev').onclick=()=>wiz(wi-1);
$('#wskip').onclick=()=>{if(confirm('Quitter le guide ? Vous pourrez le relancer depuis Réglages.'))wend()};$('#wgo').onclick=()=>wiz(0);
pats($('#pat'),false);
(async()=>{C=await api('config')||{};if(C.rect){fill();if(!C.setupDone)wiz(0)}await poll();
 // Chaque échange Wi-Fi tire un pic de courant qui fait tressaillir les servos : on n'interroge la
 // tourelle chaque seconde que pendant un jeu, sinon toutes les 15 s, et jamais pendant qu'on règle la pièce ni dans la minute qui suit une visée.
 setInterval(()=>{if(rm||drag||(!S.playing&&Date.now()-aimAt<60000))return;if(S.playing||S.tracing||Date.now()-pollAt>=15000)poll()},1000)})();
</script></body></html>)HTML";

// Page de premier démarrage (point d'accès "Tourelle-Laser") : choix du Wi-Fi
static const char SETUP_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tourelle laser - Wi-Fi</title>
<style>body{margin:0;background:#1d1f23;color:#e8e9ec;font:16px/1.4 system-ui,sans-serif;padding:20px;max-width:460px;margin:auto}
input,select,button{font:inherit;width:100%;min-height:46px;padding:10px;margin-top:8px;border-radius:10px;border:1px solid #3a3e46;background:#1f2227;color:#e8e9ec;box-sizing:border-box}
button{background:#d9734a;border-color:#d9734a;color:#fff;font-weight:600}label{display:block;margin-top:14px;color:#9aa0aa;font-size:14px}</style></head><body>
<h1>Tourelle laser</h1><p>Choisissez le réseau Wi-Fi auquel connecter la tourelle.</p>
<label>Réseau</label><select id="l"><option value="">Recherche…</option></select>
<input id="s" placeholder="ou saisir le nom du réseau" autocapitalize="off">
<label>Mot de passe</label><input id="p" type="password">
<label>Nom d'hôte</label><input id="h" value="laser" maxlength="32" autocapitalize="off">
<button id="b" style="margin-top:18px">Connecter</button><p id="m" style="color:#9aa0aa"></p>
<script>
const $=i=>document.getElementById(i);
fetch('/api/scan').then(r=>r.json()).then(a=>{$('l').innerHTML='<option value="">Choisir…</option>'+a.map(n=>`<option>${n.replace(/[<&]/g,'')}</option>`).join('')}).catch(()=>{});
$('l').onchange=()=>{$('s').value=$('l').value};
$('b').onclick=async()=>{if(!$('s').value)return;$('m').textContent='Enregistrement…';
 await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid:$('s').value,pass:$('p').value,host:$('h').value})});
 $('m').textContent='La tourelle redémarre et rejoint votre réseau. Reconnectez votre téléphone à ce réseau, puis ouvrez http://'+$('h').value+'.local';};
</script></body></html>)HTML";
