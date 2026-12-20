const char page[] PROGMEM=R"SPIN(<!doctype html>
<html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>SpinLab · 旋涂台</title>
<style>
*{box-sizing:border-box}body{margin:auto;max-width:520px;padding:16px;background:#f1f5f4;color:#152f33;font:15px system-ui;font-variant-numeric:tabular-nums}
header,section,footer,label,.line{display:flex;align-items:center;justify-content:space-between}header{padding:6px 2px 18px;font-weight:700;font-size:23px;letter-spacing:-1px}small{font-size:12px;letter-spacing:.5px;font-weight:500}
#link{font-size:13px;letter-spacing:0;color:#8c5020}#link.ok{color:#007454}
article,form{border-radius:22px;padding:20px}article{background:#0a3337;color:white}#status{font-size:19px;font-weight:650;color:#84f2ce}article small{color:#bbd4d1}section{margin:16px 0 6px}b{font-size:46px;letter-spacing:-2px;font-weight:550}section div{display:grid;gap:3px}section div+div{text-align:right}svg{width:100%;height:64px;display:block;margin-top:10px}
form{background:white;margin:14px 0;padding-bottom:14px}h2{font-size:17px;margin:0}label{margin:12px 0 3px}input[type=number]{width:84px;background:#eef5f3;border:1px solid #dbe8e6;border-radius:9px;padding:6px;color:inherit;text-align:center;font:bold 17px system-ui}input[type=range]{width:100%;margin:0;accent-color:#00836b;height:24px}
p{margin:12px 0 0;color:#526c6c;font-size:13px;line-height:1.6}footer{gap:10px;position:sticky;bottom:0;background:#f1f5f4;padding:6px 0 12px}button{border:0;border-radius:15px;background:#006e59;color:white;padding:16px 0;font:bold 17px system-ui;flex:1.5}#stop{background:#ffe2da;color:#a02c16;flex:1}button:disabled{opacity:.45}#msg{color:#a02c16;margin:0}button:active{transform:scale(.98)}
</style>
<header>SpinLab <span id="link">● 正在连接</span></header>
<article><div class="line"><span id="status">读取中</span><small>空轴实机 · 400 脉冲/圈</small></div>
<section><div><small>指令转速 / RPM</small><b id="speed">—</b></div><div><small>剩余 / 秒</small><b id="left">—</b></div></section>
<svg viewBox="0 0 320 64" preserveAspectRatio="none" aria-label="最近约二十秒的指令转速"><path d="M0 4H320M0 32H320M0 60H320" stroke="#305357"/><polyline id="trace" fill="none" stroke="#74efc1" stroke-width="2.5" stroke-linejoin="round"/></svg></article>
<form id="settings"><div class="line"><h2>旋涂参数</h2><small id="total"></small></div>
<label>目标转速 · RPM<input type="number" id="rpm" min="60" max="600" value="60" required></label>
<input aria-label="调节转速" type="range" min="60" max="600" value="60" id="slide">
<label>恒速时间 · 秒<input type="number" id="hold" min="1" max="300" value="2" required></label>
<label>启动延迟 · 秒<input type="number" id="wait" min="0" max="60" value="3" required></label>
<p id="note"></p></form><div role="alert" id="msg"></div>
<footer><button id="start" form="settings" disabled>启动电机</button><button id="stop" type="button">■ 停止</button></footer>
<script>
const $=id=>document.getElementById(id),f=$('settings'),ph=['待机','等待启动','加速中','恒速中','减速中','已完成','已停发脉冲','断联中止'];
const client=Array.from(crypto.getRandomValues(new Uint8Array(8)),n=>n.toString(16).padStart(2,'0')).join('');
let nonce=0;
let hist=[],busy=false,generation=0;
function preview(){
 let r=+$('rpm').value/75;
 $('slide').value=$('rpm').value;
 $('total').textContent=f.checkValidity()?'预计 '+(r*2+(+$('hold').value)+(+$('wait').value)).toFixed(1)+' 秒':'检查输入';
 $('note').textContent='加速和减速各 '+r.toFixed(1)+' 秒，已计入总时间。请保持本页在前台。断联会停发脉冲，紧急情况请切断驱动电源。';
}
$('slide').oninput=()=>$('rpm').value=$('slide').value;f.oninput=preview;preview();
function render(s,plot){
 let ok=s&&s.online&&s.sim===0;
 if(ok)nonce=s.nonce;
 $('link').textContent=!s?'● 网页断连':ok?'● 双板在线':'● 电机板离线';
 $('link').className=ok?'ok':'';
 $('status').textContent=!ok?'状态未知':!s.ready?'驱动未就绪':s.pending?'等待确认':ph[s.phase];
 $('speed').textContent=ok?s.rpm:'—';$('left').textContent=ok?s.left:'—';
 $('start').disabled=!ok||!s.ready||busy||s.pending||(s.phase>=1&&s.phase<=4);
 if(!ok)hist=[];else if(plot){hist.push(s.rpm);if(hist.length>41)hist.shift()}
 $('trace').setAttribute('points',hist.map((v,i)=>(320-8*(hist.length-i-1))+','+(60-v*56/600)).join(' '));
}
async function request(path,body){
 let ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),2500);
 try{let res=await fetch(path,{signal:ctl.signal,cache:'no-store',...(body?{method:'POST',headers:{'X-Spin':'1'},body}:{})});
 if(!res.ok)throw Error(res.status);return await res.json()}finally{clearTimeout(timer)}
}
async function poll(){
 let g=generation;
 if(!busy)try{let s=await request('/state?client='+client);if(g===generation)render(s,true)}catch{if(g===generation)render(null)}
 setTimeout(poll,430);
}
async function send(run){
 let g=++generation;busy=true;$('start').disabled=true;$('msg').textContent='';
 let data=new URLSearchParams({nonce,client});if(run)for(let k of ['rpm','hold','wait'])data.set(k,$(k).value);
 try{let s=await request(run?'/drive':'/stop',data);if(g===generation)render(s,false)}
 catch{if(g===generation)$('msg').textContent='指令未确认，请查看两块板的连接和当前状态。'}
 finally{if(g===generation)busy=false}
}
f.onsubmit=e=>{e.preventDefault();if(!$('start').disabled&&confirm('确认启动真实电机？仅限固定空轴。\n'+$('rpm').value+' RPM · 恒速 '+$('hold').value+' 秒 · 延迟 '+$('wait').value+' 秒'))send(true)};$('stop').onclick=()=>send(false);poll();
</script></html>)SPIN";
