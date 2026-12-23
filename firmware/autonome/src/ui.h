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
.card h2{font-size:15px;margin:0 0 10px;color:var(--mut);font-weight:600}
label{display:block;font-size:14px;color:var(--mut);margin:10px 0 4px}
.row{display:flex;gap:8px;align-items:center}.row>*{flex:1}.row>.fix{flex:0 0 auto}
input,select,button{font:inherit;color:var(--tx);background:#1f2227;border:1px solid var(--line);border-radius:10px;padding:10px;width:100%;min-height:44px}
input[type=range]{padding:0;border:0;background:none;accent-color:var(--ac);flex:1 1 auto;min-width:0}
input[type=checkbox]{width:22px;min-height:22px;height:22px;accent-color:var(--ac)}
button{cursor:pointer;font-weight:600}
button.pri{background:var(--ac);border-color:var(--ac);color:#fff}
button.bad{border-color:var(--bad);color:var(--bad)}
button.sm{width:auto;min-height:38px;padding:6px 10px;font-size:14px}
button.act{background:var(--ac);border-color:var(--ac);color:#fff}
output{flex:0 0 52px;text-align:right;color:var(--tx);font-variant-numeric:tabular-nums}
canvas{width:100%;border-radius:10px;background:#15171a;touch-action:none;display:block}
small,.mut{color:var(--mut);font-size:13px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#16181b;border-top:1px solid var(--line);padding-bottom:env(safe-area-inset-bottom)}
nav button{border:0;border-radius:0;background:none;color:var(--mut);font-size:12px;font-weight:500;min-height:60px;padding:6px 2px}
nav button.on{color:var(--ac)}
nav button b{display:block;font-size:20px;font-weight:400}
.days{display:flex;gap:4px}.days button{padding:0;min-height:36px;font-size:13px}
.big{font-size:30px;font-weight:700;font-variant-numeric:tabular-nums}
#wiz{display:none;background:#33291f;border:1px solid var(--ac);border-radius:14px;padding:14px;margin:10px 0}
#wiz.on{display:block}#wiz h2{margin:0 0 6px;font-size:17px;color:var(--tx)}#wiz p{margin:6px 0;font-size:15px}#wiz ol{margin:6px 0;padding-left:20px;font-size:15px}
#wstep{color:var(--ac);font-size:13px;font-weight:600}
.sch{border-top:1px solid var(--line);padding-top:10px;margin-top:10px}.sch:first-child{border:0;margin:0;padding:0}
</style></head><body>
<header><h1>Tourelle laser</h1><div id="chip">…</div></header>
<main>
<div id="wiz"><div id="wstep"></div><h2 id="wtitle"></h2><div id="wbody"></div>
 <div class="row" style="margin-top:10px"><button class="sm" id="wprev">Précédent</button><button class="sm pri" id="wnext">Suivant</button><button class="sm fix" id="wskip">Quitter</button></div></div>

<section id="t0" class="on">
 <div class="card"><h2>Session de jeu</h2>
  <div class="big" id="rem">Au repos</div><div class="mut" id="remSub">&nbsp;</div>
  <label>Style de jeu</label><select data-k="pattern" id="pat"></select>
  <label>Intensité</label><div class="row"><input type="range" min="10" max="100" step="5" data-k="intensity"><output></output></div>
  <label>Durée (minutes)</label><div class="row"><input type="range" min="1" max="30" data-k="duration"><output></output></div>
  <label>Surface de jeu (diamètre au sol, en mètres)</label><div class="row"><input type="range" min="0.5" max="4" step="0.25" data-k="playSize"><output></output></div>
  <small>Le point reste dans un disque de ce diamètre (cercle orange sur la carte). Approximatif : il suppose un sol plat et la hauteur réglée dans Réglages.</small>
  <label>Où jouer (centre de la surface)</label><select data-k="where" id="where"></select>
  <small>Les emplacements s'enregistrent dans l'onglet Zones. « Au hasard » tire un endroit différent à chaque jeu, dans la zone autorisée.</small>
  <div class="row" style="margin-top:14px"><button class="pri" id="go">Lancer</button><button class="bad" id="stop">Arrêter</button></div>
 </div>
 <div class="card"><h2>Prochain programme</h2><div id="next" class="mut">Aucun programme actif</div></div>
</section>

<section id="t1">
 <div class="card"><h2>Visée manuelle</h2>
  <canvas id="map" width="540" height="360"></canvas>
  <small>Touchez la carte pour viser. Vert : zone autorisée. Rouge : zones interdites. Pointillé orange : surface de jeu.</small>
  <label>Pan (gauche / droite)</label><div class="row"><input type="range" min="-90" max="90" id="pan"><output></output></div>
  <label>Tilt (bas / haut)</label><div class="row"><input type="range" min="-90" max="30" id="tilt"><output></output></div>
  <div class="row" style="margin-top:14px"><button id="las">Laser</button><button id="park">Repos</button></div>
  <label>Puissance du laser (%)</label><div class="row"><input type="range" min="5" max="100" step="5" data-k="laserPower"><output></output></div>
 </div>
</section>

<section id="t2">
 <div class="card"><h2>Zone autorisée</h2>
  <canvas id="map2" width="540" height="360"></canvas>
  <div class="mut" id="zinfo" style="margin:8px 0"></div>
  <small>Touchez la carte pour amener le point laser sur un coin de la zone, puis ajoutez-le. Faites le tour dans l'ordre, 3 à 8 points.</small>
  <div class="row" style="margin-top:10px"><button id="las2">Laser</button></div>
  <div class="row" style="margin-top:10px"><button id="zadd">Ajouter la visée</button><button id="zundo">Retirer le dernier</button></div>
  <div class="row" style="margin-top:8px"><button id="ztrace">Tracer le contour</button><button class="bad" id="zclear">Tout effacer</button></div>
 </div>
 <div class="card"><h2>Rectangle par défaut (sans polygone)</h2>
  <div class="row"><div><label>Pan gauche</label><input type="number" id="r0" min="-90" max="90"></div><div><label>Pan droite</label><input type="number" id="r1" min="-90" max="90"></div></div>
  <div class="row"><div><label>Tilt bas</label><input type="number" id="r2" min="-90" max="30"></div><div><label>Tilt haut</label><input type="number" id="r3" min="-90" max="30"></div></div>
 </div>
 <div class="card"><h2>Emplacements de jeu</h2>
  <small>Jusqu'à 4 endroits où lancer un jeu. Visez l'endroit sur la carte, puis enregistrez-le. Ils sont proposés dans « Où jouer », à la main comme dans les programmes.</small>
  <div id="spots"></div>
 </div>
 <div class="card"><h2>Zones interdites</h2>
  <small>Visez un coin, appuyez sur A ; visez le coin opposé, appuyez sur B. Le laser se coupe dedans pendant un jeu.</small>
  <div id="forb"></div>
 </div>
</section>

<section id="t3">
 <div class="card"><h2>Programmes</h2><div id="sched"></div>
  <button id="sadd" style="margin-top:12px">Ajouter un programme</button>
  <small>Heure locale de la tourelle : <span id="clock">…</span></small>
 </div>
</section>

<section id="t4">
 <div class="card"><h2>Calibration des servos</h2>
  <button id="cal">Servos au neutre</button>
  <small>Sert à monter les palonniers au bon angle. 1) Activez : les deux servos vont au neutre et y restent (pan droit devant, tête à 45° vers le bas). 2) <b>Débranchez l'USB sans désactiver</b> : un servo hors tension garde sa position. 3) Montez fourche et tête sur leurs repères et vissez les palonniers, sans tourner les axes à la main. 4) Rebranchez. Si vous désactivez ici, la tête repart en position de repos (vers le bas) : c'est normal.</small>
  <div class="row"><div><label>Décalage pan (°)</label><input type="number" step="0.5" min="-25" max="25" data-k="trimPan"></div><div><label>Décalage tilt (°)</label><input type="number" step="0.5" min="-25" max="25" data-k="trimTilt"></div></div>
  <div class="row"><div><label>Course pan (%)</label><input type="number" min="70" max="130" data-k="gainPan"></div><div><label>Course tilt (%)</label><input type="number" min="70" max="130" data-k="gainTilt"></div></div>
  <div class="row" style="margin-top:10px"><input class="fix" type="checkbox" data-k="invPan"><span>Inverser le pan</span><input class="fix" type="checkbox" data-k="invTilt"><span>Inverser le tilt</span></div>
 </div>
 <div class="card"><h2>Mise en route</h2>
  <button id="wgo">Relancer le parcours de configuration</button>
  <small>Calibration, zone autorisée, zones interdites et programmes, pas à pas.</small>
 </div>
 <div class="card"><h2>Pièce</h2>
  <label>Hauteur de la tourelle au-dessus du sol (m)</label><input type="number" min="0.3" max="4" step="0.05" data-k="height">
  <small>Sert à convertir les distances au sol en angles : vitesses et surface de jeu en dépendent.</small>
 </div>
 <div class="card"><h2>Sécurité</h2>
  <label>Extinction auto du laser en manuel (minutes, 0 = jamais)</label><input type="number" min="0" max="30" data-k="laserTimeout">
 </div>
 <div class="card"><h2>Mise à jour</h2>
  <div>Version installée : <b id="ver">…</b></div>
  <div>Dernière version publiée : <b id="lat">…</b></div>
  <div class="mut" id="ust">…</div>
  <div class="row" style="margin-top:10px"><button id="uchk">Vérifier</button><button id="uinst">Installer maintenant</button></div>
  <small>Installation automatique chaque nuit vers 4 h, hors session de jeu. « Installer maintenant » réinstalle même si la version est à jour.</small>
 </div>
 <div class="card"><h2>Réseau</h2>
  <div class="mut" id="net">…</div>
  <label>Nom d'hôte</label><input type="text" id="host" maxlength="32" autocapitalize="off" autocomplete="off">
  <small>Minuscules, chiffres et tirets. Adresse : http://<span id="hostx">…</span>.local</small>
  <label>Fuseau horaire</label><select id="tzs"><option value="CET-1CEST,M3.5.0,M10.5.0/3">Europe/Paris</option><option value="GMT0BST,M3.5.0/1,M10.5.0">Europe/Londres</option><option value="UTC0">UTC</option><option value="EST5EDT,M3.2.0,M11.1.0">Amérique/New York</option><option value="">Autre (POSIX)…</option></select>
  <input type="text" id="tz" style="margin-top:8px;display:none" placeholder="CET-1CEST,M3.5.0,M10.5.0/3">
  <button id="nsave" style="margin-top:10px">Enregistrer et redémarrer</button>
  <label>Changer de réseau Wi-Fi</label><input type="text" id="ssid" placeholder="Nom du réseau" autocapitalize="off"><input type="password" id="wpass" placeholder="Mot de passe" style="margin-top:8px">
  <button id="wsave" style="margin-top:10px">Changer de Wi-Fi et redémarrer</button>
  <button id="rb" style="margin-top:10px">Redémarrer</button>
 </div>
</section>
</main>

<nav>
 <button data-t="0" class="on"><b>&#9654;</b>Jeu</button><button data-t="1"><b>&#10021;</b>Manuel</button>
 <button data-t="2"><b>&#9634;</b>Zones</button><button data-t="3"><b>&#9719;</b>Programmes</button><button data-t="4"><b>&#9881;</b>Réglages</button>
</nav>

<script>
const P=["Proie","Calme","Nerveux","Cache-cache"],D=["L","M","M","J","V","S","D"],DN=["lun.","mar.","mer.","jeu.","ven.","sam.","dim."];
let C={},S={},aimT=0,drag=false;
const $=q=>document.querySelector(q),$$=q=>document.querySelectorAll(q);
async function api(p,b){try{const r=await fetch('/api/'+p,b===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});return await r.json()}catch(e){return null}}
function outs(){$$('input[type=range]').forEach(e=>{const o=e.parentNode.querySelector('output');if(o)o.textContent=e.value})}
function fill(){
 $$('[data-k]').forEach(e=>{const v=C[e.dataset.k];if(v===undefined)return;if(e.type=='checkbox')e.checked=v;else e.value=v});
 for(let i=0;i<4;i++)$('#r'+i).value=C.rect[i];
 $('#host').value=C.host;$('#hostx').textContent=C.host;$('#ssid').value=C.wifiSsid;
 const o=[...$('#tzs').options].find(o=>o.value==C.tz);$('#tzs').value=o?C.tz:'';$('#tz').value=C.tz;$('#tz').style.display=o?'none':'block';
 wheres($('#where'),true);$('#where').value=C.where;outs();sched();forb();spots();
}
async function save(o){const r=await api('config',o);if(r){C=r;}}
function wheres(sel,aim){let h='<option value="-1">Au hasard dans la zone</option><option value="0">Centre de la zone</option>';for(let i=1;i<=4;i++)if(C.spotMask>>(i-1)&1)h+=`<option value="${i}">Emplacement ${i}</option>`;if(aim)h+='<option value="9">Visée actuelle</option>';sel.innerHTML=h}
function spots(){const h=$('#spots');h.innerHTML='';for(let i=1;i<=4;i++){const on=C.spotMask>>(i-1)&1,d=document.createElement('div');d.className='row';d.style.marginTop='8px';
  d.innerHTML=`<span class="fix" style="width:110px">Emplacement ${i}<br><small>${on?`pan ${C.spots[2*i-2]}°, tilt ${C.spots[2*i-1]}°`:'vide'}</small></span><button class="sm ${on?'act':''}" data-o="set">= visée actuelle</button><button class="sm bad" data-o="clear">Effacer</button>`;
  d.onclick=async e=>{const o=e.target.dataset.o;if(!o)return;const r=await api('spot',{i,op:o});if(r&&r.rect){C=r;spots();wheres($('#where'),true);$('#where').value=C.where;sched()}};h.appendChild(d)}}
function pats(sel,rnd){sel.innerHTML=(rnd?'<option value="-1">Au hasard</option>':'')+P.map((n,i)=>`<option value="${i}">${n}</option>`).join('')}
// Programmes
function sched(){
 const h=$('#sched');h.innerHTML='';
 C.sched.forEach((s,i)=>{
  const d=document.createElement('div');d.className='sch';
  d.innerHTML=`<div class="row"><input class="fix" type="checkbox" ${s.on?'checked':''} data-f="on"><input type="time" value="${String(s.hour).padStart(2,'0')}:${String(s.minute).padStart(2,'0')}" data-f="time"><button class="sm bad fix" data-f="del">Suppr.</button></div>
  <div class="days" style="margin-top:8px">${D.map((n,j)=>`<button class="${s.days>>j&1?'act':''}" data-d="${j}">${n}</button>`).join('')}</div>
  <div class="row" style="margin-top:8px"><div><label>Style de jeu</label><select data-f="pattern"></select></div><div><label>Durée (min)</label><input type="number" min="1" max="30" value="${s.duration}" data-f="duration"></div></div>
  <div class="row"><div><label>Intensité (%)</label><input type="number" min="10" max="100" step="5" value="${s.intensity}" data-f="intensity"></div><div><label>Retard au hasard (min)</label><input type="number" min="0" max="120" value="${s.jitter}" data-f="jitter"></div></div>
  <div class="row"><div><label>Surface (m, 0 = onglet Jeu)</label><input type="number" min="0" max="4" step="0.25" value="${s.size||0}" data-f="size"></div><div><label>Où jouer</label><select data-f="where"></select></div></div>`;
  const sw=d.querySelectorAll('select')[1];wheres(sw,false);sw.value=s.where||0;
  const sel=d.querySelector('select');pats(sel,true);sel.value=s.pattern;
  d.addEventListener('change',e=>{const f=e.target.dataset.f;if(!f)return;
   if(f=='on')s.on=e.target.checked;else if(f=='time'){const[a,b]=e.target.value.split(':');s.hour=+a||0;s.minute=+b||0}else s[f]=+e.target.value;
   save({sched:C.sched})});
  d.addEventListener('click',e=>{const t=e.target;
   if(t.dataset.d!==undefined){s.days^=1<<+t.dataset.d;t.classList.toggle('act');save({sched:C.sched})}
   else if(t.dataset.f=='del'){C.sched.splice(i,1);save({sched:C.sched}).then(sched)}});
  h.appendChild(d)});
 if(!C.sched.length)h.innerHTML='<div class="mut">Aucun programme pour l\'instant.</div>';
}
$('#sadd').onclick=()=>{if(C.sched.length>=12)return;C.sched.push({on:true,days:127,hour:18,minute:0,pattern:-1,intensity:50,duration:5,jitter:0,size:0,where:-1});save({sched:C.sched}).then(sched)};
function nextSched(){
 if(!C.sched||!S.time)return;
 const [hh,mm]=S.time.split(':').map(Number),now=S.wday*1440+hh*60+mm;let best=null;
 C.sched.forEach(s=>{if(!s.on)return;for(let j=0;j<7;j++){if(!(s.days>>j&1))continue;let t=j*1440+s.hour*60+s.minute;if(t<=now)t+=10080;if(!best||t<best.t)best={t,s,j}}});
 $('#next').textContent=best?`${DN[best.j]} à ${String(best.s.hour).padStart(2,'0')}:${String(best.s.minute).padStart(2,'0')} — ${best.s.pattern<0?'au hasard':P[best.s.pattern]}, ${best.s.duration} min`:'Aucun programme actif';
}
// Zones interdites
function forb(){
 const h=$('#forb');h.innerHTML='';
 for(let i=0;i<4;i++){const a=C.forbMask>>i&1,b=C.forbMask>>(i+4)&1;
  const d=document.createElement('div');d.className='row';d.style.marginTop='8px';
  d.innerHTML=`<span class="fix" style="width:74px">Zone ${i+1}<br><small>${a&&b?'active':(a||b?'1 coin':'vide')}</small></span><button class="sm ${a?'act':''}" data-o="a">Coin A</button><button class="sm ${b?'act':''}" data-o="b">Coin B</button><button class="sm bad" data-o="clear">Effacer</button>`;
  d.onclick=async e=>{const o=e.target.dataset.o;if(!o)return;const r=await api('forbid',{i,op:o});if(r){C=r;forb()}};
  h.appendChild(d)}
}
// Carte pan/tilt
function draw(cv){
 const g=cv.getContext('2d'),W=cv.width,H=cv.height,X=p=>(p+90)/180*W,Y=t=>(30-t)/120*H;
 g.clearRect(0,0,W,H);g.strokeStyle='#30343b';g.lineWidth=1;g.fillStyle='#6b717b';g.font='13px system-ui';
 for(let p=-90;p<=90;p+=30){g.beginPath();g.moveTo(X(p),0);g.lineTo(X(p),H);g.stroke()}
 for(let t=-90;t<=30;t+=30){g.beginPath();g.moveTo(0,Y(t));g.lineTo(W,Y(t));g.stroke()}
 g.fillText('horizon',6,Y(0)-5);g.fillText('pied du meuble',6,H-6);
 if(!C.rect)return;
 g.strokeStyle='#5fbf7f';g.fillStyle='rgba(95,191,127,.12)';g.lineWidth=2;g.beginPath();
 const n=C.zone.length/2;
 if(n>=3){for(let i=0;i<n;i++){const x=X(C.zone[2*i]),y=Y(C.zone[2*i+1]);i?g.lineTo(x,y):g.moveTo(x,y)}g.closePath()}
 else g.rect(X(Math.min(C.rect[0],C.rect[1])),Y(Math.max(C.rect[2],C.rect[3])),Math.abs(C.rect[1]-C.rect[0])/180*W,Math.abs(C.rect[3]-C.rect[2])/120*H);
 g.fill();g.stroke();
 if(n>0&&n<3){g.fillStyle='#5fbf7f';for(let i=0;i<n;i++){g.beginPath();g.arc(X(C.zone[2*i]),Y(C.zone[2*i+1]),4,0,7);g.fill()}}
 g.strokeStyle='#e06060';g.fillStyle='rgba(224,96,96,.28)';
 for(let i=0;i<4;i++)if((C.forbMask>>i&1)&&(C.forbMask>>(i+4)&1)){const f=C.forb.slice(4*i,4*i+4),x=X(Math.min(f[0],f[2])),y=Y(Math.max(f[1],f[3]));
  g.beginPath();g.rect(x,y,Math.abs(f[2]-f[0])/180*W,Math.abs(f[3]-f[1])/120*H);g.fill();g.stroke()}
 if(S.centerPan!==undefined&&C.height){const h=C.height,R=C.playSize/2,k=Math.PI/180,tc=Math.min(S.centerTilt,-3),d=h/Math.tan(-tc*k),cx=d*Math.sin(S.centerPan*k),cy=d*Math.cos(S.centerPan*k);
  g.strokeStyle='#d9734a';g.lineWidth=1.5;g.setLineDash([5,4]);g.beginPath();
  for(let i=0;i<=40;i++){const a=i/40*2*Math.PI,x=cx+R*Math.cos(a),y=Math.max(cy+R*Math.sin(a),0.02),pp=Math.atan2(x,y)/k,tt=-Math.atan2(h,Math.hypot(x,y))/k;i?g.lineTo(X(pp),Y(tt)):g.moveTo(X(pp),Y(tt))}
  g.stroke();g.setLineDash([])}
 if(S.pan!==undefined){g.beginPath();g.arc(X(S.pan),Y(S.tilt),7,0,7);g.fillStyle=S.laser?'#ff4030':'#9aa0aa';g.fill();g.strokeStyle='#fff';g.lineWidth=1.5;g.stroke()}
}
function aim(p,t){const n=Date.now();$('#pan').value=p;$('#tilt').value=t;outs();if(n-aimT<120)return;aimT=n;api('aim',{pan:+p,tilt:+t})}
function mapAim(e,cv){const r=cv.getBoundingClientRect();
 const p=Math.round(Math.max(-90,Math.min(90,(e.clientX-r.left)/r.width*180-90))),t=Math.round(Math.max(-90,Math.min(30,30-(e.clientY-r.top)/r.height*120)));aim(p,t)}
['#map','#map2'].forEach(q=>{const cv=$(q);cv.addEventListener('pointerdown',e=>{drag=true;mapAim(e,cv)});cv.addEventListener('pointermove',e=>{if(drag)mapAim(e,cv)})});
addEventListener('pointerup',()=>{if(drag){drag=false;aimT=0;api('aim',{pan:+$('#pan').value,tilt:+$('#tilt').value})}});
['pan','tilt'].forEach(k=>{$('#'+k).addEventListener('input',()=>aim($('#pan').value,$('#tilt').value));$('#'+k).addEventListener('change',()=>{aimT=0;aim($('#pan').value,$('#tilt').value)})});
// État
async function poll(){
 const s=await api('state');if(!s){$('#chip').textContent='Hors ligne';return}S=s;
 $('#chip').innerHTML=(s.playing?'En jeu':s.calib?'Calibration':s.tracing?'Tracé du contour':'Au repos')+'<br>'+(s.time||'heure inconnue');
 $('#rem').textContent=s.playing?`${Math.floor(s.remaining/60)}:${String(s.remaining%60).padStart(2,'0')}`:'Au repos';
 $('#remSub').textContent=s.playing?P[s.pattern]:'\u00a0';
 ['#las','#las2'].forEach(q=>{$(q).classList.toggle('act',s.laser);$(q).textContent=s.laser?'Laser allumé':'Laser éteint'});
 $('#cal').classList.toggle('act',s.calib);$('#cal').textContent=s.calib?'Servos au neutre : actif':'Servos au neutre';
 if(!drag&&document.activeElement!=$('#pan')&&document.activeElement!=$('#tilt')){$('#pan').value=Math.round(s.pan);$('#tilt').value=Math.round(s.tilt);outs()}
 $('#ver').textContent=s.version;$('#lat').textContent=s.latest||'—';$('#ust').textContent=s.updStatus;
 $('#net').textContent=`${s.ssid} · ${s.ip} · ${s.rssi} dBm`;$('#clock').textContent=s.time?DN[s.wday]+' '+s.time:'pas encore synchronisée';
 const n=C.zone?C.zone.length/2:0;$('#zinfo').textContent=n>=3?`Polygone de ${n} points`:(n?`Polygone incomplet (${n}/3) : le rectangle s'applique`:'Rectangle par défaut');
 draw($('#map'));draw($('#map2'));nextSched();
}
// Actions
document.addEventListener('input',outs);
document.addEventListener('change',e=>{const k=e.target.dataset.k;if(!k)return;save({[k]:e.target.type=='checkbox'?e.target.checked:+e.target.value})});
for(let i=0;i<4;i++)$('#r'+i).addEventListener('change',()=>save({rect:[0,1,2,3].map(j=>+$('#r'+j).value)}));
$('#go').onclick=()=>api('play',{pattern:+$('#pat').value,intensity:C.intensity,duration:C.duration,size:C.playSize,where:+$('#where').value}).then(poll);
$('#stop').onclick=$('#park').onclick=()=>api('stop',{}).then(poll);
$('#las').onclick=$('#las2').onclick=()=>api('laser',{on:!S.laser}).then(poll);
$('#cal').onclick=()=>api('calib',{on:!S.calib}).then(poll);
const zone=op=>async()=>{const r=await api('zone',{op});if(r&&r.rect)C=r;poll()};
$('#zadd').onclick=zone('add');$('#zundo').onclick=zone('undo');$('#ztrace').onclick=zone('trace');
$('#zclear').onclick=()=>{if(confirm('Effacer le polygone de la zone autorisée ?'))zone('clear')()};
$('#uchk').onclick=async()=>{$('#ust').textContent='Vérification…';await api('update',{install:false});setTimeout(poll,4000)};
$('#uinst').onclick=async()=>{if(!confirm('Installer la dernière version publiée ? La tourelle redémarrera.'))return;$('#ust').textContent='Installation…';await api('update',{install:true})};
$('#tzs').onchange=()=>{$('#tz').style.display=$('#tzs').value?'none':'block'};
$('#nsave').onclick=async()=>{await api('network',{host:$('#host').value,tz:$('#tzs').value||$('#tz').value});alert('Enregistré. La tourelle redémarre ; elle sera joignable sous son nouveau nom dans quelques secondes.')};
$('#wsave').onclick=async()=>{if(!$('#ssid').value)return;if(!confirm('Changer de réseau Wi-Fi et redémarrer ?'))return;await api('wifi',{ssid:$('#ssid').value,pass:$('#wpass').value})};
$('#rb').onclick=()=>{if(confirm('Redémarrer la tourelle ?'))api('reboot',{})};
function tab(n){$$('nav button').forEach(x=>x.classList.toggle('on',x.dataset.t==n));$$('section').forEach((s,i)=>s.classList.toggle('on',i==n))}
$$('nav button').forEach(b=>b.onclick=()=>tab(b.dataset.t));
// Parcours de première configuration : un bandeau qui guide d'onglet en onglet
const WZ=[
 [0,"Bienvenue","<p>La tourelle est connectée. Ce parcours vous guide en 5 étapes pour la régler : calibration, visée, zone autorisée, zones interdites, programmes.</p><p><b>Avant de commencer :</b> le laser est un classe 3R. Ne regardez jamais dans le faisceau, et ne le pointez jamais vers des yeux, un miroir, une vitre ou un écran.</p><p>Vous pouvez quitter à tout moment et relancer le parcours depuis Réglages.</p>"],
 [4,"Calibration des servos","<p>But : que « droit devant » et « vers le bas » correspondent à la réalité.</p><ol><li>Si les palonniers ne sont pas encore vissés : activez <b>Servos au neutre</b>, puis <b>débranchez l'USB sans désactiver</b>. Hors tension, montez la fourche droit devant et la tête à 45° vers le bas sur les repères, vissez les palonniers sans tourner les axes à la main, et rebranchez.</li><li>Si un axe part à l'envers, cochez <b>Inverser</b>.</li><li>Les décalages et la course se règlent à l'étape suivante, en regardant le point.</li></ol>"],
 [1,"Vérifier la visée","<p>Allumez le laser et utilisez la carte ou les curseurs.</p><ol><li><b>Pan 0, tilt −90</b> : le point doit tomber au pied du meuble, dans l'axe. Sinon, corrigez <b>Décalage tilt</b> dans Réglages.</li><li><b>Tilt −45</b> : le point doit être droit devant. Sinon, corrigez <b>Décalage pan</b>.</li><li><b>Pan +90 puis −90</b> : le point doit longer le mur de chaque côté. S'il s'arrête avant ou dépasse, ajustez <b>Course pan</b>.</li></ol><p>Revenez à cette étape après chaque réglage : deux passes suffisent.</p>"],
 [2,"Zone autorisée","<p>C'est la surface où le point a le droit de se promener pendant un jeu. Hors de cette zone, le laser se coupe.</p><ol><li>Allumez le laser.</li><li>Touchez la carte pour amener le point sur un coin de la zone voulue (au sol, loin des yeux).</li><li>Appuyez sur <b>Ajouter la visée</b>.</li><li>Recommencez pour chaque coin, en faisant le tour dans l'ordre (3 à 8 points).</li><li><b>Tracer le contour</b> montre le résultat.</li></ol><p>Sans polygone, le rectangle par défaut s'applique. Gardez la zone sous l'horizon.</p>"],
 [2,"Zones interdites","<p>Ce sont des rectangles où le laser ne doit jamais éclairer pendant un jeu : canapé, lit, miroir, écran, gamelle…</p><ol><li>Visez un coin de la zone à exclure, appuyez sur <b>Coin A</b>.</li><li>Visez le coin opposé, appuyez sur <b>Coin B</b>.</li><li>La zone apparaît en rouge sur la carte. Jusqu'à 4 zones.</li></ol><p>Vous pouvez passer cette étape s'il n'y a rien à exclure.</p>"],
 [3,"Programmes","<p>Un programme lance une session toute seule, aux jours et à l'heure choisis.</p><ol><li><b>Ajouter un programme</b>, puis réglez l'heure et les jours.</li><li>Choisissez un style de jeu (Proie, Calme, Nerveux, Cache-cache), ou « Au hasard ».</li><li>Réglez la durée et l'intensité.</li><li>« Retard au hasard » décale le départ de quelques minutes, pour que ce ne soit pas toujours à la même seconde.</li></ol><p>Astuce : des sessions courtes (5 min), deux ou trois fois par jour, valent mieux qu'une longue.</p>"],
 [0,"C'est prêt","<p>La tourelle est configurée. Réglez la <b>hauteur de la tourelle</b> dans Réglages, puis dans cet onglet la <b>surface de jeu</b> : visez l'endroit où le chat doit jouer, « Centrer sur la visée actuelle », et lancez une première session pour vérifier que le point reste bien dans la zone.</p><p>Pour avoir l'interface sous la main : dans le menu de votre navigateur, « Ajouter à l'écran d'accueil ».</p>"]];
let wi=-1;
function wiz(n){wi=n;const on=n>=0&&n<WZ.length;$('#wiz').classList.toggle('on',on);if(!on)return;
 $('#wstep').textContent=n==0?'Mise en route':`Étape ${n} sur ${WZ.length-1}`;$('#wtitle').textContent=WZ[n][1];$('#wbody').innerHTML=WZ[n][2];
 $('#wprev').style.visibility=n?'visible':'hidden';$('#wnext').textContent=n==WZ.length-1?'Terminer':'Suivant';tab(WZ[n][0]);scrollTo(0,0)}
function wend(){wiz(-1);save({setupDone:true})}
$('#wnext').onclick=()=>wi==WZ.length-1?wend():wiz(wi+1);$('#wprev').onclick=()=>wiz(wi-1);
$('#wskip').onclick=()=>{if(confirm('Quitter le parcours ? Vous pourrez le relancer depuis Réglages.'))wend()};$('#wgo').onclick=()=>wiz(0);
pats($('#pat'),false);
(async()=>{C=await api('config')||{};if(C.rect){fill();if(!C.setupDone)wiz(0)}await poll();setInterval(poll,1000)})();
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
<label>Nom d'hôte</label><input id="h" value="tourelle-laser" maxlength="32" autocapitalize="off">
<button id="b" style="margin-top:18px">Connecter</button><p id="m" style="color:#9aa0aa"></p>
<script>
const $=i=>document.getElementById(i);
fetch('/api/scan').then(r=>r.json()).then(a=>{$('l').innerHTML='<option value="">Choisir…</option>'+a.map(n=>`<option>${n.replace(/[<&]/g,'')}</option>`).join('')}).catch(()=>{});
$('l').onchange=()=>{$('s').value=$('l').value};
$('b').onclick=async()=>{if(!$('s').value)return;$('m').textContent='Enregistrement…';
 await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid:$('s').value,pass:$('p').value,host:$('h').value})});
 $('m').textContent='La tourelle redémarre et rejoint votre réseau. Reconnectez votre téléphone à ce réseau, puis ouvrez http://'+$('h').value+'.local';};
</script></body></html>)HTML";
