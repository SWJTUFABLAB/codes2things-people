// 八格药盒 | 单位 mm | 底座和上盖已翻到打印方向
// 改 part 后按 F6，再导出一个 STL。6 为装配参考，不整体打印。
part = 0; // [0:试孔件,1:底座,2:转盘,3:上盖,4:垫片,5:底盖,6:装配]
shaft_d = 5.0;    // 实测轴径，圆轴或 D 轴均取最大外径，默认仅用于试孔
clearance = 0.20; // 直径总余量，试孔后每次微调 0.05 至 0.10
pitch = 31;       // NEMA17 四个螺孔的中心距
pilot_d = 2.5;    // 轮毂径向 M3 攻丝底孔
// 0 和 2 共享孔径参数。D 轴的平面朝向径向紧定螺钉。
// 下面各个模块对应一件零件，直接用默认参数即匹配随附 STL。

// 00_Shaft_test
module p0() {
difference(){
    translate([0,0,0]) cylinder(h=6,d1=16,d2=16,$fn=64);
    translate([0,0,-1]) cylinder(h=20,d=shaft_d+clearance,$fn=64);
}
}
if(part==0) p0();

// 01_Base
module p1() {
translate([0,0,62]) rotate([180,0,0]) difference(){
    union(){
        difference(){
            translate([0,0,0]) cylinder(h=62,d1=158,d2=158,$fn=256);
            translate([0,0,-1]) cylinder(h=60,d1=152,d2=152,$fn=256);
        }
        translate([0,0,53]) cylinder(h=7,d1=64,d2=64,$fn=64);
    }
    translate([0,0,52]) cylinder(h=11,d1=23,d2=23,$fn=64);
    translate([-pitch/2,-pitch/2,0]) union(){
        translate([0,0,52]) cylinder(h=11,d1=3.5,d2=3.5,$fn=64);
        translate([0,0,60.25]) cylinder(h=2,d1=3.5,d2=7.5,$fn=64);
    }
    translate([-pitch/2,pitch/2,0]) union(){
        translate([0,0,52]) cylinder(h=11,d1=3.5,d2=3.5,$fn=64);
        translate([0,0,60.25]) cylinder(h=2,d1=3.5,d2=7.5,$fn=64);
    }
    translate([pitch/2,-pitch/2,0]) union(){
        translate([0,0,52]) cylinder(h=11,d1=3.5,d2=3.5,$fn=64);
        translate([0,0,60.25]) cylinder(h=2,d1=3.5,d2=7.5,$fn=64);
    }
    translate([pitch/2,pitch/2,0]) union(){
        translate([0,0,52]) cylinder(h=11,d1=3.5,d2=3.5,$fn=64);
        translate([0,0,60.25]) cylinder(h=2,d1=3.5,d2=7.5,$fn=64);
    }
    translate([-6.5,53.5,58]) cube([13,9,6]);
    translate([-12.0,-83.0,-1]) cube([24,12,15]);
    translate([-2.0,77.5,-1]) cube([4,4,70]);
}
}
if(part==1) p1();

// 02_Rotor
module p2() {
difference(){
    union(){
        translate([0,0,0]) cylinder(h=1.6,d1=150,d2=150,$fn=256);
        translate([0,0,0]) cylinder(h=15.6,d1=22,d2=22,$fn=64);
        rotate([0,0,0]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,45]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,90]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,135]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,180]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,225]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,270]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
        rotate([0,0,315]) difference(){
            translate([-17.4,44.6,1.2]) cube([34.8,26.8,14.4]);
            translate([-16.0,46.0,1]) cube([32,24,16]);
        }
    }
    translate([0,0,-1]) cylinder(h=20,d=shaft_d+clearance,$fn=64);
    rotate([0,0,22.5]) translate([0,0,8]) rotate([-90,0,0]) translate([0,0,0]) cylinder(h=14,d=pilot_d,$fn=64);
    rotate([0,0,0]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,45]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,90]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,135]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,180]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,225]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,270]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,315]) translate([-8.0,53.0,-1]) cube([16,10,4]);
    rotate([0,0,22.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,67.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,112.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,157.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,202.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,247.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,292.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
    rotate([0,0,337.5]) translate([0,30,0]) translate([0,0,-1]) cylinder(h=4,d1=18,d2=18,$fn=64);
}
}
if(part==2) p2();

// 03_Cover
module p3() {
translate([0,0,20.4]) rotate([180,0,0]) difference(){
    translate([0,0,0]) cylinder(h=20.4,d1=158,d2=158,$fn=256);
    translate([0,0,-1]) cylinder(h=19,d1=152,d2=152,$fn=256);
    translate([-18.0,44.0,17]) cube([36,28,6]);
    translate([-2.0,77.5,-1]) cube([4,4,70]);
}
}
if(part==3) p3();

// 04_Washer
module p4() {
difference(){
    translate([0,0,0]) cylinder(h=1,d1=34,d2=34,$fn=64);
    translate([0,0,-1]) cylinder(h=3,d1=24,d2=24,$fn=64);
}
}
if(part==4) p4();

// 05_Bottom
module p5() {
union(){
    translate([0,0,0]) cylinder(h=1.6,d1=158,d2=158,$fn=256);
    rotate([0,0,0]) intersection(){difference(){
        translate([0,0,1.3]) cylinder(h=2.7,d1=150.6,d2=150.6,$fn=256);
        translate([0,0,1]) cylinder(h=4,d1=146,d2=146,$fn=256);
    } translate([-11.0,70.0,0.8]) cube([22,8,4]);}
    rotate([0,0,120]) intersection(){difference(){
        translate([0,0,1.3]) cylinder(h=2.7,d1=150.6,d2=150.6,$fn=256);
        translate([0,0,1]) cylinder(h=4,d1=146,d2=146,$fn=256);
    } translate([-11.0,70.0,0.8]) cube([22,8,4]);}
    rotate([0,0,240]) intersection(){difference(){
        translate([0,0,1.3]) cylinder(h=2.7,d1=150.6,d2=150.6,$fn=256);
        translate([0,0,1]) cylinder(h=4,d1=146,d2=146,$fn=256);
    } translate([-11.0,70.0,0.8]) cube([22,8,4]);}
}
}
if(part==5) p5();
if(part==6) {
  color("LightGray") translate([0,0,-1.6]) p5();
  color("SteelBlue") translate([0,0,62]) rotate([180,0,0]) p1();
  color("Goldenrod") translate([0,0,62]) p4();
  color("Turquoise") translate([0,0,63]) p2();
  color([0.8,0.9,1,0.5]) translate([0,0,82.4]) rotate([180,0,0]) p3();
}
