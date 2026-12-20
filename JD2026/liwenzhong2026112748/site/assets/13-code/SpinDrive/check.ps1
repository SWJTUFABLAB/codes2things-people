$ErrorActionPreference='Stop'
$src=Get-Content "$PSScriptRoot/SpinDrive.ino" -Raw
$code=@'
#include <cassert>
#include <algorithm>
#include <cstdint>
using std::min;
using QueueHandle_t=int;
bool tripped=false,driveReady=true,key=true;
int hzOut=0;
uint32_t tick=10;
bool digitalRead(int){return key;}
bool drive(int x){assert(x>=40&&x<=4000);hzOut=x;return true;}
void haltDrive(){hzOut=0;}
uint32_t millis(){return tick;}
'@
$code+="`n"+$src.Substring($src.IndexOf('enum Phase'),$src.IndexOf('void receive')-$src.IndexOf('enum Phase'))
$code+=$src.Substring($src.IndexOf('bool online'),$src.IndexOf('bool pending')-$src.IndexOf('bool online'))
$code+=@'
int main(){
 seen=true;rx.seq=1;rx.cmd=1;rx.hold=2;rx.wait=3;
 rx.rpm=601;updateMotor();assert(!hzOut&&!active(tx.phase));
 for(int r:{60,150,300,600}){
  ++rx.seq;rx.rpm=r;int ramp=r*1000/75;
  for(int t=0;t<=5000+2*ramp;t++){
   lastRx=++tick;updateMotor();
   if(t<3000)assert(!hzOut&&tx.phase==WAITING);
   if(t>=3000+ramp&&t<5000+ramp)assert(hzOut==r*400/60&&tx.phase==HOLD);
  }
  assert(!hzOut&&tx.phase==DONE);
  updateMotor();assert(!hzOut);
 }
 rx.wait=0;rx.seq++;updateMotor();assert(hzOut==40);
 tick+=651;updateMotor();assert(!hzOut&&tx.phase==LOST);
 lastRx=tick;updateMotor();assert(!hzOut);
 rx.seq++;updateMotor();assert(hzOut);key=false;updateMotor();assert(!hzOut);
 key=true;rx.seq++;updateMotor();assert(hzOut);
 rx.cmd=2;rx.seq++;updateMotor();assert(!hzOut&&tx.phase==STOPPED);
 rx.cmd=1;rx.seq--;updateMotor();assert(!hzOut);
}
'@
$d=New-Item -ItemType Directory -Force "$env:TEMP/SpinDrive-host"
$vs=Get-ChildItem 'C:\Program Files*\Microsoft Visual Studio\*\*\Common7\Tools\VsDevCmd.bat' | Select-Object -First 1
Push-Location $d
try{
 Set-Content test.cpp $code -Encoding ASCII
 cmd.exe /d /c "call `"$($vs.FullName)`" -arch=x64 >nul && cl /nologo /EHsc /std:c++17 test.cpp && test.exe"
 if($LASTEXITCODE){throw 'Failed'}
 Write-Output 'Host tests passed'
}finally{Pop-Location}
