const {chromium}=require('playwright');
(async()=>{
 const browser=await chromium.launch({executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--no-proxy-server']});
 try{
 const p=await browser.newPage({viewport:{width:375,height:760},isMobile:true});
 p.on('pageerror',e=>console.error(e));
 await p.goto('http://192.168.4.1/');
 const state=async()=>await p.evaluate(async()=>await(await fetch('/state')).json());
 const check=async name=>{await p.waitForFunction(name=>document.querySelector('#status').textContent===name,name,{timeout:7000});console.log(name,await state())};
 if(!(await state()).sim)throw Error('not simulation');
 await check('待机');
 console.log('width',await p.evaluate(()=>document.body.scrollWidth));
 await p.fill('#rpm','150');await p.fill('#hold','2');await p.fill('#wait','2');
 await p.click('#start');
 for(const name of ['等待启动','加速中','恒速中','减速中','已完成'])await check(name);
 await p.fill('#wait','0');await p.click('#start');await check('加速中');await p.click('#stop');await check('已停止');
 console.log('invalid',await p.evaluate(async()=> (await fetch('/start',{method:'POST',headers:{'X-Spin':'1'},body:new URLSearchParams({rpm:601,hold:2,wait:0})})).status));
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
