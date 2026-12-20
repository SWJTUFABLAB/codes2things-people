use <dials.scad>
part="assembly";
W=211; D=171; H=112; $fn=48;
boardL=34.3; boardW=25.4; usbZ=11; // adjust to board and mounted headers
jackW=14.2; jackH=13; neck=10; jackTotal=37.29; noseL=9; terminalL=5; jackL=jackTotal-noseL-terminalL; // height and segment lengths provisional
module block(x,y,z,a,b,c){translate([x,y,z])cube([a,b,c]);}
module shell(w,d,h,r){hull()for(x=[r,w-r],y=[r,d-r])translate([x,y,0])cylinder(r=r,h=h);}
module axial(x,y,z,d,l){translate([x,y,z])rotate([-90,0,0]) cylinder(d=d,h=l);}
module base(){difference(){
union(){difference(){shell(W,D,H,7);translate([3,3,3])shell(W-6,D-6,H,4);}
 // 平底支座只托静止机身，后端止于圆盘以前
 block(135,12,3,42,29.5,32);
 for(x=[132.5,177.3])block(x,13,3,2.2,27,38);
 // PCB 两条边缘支座；前挡为外壳侧壁，尾挡承受插入力
 for(y=[133,133+boardW-1.4])block(3,y,3,boardL+0.6,1.4,5);
 block(3+boardL+0.6,133,3,2.5,boardW,8);
 for(y=[130.8,133+boardW+0.3])block(3,y,3,boardL,2,8);
 // DC方身两侧挡墙与后挡；前端肩部靠开孔内壁
 for(x=[110-jackW/2-2.4,110+jackW/2+.4])block(x,D-3-jackL,3,2,jackL,jackH);
 block(110-jackW/2,D-3-jackL-2.6,3,1.5,2,jackH-2);
 block(110+jackW/2-1.5,D-3-jackL-2.6,3,1.5,2,jackH-2);
}
 axial(156,-1,56,26,6);
 translate([-1,133+boardW/2,usbZ])rotate([0,90,0])cube([7,15,10],center=true);
 axial(110,D-4,3+jackH/2,neck+.6,6);
 for(x=[31,86],y=[15,90])block(x,y-1,-1,6,2.4,6);
}}
module lid(){shell(W,D,2.6,7);translate([3.35,3.35,2.59])difference(){shell(W-6.7,D-6.7,3,4);translate([2,2,-1])shell(W-10.7,D-10.7,6,2);}}
module parts(k){
 if(k=="base")base();if(k=="lid")lid();if(k=="dial")dial();if(k=="pointer")pointer();if(k=="gauge")gauge();
 if(k=="dcstrap")cube([jackW+4.8,8,2]);
 if(k=="motor"){block(135,12,35,42,29.5,42);axial(156,-8,56,5,59.5);axial(156,-7,56,12,11);axial(156,44,56,42,5);}
 if(k=="driver") {block(13,18,3,96,58,27);block(13,76,8,96,11,16);}
 if(k=="board"){block(3.2,133,8,boardL,boardW,1.6);block(2.5,141,9.6,8,9,3);for(y=[135,155])block(11,y,9.6,24,2,7);}
 if(k=="jack"){
  tail=D-3-jackL;
  block(104.8,tail-terminalL,4,10.4,terminalL+.1,9);
  block(110-jackW/2,tail,3,jackW,10,jackH);
  hull(){block(110-jackW/2,tail+9,3.4,jackW,1,jackH-.8);
         axial(110,D-4,3+jackH/2,neck+.8,1);}
  for(i=[1:4])axial(110,D-4-i*2,3+jackH/2,neck+1+i*.36,.8);
  difference(){axial(110,D-3.1,3+jackH/2,neck,noseL+.1);
               axial(110,D-3,3+jackH/2,5.5,noseL+1);}
  axial(110,D-3.2,3+jackH/2,2.1,noseL-1);
 }
}
module placed(k){
 if(k=="lid")translate([0,D,H+2.6])rotate([180,0,0])lid();
 else if(k=="dial")translate([156,0,56])rotate([90,0,0])dial();
 else if(k=="pointer")translate([156,-10.5,56])rotate([90,0,0])rotate([0,180,0])pointer();
 else if(k=="dcstrap")translate([110-jackW/2-2.4,D-18,3+jackH])parts(k);
 else parts(k);}
if(part=="assembly")for(k=["base","lid","dial","pointer","dcstrap","motor","driver","board","jack"])placed(k);
else parts(part);
