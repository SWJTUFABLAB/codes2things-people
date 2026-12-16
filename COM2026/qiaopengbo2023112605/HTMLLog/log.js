const lessons = [
 ['01_helloworld','串口问候','Serial','串口波特率设为 115200。每隔半秒，监视器里就多出一行 helloworld!。','Serial.println("helloworld!");\ndelay(500);',['效果图.png']],
 ['02_digtialwrite','LED 闪烁','digitalWrite','把 GPIO 40 设为输出，高、低电平各保持 100 ms，LED 每秒闪 5 次。','digitalWrite(LEDPIN, HIGH);\ndelay(100);\ndigitalWrite(LEDPIN, LOW);\ndelay(100);',['效果图.jpg']],
 ['03_digtialread','按键输入','digitalRead','每 100 ms 读取一次 GPIO 40。按下和松开按键，串口绘图器上出现高低交替的波形。','in = digitalRead(BUTTONPIN);\nSerial.println(in);',['效果图.png']],
 ['04_analogwritefading','五档调光','PWM','用 10 位 PWM 控制 LED。输出从 768 逐档降到 64，每档停 100 ms，然后重新亮起。','analogWriteResolution(APIN, 10);\nanalogWrite(APIN, 768);\ndelay(100);\nanalogWrite(APIN, 512);',[]],
 ['05__analogread','模拟量采样','analogRead','GPIO 4 每秒采样 10 次。12 位读数范围是 0 到 4095，可以看出输入电压变化的幅度。','analogReadResolution(12);\nin = analogRead(APIN);\nSerial.println(in);',['效果图.png']],
 ['06_WIFI','网页开关灯','Wi-Fi','开发板连上 Wi-Fi 后，在浏览器打开串口显示的地址。点击网页上的开关，/H 和 /L 分别让 GPIO 15 输出高、低电平。','if (currentLine.endsWith("GET /H")) {\n  digitalWrite(15, HIGH);\n}',['效果1.png','效果2.png']],
 ['07_Servo','舵机往返','ESP32Servo','信号线接 GPIO 5。舵机先回到 90°，随后在 0° 和 180° 之间往返，每次走 1°，间隔 15 ms。','for (pos = 0; pos <= 180; pos += 1) {\n  myservo.write(pos);\n  delay(15);\n}',[]],
 ['08_httpServo','网页控制舵机','HTTP','把网页开关灯和舵机控制合在一起。浏览器发送 /R 或 /L，开发板把脉宽切换到 0.5 ms 或 2.5 ms，舵机转向对应的一端。','int duty180 = 4096*2.5/20;\nledcWrite(SERVO_PIN, duty180);',[]]
];
const dialog = document.querySelector('dialog');
const article = dialog.querySelector('article');
const mid = 'love_mailbox（中期）/';
function photo(path,alt){
 return '<a class="media" href="'+path+'" target="_blank" rel="noopener"><img src="'+path+'" alt="'+alt+'"></a>';
}
function movie(path){
 return '<video controls playsinline preload="metadata" src="'+path+'#t=0.1"></video><a href="'+path+'" download>下载视频 ↓</a>';
}
function file(path,label){
 return '<a href="'+path+'" download>'+label+' ↓</a>';
}
lessons.forEach(([folder,name,tech],i)=>{
 document.querySelector('#lessons').insertAdjacentHTML('beforeend','<button class="row" data-page="'+i+'"><strong>'+folder.slice(0,2)+'</strong><b>'+name+'</b><small>'+tech+'</small><i>↗</i></button>');
});
function openPage(page){
 article.replaceChildren();
 const category = document.querySelector('#category');
 if(page==='mid'||page==='me'){
  category.textContent = page==='mid'?'中期创客项目':'个人简介 · 课程小结';
  article.append(document.getElementById(page).content.cloneNode(true));
  if(page==='mid'){
   document.querySelector('#assembly').innerHTML=photo(mid+'assembly_diagram.png','盒体内部与装配分解图');
   document.querySelector('#wiring').innerHTML=photo(mid+'wiring_diagram.png','光敏电阻、按键与舵机接线图');
   document.querySelector('#test').innerHTML=movie(mid+'视频.mp4');
   document.querySelector('#files').innerHTML=file(mid+'love_mailbox/love_mailbox.ino','源码')+['box.3mf','box.stl','lid.stl','heart.stl'].map(f=>file(mid+f,f)).join('');
  }
 }else{
  const i=Number(page);
  const [folder,name,tech,description,code,images]=lessons[i];
  category.textContent='作业 '+folder.slice(0,2)+' / '+tech;
  article.innerHTML='<h2 id="title">'+name+'</h2><p>'+description+'</p><pre></pre>'+file(folder+'/'+folder+'.ino','下载源码')+ (i>=3?movie('demo'+(i+1)+'.mp4'):'')+images.map(f=>photo(folder+'/'+f,name+' · '+f.split('.')[0])).join('');
  article.querySelector('pre').textContent=code;
  article.insertAdjacentHTML('beforeend','<button class="next tag" data-page="'+(i===7?'mid':i+1)+'">'+(i===7?'中期项目':'下一份作业')+' →</button>');
 }
 if(!dialog.open) dialog.showModal();
 dialog.scrollTop=0;
 dialog.querySelector('button').focus({preventScroll:true});
}
document.addEventListener('click',event=>{
 const button=event.target.closest('[data-page]');
 if(button) openPage(button.dataset.page);
});
dialog.addEventListener('close',()=>article.replaceChildren());
dialog.addEventListener('click',event=>{
 if(event.target===dialog){
  const r=dialog.getBoundingClientRect();
  if(event.clientX<r.left||event.clientX>r.right||event.clientY<r.top||event.clientY>r.bottom) dialog.close();
 }
});

// 印刷网点和剪纸轮廓
const ctx=document.querySelector('canvas').getContext('2d');
ctx.scale(2,2);
const ink='#0a090a', paper='#fffdf7', red='#ed1028';
function shape(d,fill,stroke=ink,width=0){
 const path=new Path2D(d);
 ctx.fillStyle=fill;
 ctx.fill(path);
 if(width){
  ctx.strokeStyle=stroke;
  ctx.lineWidth=width;
  ctx.stroke(path);
 }
}
function star(x,y,r,angle,color){
 ctx.save();
 ctx.translate(x,y);
 ctx.rotate(angle);
 ctx.scale(r/50,r/50);
 shape('M0 -50 L12 -15 51 -15 20 7 32 48 0 22 -32 48 -20 7 -51 -15 -12 -15Z',color,ink,5);
 ctx.restore();
}
shape('M32 373L176 247 44 229 204 198 59 55 296 163 370 8 408 139 620 26 529 158 712 129 552 236 695 288 479 310 519 467 320 382 82 489 163 327Z',ink);
shape('M73 342L232 208 140 125 333 197 577 76 488 190 647 159 482 267 610 290 327 367 138 442 216 309Z',paper);
star(90,155,37,-.35,paper);
star(619,345,48,.36,paper);
star(573,409,19,-.1,red);
star(201,55,24,.4,ink);
ctx.save();
ctx.translate(353,291);
ctx.rotate(-.17);
ctx.translate(-353,-291);
shape('M154 208L338 152 556 219 545 409 394 488 149 391Z',ink,paper,25);
shape('M154 208L338 152 556 219 545 409 394 488 149 391Z',ink,ink,9);
shape('M155 222L393 282 393 472 157 384Z',paper);
shape('M400 291L548 228 539 400 400 473Z','#bab8b7');
ctx.save();
ctx.clip(new Path2D('M400 291L548 228 539 400 400 473Z'));
ctx.fillStyle=ink;
for(let y=222;y<478;y+=7)for(let x=395;x<560;x+=7){
 ctx.beginPath();
 ctx.arc(x+(y%2)*3,y,1.2+(550-x)/110,0,7);
 ctx.fill();
}
ctx.restore();
shape('M149 209L337 149 561 218 394 287Z',paper,ink,9);
shape('M149 222L394 301 556 234 556 245 394 313 150 234Z',ink);
shape('M202 207L259 189 465 249 411 269Z',ink);
shape('M431 201q23 -13 41 2q-14 16 -41 -2',red,ink,5);
shape('M319 235L319 173 347 185 348 244Z',red,ink,7);
const heart='M334 216C294 171 192 114 236 52Q285 1 335 69C384 6 464 50 442 108Q434 137 334 216Z';
shape(heart,ink,paper,25);
shape(heart,red,ink,10);
shape('M246 97Q237 59 278 54Q252 67 246 97',paper);
shape('M334 206L412 124 354 165 306 153Z','#a50720');
shape('M219 282L332 318 332 391 219 351Z',red,ink,7);
shape('M219 282L273 340 332 318 M219 351L257 323 M332 391L291 335','transparent',ink,6);
shape('M444 414L480 397 480 410 444 427Z',ink);
ctx.restore();
