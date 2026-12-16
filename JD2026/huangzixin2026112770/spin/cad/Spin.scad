// SPIN / S2   •   低速教学原型 R1   •   OpenSCAD 2021.01   •   mm
// 改参数后 F6 导出。打印态已经朝向热床。除 assembly 以外均为局部坐标。
// [输出]
part = "assembly"; // [assembly,base,bowl,rotor,collar,ring,disc,gauge,lid,motor,switch,ring3]
// [实物量取，当前是中期模型的参考包络，并非卡尺记录]
motor_w = 42;
motor_len = 29.5;
rear_d = 42;
rear_depth = 10;
gear_od = 12;      // 跨齿顶，试配前必量
gear_z = 8;        // 前面到齿轮近端
gear_len = 11;
tip = 1.5;         // 轴尖超齿轮前端，按两版中较大值
shaft_d = 5;
fit = 0.10;        // 套孔直径增量，三档试配后再改
clamp = 0.14;      // 外锥与箍圈的直径过盈，需同材料试配
// [试片和加工]
sample_d = 50;
sample_t = 1;
sample_clearance = 0.5;
pilot = 2.65;      // M3 塑料底孔，攻丝前以小料试螺纹
segments = 96;
/* [Hidden] */
$fn = segments;
e = 0.05;
h = 48;                 // 电机前端面距桌
back = h-motor_len;
seat = motor_w+0.8;
reach = gear_z+gear_len;
deck = reach+4;         // 托盘下表面相对电机前端
jaw = gear_len-0.5;
hubD = gear_od+8;
bore = gear_od+fit;
lockD = hubD+4;
throat = lockD+5;
dam = throat+6;
skirt = dam+6;
lipH = deck-6.5;
dishH = 44;
rotorD = sample_d+20;
pitch = sample_d/2+5.5;
assert(back-rear_depth-4>=2,"rear tail hits base");
assert(seat/2-(rear_d+3)/2/sqrt(2)>3,"insufficient corner bearing");
assert(gear_len>=9 && gear_z>=5 && tip+1<=4,"remeasure axial stack");
assert(gear_z+0.5>3.6+1 && deck-14>3.6+1,"rotor hits floor");
assert(skirt+4<pitch*2-7 && rotorD<=84,"check skirt and cap screws");
assert(dam<motor_w-2 && throat+3<motor_w,"check motor face and central chimney");
assert(deck+5.4+max(3,sample_t)+2.6+3<dishH-3,"check lid clearance");
assert(sample_t>=0.6 && sample_t<=3.5 && abs(fit)<=0.6,"recheck fit");
module at4(x,y){for(i=[-1,1],j=[-1,1])translate([i*x,j*y,0])children();}
module radial4(r){for(a=[0:90:270])rotate([0,0,a])translate([r,0,0])children();}
module z(t){translate([0,0,t])children();}
module box(w,d,t){translate([-w/2,-d/2,0])cube([w,d,t]);}
module rounded(w,d,t,r){hull()at4(w/2-r,d/2-r)cylinder(r=r,h=t,$fn=32);}
module annulus(od,id,t){difference(){cylinder(d=od,h=t);z(-e)cylinder(d=id,h=t+2*e);}}
module base(){
    difference(){
        union(){
            rounded(134,134,4,10);
            // 四角承重、方壁止转，后盘和轴悬空。线从 +Y 出。
            z(3.9)difference(){
                rounded(seat+10,seat+10,h-3.9,5);
                z(-e)cylinder(d=rear_d+3,h=h);
                z(back-3.9)box(seat,seat,motor_len+1);
                translate([0,seat/2,0])box(32,16,h+1);
            }
            at4(50,50)z(3.9)cylinder(d=16,h=h-3.9,$fn=48);
            // 对角加强筋，避开出线口
            for(a=[45:90:315])rotate([0,0,a])translate([32, -1.8,3.9])cube([36,3.6,h-3.9]);
        }
        at4(50,50)z(h-13)cylinder(d=pilot,h=14,$fn=32);
        // 四个台面固定槽。可用夹具压紧底边。
        radial4(57)hull()for(k=[-6,6])translate([0,k,-e])cylinder(d=5.6,h=5,$fn=24);
        // 后出线口两侧束线孔
        for(x=[-12,12])translate([x,36,-e])box(3,7,5);
    }
}
module bowl(){
    difference(){
        union(){
            cylinder(d=114,h=3.6);
            z(3.5)annulus(114,108,dishH-3.5);
            z(3.5)cylinder(d=dam,h=lipH-3.5);
            // 四角耳位固定于底座立柱，湿区底面不穿螺钉
            for(a=[45:90:315])rotate([0,0,a])hull()
                for(x=[53,50*sqrt(2)])translate([x,0,0])cylinder(d=16,h=4,$fn=48);
            // 左右耳柱固定透明盖
            for(i=[-1,1],j=[-1,1])hull(){
                translate([i*56,j*28,0])cylinder(d=14,h=dishH,$fn=48);
                translate([i*49,j*24.5,0])cylinder(d=8,h=dishH,$fn=32);
            }
            // 前方干区，支架面到中心 63，背面两条穿带槽
            translate([0,-57,0])box(36,12,4);
            translate([0,-61.5,0])box(36,3,dishH-2);
            for(i=[-1,1])translate([i*16.5,-62,0])cube([2,4,20]);
        }
        z(-e)cylinder(d=throat,h=dishH+1);
        at4(50,50)z(-e)cylinder(d=3.5,h=6,$fn=32);
        at4(56,28)z(dishH-13)cylinder(d=pilot,h=14,$fn=32);
        for(i=[-1,1])translate([i*13,-61.5,13])box(3.4,4,27);
    }
}
// 四缝锥套近根部有无缝承力段。z=0 对应齿轮远端，z=jaw 对应齿轮近端+0.5
module socket(d){
    difference(){
        cylinder(d1=hubD,d2=hubD-1.2,h=jaw);
        z(-e)cylinder(d=d,h=jaw+2*e);
        for(a=[0,90])rotate([0,0,a])z(1.2)box(hubD+2,1.2,jaw);
    }
}
module rotor(){
    difference(){
        union(){
            cylinder(d=rotorD,h=5.4);
            z(5.3)annulus(skirt+4,skirt,14.1);
            z(5.3)cylinder(d=hubD,h=4.2);
            z(9.4)socket(bore);
            // overlap root 0.10 mm to prevent disconnected shells in mesh export
        }
        z(9.4)cylinder(d=bore,h=0.25);
        z(9.4-tip-1)cylinder(d=shaft_d+1.6,h=tip+1.3);
        radial4(pitch)z(-e)cylinder(d=pilot,h=5.6,$fn=32);
    }
}
module collar(){
    // 床面为大口，装机时大口朝托盘。轴向覆盖套筒局部 0.6 至 jaw-0.6
    l = jaw-1.2;
    difference(){
        cylinder(d=lockD,h=l);
        z(-e)cylinder(d1=hubD-1.2*(0.6-e)/jaw-clamp,
                      d2=hubD-1.2*(jaw-0.6+e)/jaw-clamp,h=l+2*e);
    }
}
module ring(t){
    // 外平面朝床，装机后翻面；四个孔配等长等重螺钉，台阶罩住样片
    difference(){
        cylinder(d=rotorD,h=2.6+t);
        z(-e)cylinder(d=sample_d-4,h=t+4);
        z(2.6)cylinder(d=sample_d+sample_clearance,h=t+1);
        radial4(pitch)z(-e)cylinder(d=3.5,h=t+4,$fn=32);
    }
}
module gauge(){
    // 独立试配件，按外侧小缺口个数 1/2/3 辨认，孔增量 fit-0.15 / fit / fit+0.15
    for(i=[-1:1])translate([i*(hubD+5),0,0])difference(){
        union(){socket(bore+i*0.15);annulus(hubD+3,bore+i*0.15,1.2);}
        for(j=[0:i+1])rotate([0,0,30+15*j])translate([(hubD+3)/2,0,-e])cylinder(d=2,h=1.5,$fn=20);
    }
}
module lid(){difference(){rounded(144,144,3,5);at4(56,28)z(-e)cylinder(d=3.8,h=4,$fn=32);}}
module motor(){ // 占位包络，齿轮不模拟真实齿形
    z(-motor_len)rounded(motor_w,motor_w,motor_len,3);
    z(-motor_len-7.5)cylinder(d=rear_d,h=5);
    z(-motor_len-rear_depth)cylinder(d=shaft_d,h=motor_len+rear_depth+reach+tip);
    z(gear_z)cylinder(d=gear_od,h=gear_len);
    cylinder(d=22,h=2);
}
module sensor(){translate([0,-66,dishH-13])box(20,6,10);
 translate([0,-66,dishH-3])box(4,3,3);}
module assembly(){
    color("#23374B")base();
    z(h){
        color("#687884")motor();
        color("#70B6AB")bowl();
        color("#EE8A3A")z(reach-0.6)rotate([180,0,0])collar();
        color("#167C78")z(deck+5.4)rotate([180,0,0])rotor();
        color("#B9D5DE")z(deck+5.4)cylinder(d=sample_d,h=sample_t);
        color("#193E51")z(deck+5.4+sample_t+2.6)rotate([180,0,0])ring(sample_t);
        color("#EE8A3A")sensor();
        color("#B5DBDF",.24)z(dishH)lid();
    }
}
if(part=="assembly")assembly();
if(part=="base")base();
if(part=="bowl")bowl();
if(part=="rotor")rotor();
if(part=="collar")collar();
if(part=="ring")ring(sample_t);
if(part=="ring3")ring(3);
if(part=="disc")cylinder(d=sample_d,h=sample_t);
if(part=="gauge")gauge();
if(part=="motor")motor();
if(part=="switch")sensor();
if(part=="lid")lid();
if(part=="combo")projection(cut=false){lid();translate([105,0])cylinder(d=50,h=3);}

