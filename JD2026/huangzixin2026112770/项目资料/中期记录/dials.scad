/* 单针 60 秒秒表，单位 mm。更改 part 后按 F6 渲染并导出 STL。
   齿轮尺寸为占位值，打印前实测。表盘正面和指针可见面均朝 +Z。 */
part = "dial"; // dial, pointer, gauge
gear_od = 12;           // 原齿轮齿顶圆外径，占位
engagement = 11;         // 原齿轮可供套入的轴向长度，占位
fit = 0.10;             // 套孔直径增量，按试配结果修改
mount_pitch = 31;       // 电机前盖方形孔距，占位
mount_hole = 3.4;       // 按实物安装螺钉修改
shaft_projection = 1.5;   // 电机轴超出齿轮前端的长度
$fn = 96;
bore = gear_od + fit;
hub_r = bore/2 + 2.2;
socket_h = engagement + shaft_projection;
hub_h = socket_h + 2;

module dial(){
    difference(){
        cylinder(r=52,h=2);
        translate([0,0,-1]) cylinder(r=hub_r+1.5,h=4);
        for(x=[-1,1],y=[-1,1])
            translate([x*mount_pitch/2,y*mount_pitch/2,-1])
                cylinder(d=mount_hole,h=4);
    }
    color("#24383C") for(i=[0:59]) rotate([0,0,-6*i])
        translate([0,49,2]) translate([0,-(i%5==0?5:2)/2,0.3])
            cube([i%5==0?1.6:0.8,i%5==0?5:2,0.6],center=true);
    color("#24383C") for(i=[0:5:55]) translate([39*sin(6*i),39*cos(6*i),2])
        linear_extrude(0.6) text(str(i),size=4,halign="center",valign="center");
}
// 指针平面朝打印床，套筒开口向上。装机时整体翻面。
module pointer(){
    linear_extrude(1.6) polygon([[-2,0],[-1.6,39],[0,46],[1.6,39],[2,0]]);
    difference(){
        cylinder(r=hub_r,h=hub_h);
        translate([0,0,2]) cylinder(d=bore,h=socket_h+1);
        translate([-0.65,0,2]) cube([1.3,hub_r+1,socket_h+1]);
    }
}
module gauge(){
    for(i=[-1:1]){
        d=gear_od+fit+i*0.15;
        translate([i*(2*hub_r+4),0,0]) difference(){
            cylinder(d=d+4.4,h=engagement);
            translate([0,0,-1]) cylinder(d=d,h=engagement+2);
            translate([-0.65,0,-1]) cube([1.3,hub_r+2,engagement+2]);
        }
    }
}
if(part=="dial") dial();
if(part=="pointer") pointer();
if(part=="gauge") gauge();
