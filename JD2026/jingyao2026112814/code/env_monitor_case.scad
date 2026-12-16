// 温湿度报警器 · 小房子外壳（底盒 + 尖顶屋顶）
// 适配：47×35mm 面包板、18650 电池盒 75.8×18.35、0.96" OLED、S2 Mini、TP4056、MT3608
// 用法：改 part -> F5 预览 -> F6 渲染 -> 分别导出 base / roof 的 STL
// part = "both" 装配预览；"base" 底盒；"roof" 屋顶

part = "roof";

// ========== 1. 基本尺寸（mm） ==========
wall      = 2.4;    // 壁厚、底厚
int_l     = 80;     // 内长：电池盒 75.8 + 余量
int_w     = 60;     // 内宽：面包板深 35 + 电池盒宽 18.35 + 走线
body_h    = 32;     // 内部净高
roof_h    = 20;     // 屋顶高
roof_over = 3;      // 屋檐外伸
fit       = 0.25;   // 屋顶裙边配合间隙（紧了改 0.35，松了改 0.15）
ext_l = int_l + 2*wall;   // 84.8
ext_w = int_w + 2*wall;   // 64.8

// ========== 2. 前壁开孔 ==========
// OLED 窗（0.96" 模块 27×27，屏区约 22×11）
oled_w = 25;  oled_h = 13;
oled_x = 32;  oled_z = 9;

// 拨动开关孔（面包板前沿左侧）
sw_w = 10;  sw_h = 4.5;
sw_x = 9;   sw_z = 10.5;

// ========== 3. 左壁 USB 开口（S2 Mini 烧录口 + TP4056 充电口共用） ==========
usb_w = 26; usb_h = 12;
usb_y = 6;  usb_z = 6;

// ========== 4. 右壁 DHT11 通风孔 ==========
dht_d = 3;
dht_cols = 3;  dht_rows = 4;
dht_y0 = 24;   dht_z0 = 10;
dht_dy = 6;    dht_dz = 5;

// ========== 5. 屋顶烟囱（兼蜂鸣器声孔） ==========
chim_x = 36;  chim_y = 26;
chim_od = 12; chim_hole = 6;

// ========== 底盒 ==========
module base() {
  difference() {
    union() {
      // 盒体
      difference() {
        cube([ext_l, ext_w, wall + body_h]);
        translate([wall, wall, wall])
          cube([int_l, int_w, body_h + 0.1]);
      }
      // OLED 立插卡槽两侧筋（板子从上方插入）
      translate([27, wall + 3, wall]) cube([3, 6, 24]);
      translate([60, wall + 3, wall]) cube([3, 6, 24]);
    }

    // OLED 窗
    translate([oled_x, -0.1, oled_z])
      cube([oled_w, wall + 0.2, oled_h]);

    // 开关孔
    translate([sw_x, -0.1, sw_z])
      cube([sw_w, wall + 0.2, sw_h]);

    // 左壁 USB 开口
    translate([-0.1, usb_y, usb_z])
      cube([wall + 0.2, usb_w, usb_h]);

    // 右壁 DHT11 通风孔
    for (c = [0:dht_cols-1], r = [0:dht_rows-1])
      translate([ext_l - wall - 0.3, dht_y0 + c*dht_dy, dht_z0 + r*dht_dz])
        rotate([0, 90, 0])
          cylinder(d = dht_d, h = wall + 0.6, $fn = 24);
  }
}

// ========== 屋顶 ==========
module roof() {
  difference() {
    union() {
      difference() {
        // 外壳（人字顶，屋脊沿长边）
        hull() {
          translate([-roof_over, -roof_over, 0])
            cube([ext_l + 2*roof_over, ext_w + 2*roof_over, wall]);
          translate([-roof_over, ext_w/2 - 1.5, 0])
            cube([ext_l + 2*roof_over, 3, roof_h]);
        }
        // 内腔：留约 3mm 壳
        hull() {
          translate([wall, wall, -0.1])
            cube([int_l, int_w, 0.1]);
          translate([wall, ext_w/2 - 1.5, 0])
            cube([int_l, 3, roof_h - 3]);
        }
      }
      // 插入底盒的裙边
      difference() {
        translate([wall + fit, wall + fit, -6])
          cube([int_l - 2*fit, int_w - 2*fit, 6]);
        translate([wall + fit + 2, wall + fit + 2, -6.1])
          cube([int_l - 2*fit - 4, int_w - 2*fit - 4, 6.2]);
      }
      // 烟囱
      translate([chim_x, chim_y, 0])
        cylinder(d = chim_od, h = roof_h + 8, $fn = 48);
    }
    // 烟囱声孔，直通壳内
    translate([chim_x, chim_y, -1])
      cylinder(d = chim_hole, h = roof_h + 12, $fn = 36);
  }
}

// ========== 装配预览 ==========
if (part == "base") {
  base();
} else if (part == "roof") {
  translate([0, 0, wall + body_h]) roof();
} else {
  base();
  translate([0, 0, wall + body_h]) roof();
}
