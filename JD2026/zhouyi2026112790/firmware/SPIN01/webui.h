// ============================================================
//  webui.h —— 板载网页（单文件，无外部依赖）
//  ESP32-S2 开热点后访问 http://192.168.4.1
// ============================================================
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SPIN-01</title>
<style>
:root{
  --bg:#070a0e;--pn:#0d141c;--pn2:#111a24;--ln:#1c2a38;--ln2:#273a4c;
  --tx:#dfe9f3;--tx2:#93a7bb;--tx3:#5b7186;
  --cy:#22d3ee;--am:#f0a742;--gn:#3ddc97;--rd:#ff6b6b;
  --mo:ui-monospace,SFMono-Regular,Consolas,monospace;
  --sa:-apple-system,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;
}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--tx);font:14px/1.6 var(--sa);
  min-height:100vh;background-image:radial-gradient(circle at 70% -10%,rgba(34,211,238,.10),transparent 55%);}
.wrap{max-width:980px;margin:0 auto;padding:22px 18px 40px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:22px}
.brand{font:800 20px/1 var(--mo);letter-spacing:.5px}
.brand span{font:500 11px/1 var(--sa);color:var(--tx3);margin-left:9px;letter-spacing:1px}
.pill{font:600 11px/1 var(--mo);letter-spacing:.6px;padding:7px 11px;border-radius:20px;
  border:1px solid var(--ln2);color:var(--tx2);background:var(--pn)}
.pill.ok{color:var(--gn);border-color:rgba(61,220,151,.35)}
.pill.run{color:var(--cy);border-color:rgba(34,211,238,.4);box-shadow:0 0 14px rgba(34,211,238,.14)}
.pill.off{color:var(--rd);border-color:rgba(255,107,107,.4)}
main{display:grid;grid-template-columns:1fr 340px;gap:22px;align-items:start}
.stage{background:var(--pn);border:1px solid var(--ln);border-radius:16px;padding:18px;position:relative}
canvas{width:100%;aspect-ratio:1/1;display:block}
.hud{display:flex;justify-content:space-between;gap:8px;margin-top:12px;
  font:600 11px/1 var(--mo);color:var(--tx3);letter-spacing:.5px}
.hud b{display:block;font:700 15px/1.4 var(--mo);color:var(--tx);letter-spacing:0}
.hud b i{font-style:normal;font-weight:500;font-size:10px;color:var(--tx3);margin-left:3px}
.result{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);
  font:800 15px/1 var(--sa);color:var(--cy);background:rgba(7,10,14,.86);
  border:1px solid rgba(34,211,238,.35);border-radius:9px;padding:10px 16px;
  opacity:0;transition:.25s;pointer-events:none;white-space:nowrap}
.result.show{opacity:1}
.panel{display:flex;flex-direction:column;gap:14px}
.modes{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.modes button{border:1px solid var(--ln2);background:var(--pn);color:var(--tx2);
  border-radius:9px;padding:10px 8px;font:600 12.5px/1 var(--sa);cursor:pointer;transition:.16s}
.modes button:hover{color:var(--tx);border-color:#37506a}
.modes button.on{color:var(--cy);border-color:rgba(34,211,238,.55);background:rgba(34,211,238,.09)}
.ctrl{background:var(--pn);border:1px solid var(--ln);border-radius:14px;padding:14px 16px;display:flex;flex-direction:column;gap:12px}
.pgroup{display:block;font:600 11px/1 var(--mo);color:var(--tx3);letter-spacing:.5px}
.pgroup output{float:right;color:var(--am);font-weight:700}
.pgroup input{width:100%;margin-top:9px;accent-color:var(--cy)}
.acts{display:grid;grid-template-columns:1.4fr 1fr 1fr 1fr;gap:8px}
.acts button{border:1px solid var(--ln2);background:var(--pn2);color:var(--tx2);
  border-radius:9px;padding:12px 6px;font:700 12px/1 var(--sa);cursor:pointer;transition:.16s}
.acts button:hover{color:var(--tx);border-color:#3b5670}
.acts .go{background:linear-gradient(180deg,#1b6f86,#125464);border-color:rgba(34,211,238,.5);
  color:#dffaff;font-size:13px}
.acts .go:hover{background:linear-gradient(180deg,#22879f,#146577)}
.acts .danger{color:#ffb3b3;border-color:rgba(255,107,107,.35)}
.tip{font-size:11.5px;color:var(--tx3);line-height:1.65;min-height:38px}
footer{margin-top:26px;text-align:center;font:500 10.5px/1.8 var(--mo);color:#3f5366;letter-spacing:.4px}
@media(max-width:760px){
  main{grid-template-columns:1fr}
  .wrap{padding:16px 12px 32px}
  .acts{grid-template-columns:1fr 1fr}
  .acts .go{grid-column:1/-1}
}
</style></head>
<body><div class="wrap">
<header>
  <div class="brand">SPIN-01<span>多模式旋转玩物</span></div>
  <div class="pill" id="st">连接中…</div>
</header>
<main>
  <section class="stage">
    <canvas id="cv"></canvas>
    <div class="result" id="res"></div>
    <div class="hud">
      <div><b id="ang">0.0°</b>角度</div>
      <div><b id="rpm">0.00<i>r/s</i></b>转速</div>
      <div><b id="pos">0</b>步数</div>
    </div>
  </section>
  <section class="panel">
    <div class="modes" id="modes"></div>
    <div class="ctrl">
      <label class="pgroup" data-m="1">节拍 BPM <output id="obpm">90</output>
        <input type="range" id="bpm" min="40" max="200" step="1" value="90"></label>
      <label class="pgroup" data-m="1,4">摆幅 (度) <output id="oamp">30</output>
        <input type="range" id="amp" min="5" max="90" step="1" value="30"></label>
      <label class="pgroup" data-m="2">呼吸周期 (秒) <output id="oper">10</output>
        <input type="range" id="per" min="4" max="20" step="1" value="10"></label>
      <label class="pgroup" data-m="5">目标角度 <output id="oang">0</output>
        <input type="range" id="angle" min="0" max="359" step="1" value="0"></label>
    </div>
    <div class="acts">
      <button class="go" onclick="cmd('go')">GO</button>
      <button onclick="cmd('stop')">停止</button>
      <button onclick="cmd('zero')">归零</button>
      <button class="danger" onclick="cmd('estop')">急停</button>
    </div>
    <div class="tip" id="tip"></div>
  </section>
</main>
<footer>ESP32-S2 + DRV8825 + NEMA17 · 1/32 微步 · 6400 步/圈 · 直驱无齿轮</footer>
</div>
<script>
var NAMES=['轮盘','节拍器','呼吸','陀螺','扫描','手动'];
var TIPS=[
 '按 GO 抽签，转盘会转 2~4 圈后停在某一格。',
 '跟着节拍左右摆动，BPM 40~200，摆幅可调。',
 '10 秒一个呼吸周期，转盘缓慢前后摆，跟着放空。',
 '按 GO 加速到最高转速，再自由滑停。',
 '在正负摆幅之间连续来回扫描。',
 '拖到目标角度后按 GO，转盘会就近转过去。'];
var S={m:0,a:0,v:0,p:0,busy:0,en:1,landed:-1,bpm:90,amp:30,per:10,spd:9000};
var drag=false;

function cmd(k,v){
  fetch('/api/set?k='+encodeURIComponent(k)+(v===undefined?'':'&v='+encodeURIComponent(v)),{cache:'no-store'})
    .catch(function(){});
}
function buildModes(){
  var box=document.getElementById('modes');
  NAMES.forEach(function(n,i){
    var b=document.createElement('button');
    b.textContent=(i+1)+' · '+n;
    b.dataset.i=i;
    b.onclick=function(){cmd('mode',i)};
    box.appendChild(b);
  });
}
function bindRange(id,key,out){
  var el=document.getElementById(id);
  el.addEventListener('input',function(){
    drag=true;
    document.getElementById(out).textContent=el.value;
    cmd(key,el.value);
  });
  el.addEventListener('change',function(){drag=false});
}
function setRange(id,key,out,val){
  var el=document.getElementById(id);
  if(document.activeElement!==el) el.value=Math.round(val);
  document.getElementById(out).textContent=Math.round(val);
}
function render(){
  document.querySelectorAll('#modes button').forEach(function(b){
    b.classList.toggle('on', +b.dataset.i===S.m);
  });
  document.getElementById('ang').textContent=S.a.toFixed(1)+'°';
  document.getElementById('rpm').innerHTML=(S.v/6400).toFixed(2)+'<i>r/s</i>';
  document.getElementById('pos').textContent=S.p;
  var st=document.getElementById('st');
  if(!S.en){st.textContent='已断电';st.className='pill off';}
  else if(S.busy){st.textContent='运行中';st.className='pill run';}
  else {st.textContent='就绪';st.className='pill ok';}
  var r=document.getElementById('res');
  if(S.m===0&&S.landed>=0){
    r.textContent='落在 '+(S.landed+1)+' 号格';
    r.classList.add('show');
  }else{
    r.classList.remove('show');
  }
  document.getElementById('tip').textContent=TIPS[S.m]||'';
  document.querySelectorAll('.pgroup').forEach(function(g){
    g.style.display=g.dataset.m.split(',').indexOf(String(S.m))>=0?'':'none';
  });
  if(!drag){
    setRange('bpm','bpm','obpm',S.bpm);
    setRange('amp','amp','oamp',S.amp);
    setRange('per','per','oper',S.per);
  }
  draw();
}
function draw(){
  var c=document.getElementById('cv');
  var w=c.clientWidth||360, dpr=window.devicePixelRatio||1;
  if(c.width!==Math.round(w*dpr)){c.width=Math.round(w*dpr);c.height=Math.round(w*dpr);}
  var g=c.getContext('2d');
  g.setTransform(dpr,0,0,dpr,0,0);
  g.clearRect(0,0,w,w);
  var cx=w/2, cy=w/2, R=w*0.43, r0=R*0.17;
  for(var i=0;i<12;i++){
    var a0=-Math.PI/2+i*Math.PI/6, a1=a0+Math.PI/6;
    g.beginPath();
    g.arc(cx,cy,R,a0,a1);
    g.arc(cx,cy,r0,a1,a0,true);
    g.closePath();
    g.fillStyle=(S.landed===i)?'rgba(34,211,238,.17)':(i%2?'#0f1923':'#0b131b');
    g.fill();
    g.strokeStyle='#1e3040';g.lineWidth=1;g.stroke();
    var am=a0+Math.PI/12, rr=(R+r0)/2;
    g.save();
    g.translate(cx+rr*Math.cos(am),cy+rr*Math.sin(am));
    g.fillStyle=(S.landed===i)?'#22d3ee':'#7d93a8';
    g.font='700 '+Math.round(w*0.045)+'px ui-monospace,monospace';
    g.textAlign='center';g.textBaseline='middle';
    g.fillText(i+1,0,0);
    g.restore();
  }
  // 三角形本身就朝上画，旋转量就是当前角度；多加 -90° 会让指针偏 3 格
  var ang=S.a*Math.PI/180;
  g.save();
  g.translate(cx,cy);
  g.rotate(ang);
  g.beginPath();
  g.moveTo(0,-R*1.005);
  g.lineTo(-R*0.075,-R*0.66);
  g.lineTo(R*0.075,-R*0.66);
  g.closePath();
  g.fillStyle='#f0a742';
  g.shadowColor='rgba(240,167,66,.8)';g.shadowBlur=16;
  g.fill();
  g.restore();
  g.beginPath();
  g.arc(cx,cy,r0*0.82,0,Math.PI*2);
  g.fillStyle='#070a0e';g.fill();
  g.strokeStyle='rgba(34,211,238,.55)';g.lineWidth=1.5;g.stroke();
  g.fillStyle='#22d3ee';
  g.font='700 '+Math.round(w*0.028)+'px ui-monospace,monospace';
  g.textAlign='center';g.textBaseline='middle';
  g.fillText('SPIN',cx,cy);
}
function poll(){
  fetch('/api/state',{cache:'no-store'}).then(function(r){return r.json()})
    .then(function(j){S=j;render();})
    .catch(function(){document.getElementById('st').textContent='已断开';
      document.getElementById('st').className='pill off';});
}
buildModes();
bindRange('bpm','bpm','obpm');
bindRange('amp','amp','oamp');
bindRange('per','per','oper');
bindRange('angle','angle','oang');
setInterval(poll,140);
poll();
window.addEventListener('resize',draw);
</script>
</body></html>)HTML";
