// ============================================================
//  SPIN-01 多模式旋转玩物 · 结构件（零采购 / PLA / A1 mini）
//  ------------------------------------------------------------
//  传动: 直驱。打印轮毂直接压到 NEMA17 的 5mm D 轴上，
//        转盘坐在轮毂上，没有齿轮、没有轴套、没有轴承。
//  打印: PLA / 0.2mm / 4 壁 / 40% 填充 / 无需支撑与裙边
//  用法: 改 part -> F6 渲染 -> 导出 STL
//        part = "assembly" | "section" | "base" | "plate"
//             | "hub" | "disc" | "layout"
// ============================================================

part = "assembly";

// ---------------- 尺寸 ----------------
BASE_W    = 64;     // 底座外方
BASE_H    = 44;     // 底座高度
POCKET    = 50;     // 电机腔
POST_XY   = 27;     // 四角螺柱位置 (±)
POST_D    = 9;      // 螺柱直径
PLATE_D   = 120;    // 台面（静态刻度盘）
PLATE_T   = 4;
HUB_D     = 30;     // 轮毂
HUB_Z0    = 49;     // 轮毂底面高度
HUB_H     = 19;     // 轮毂高度 -> 顶面 68
DISC_D    = 100;    // 转盘
DISC_T    = 4;
DISC_Z    = 68;     // 转盘底面 = 轮毂顶面 = 轴端
SCREW_R   = 8.5;    // 转盘/轮毂 4 颗 M3 分布半径
M3_TAP    = 2.7;
M3_CLR    = 3.4;
SHAFT_Z0  = 44;     // 电机前脸 = 台面底面
SHAFT_L   = 24;     // NEMA17 轴长

$fn = 96;

// ---------------- 工具 ----------------
module rrect(sx, sy, h, r = 6) {
  hull() {
    for (x = [-sx/2 + r, sx/2 - r], y = [-sy/2 + r, sy/2 - r])
      translate([x, y, 0]) cylinder(r = r, h = h);
  }
}

// 5mm D 形孔: 圆 + 平面 (flat 为平面到轴心的距离)
module d_hole(d = 5.05, flat = 2.02, h = 20) {
  intersection() {
    cylinder(d = d, h = h);
    translate([-d, -d, -1]) cube([d + flat, 2 * d, h + 2]);
  }
}

// ============================================================
//  01 底座：方形裙壳 + 四角螺柱，底部全开，电机从下装入
// ============================================================
module base() {
  difference() {
    union() {
      difference() {
        rrect(BASE_W, BASE_W, BASE_H, 6);
        translate([0, 0, -1]) rrect(POCKET, POCKET, BASE_H + 2, 4);
      }
      for (x = [-POST_XY, POST_XY], y = [-POST_XY, POST_XY])
        translate([x, y, 0]) cylinder(d = POST_D, h = BASE_H);
    }
    for (x = [-POST_XY, POST_XY], y = [-POST_XY, POST_XY])
      translate([x, y, -1]) cylinder(d = M3_TAP, h = BASE_H + 2);
  }
}

// ============================================================
//  02 台面：φ120 静态刻度盘，12 格刻度只刻在顶面 1.5mm
// ============================================================
module plate() {
  difference() {
    cylinder(d = PLATE_D, h = PLATE_T);
    translate([0, 0, -1]) cylinder(d = 26, h = PLATE_T + 2);          // 电机凸台让位
    for (x = [-15.5, 15.5], y = [-15.5, 15.5])                        // NEMA17 4xM3
      translate([x, y, -1]) cylinder(d = M3_CLR, h = PLATE_T + 2);
    for (x = [-POST_XY, POST_XY], y = [-POST_XY, POST_XY])            // 底座 4xM3
      translate([x, y, -1]) cylinder(d = M3_CLR, h = PLATE_T + 2);
    for (i = [0 : 11])                                                // 12 格刻度
      rotate([0, 0, i * 30])
        translate([56.75, 0, PLATE_T - 0.75])
          cube([5.5, (i % 3 == 0) ? 2.6 : 1.6, 1.5], center = true);
  }
}

// ============================================================
//  03 轮毂：压装到 5mm D 轴，顶面 4 个 M3 底孔接转盘
// ============================================================
module hub() {
  difference() {
    cylinder(d = HUB_D, h = HUB_H);
    translate([0, 0, -1]) d_hole(5.05, 2.02, HUB_H + 2);
    for (a = [0 : 90 : 270])
      rotate([0, 0, a])
        translate([SCREW_R, 0, HUB_H - 8]) cylinder(d = M3_TAP, h = 9);
  }
}

// ============================================================
//  04 转盘：φ100，外沿带指示箭头，顶面刻 12 条分格线
// ============================================================
module disc() {
  difference() {
    union() {
      cylinder(d = DISC_D, h = DISC_T);
      // 指示箭头（+X 方向，尖端到 R54）
      translate([DISC_D/2 - 2, 0, 0])
        linear_extrude(height = DISC_T)
          polygon([[0, -4], [6, 0], [0, 4]]);
    }
    for (a = [0 : 90 : 270]) {                                        // 4xM3 通孔
      rotate([0, 0, a]) translate([SCREW_R, 0, -1])
        cylinder(d = M3_CLR, h = DISC_T + 2);
      rotate([0, 0, a]) translate([SCREW_R, 0, DISC_T - 2])           // 沉头
        cylinder(d = 6.2, h = 3);
    }
    for (i = [0 : 11])                                                // 12 条分格线
      rotate([0, 0, i * 30])
        translate([32, 0, DISC_T - 0.4])
          cube([32, 0.8, 0.8], center = true);
  }
}

// ============================================================
//  参考电机（不打印，仅供装配/剖面查看）
// ============================================================
module motor_ref() {
  color("#5a6675") {
    translate([0, 0, 24]) cube([42.3, 42.3, 40], center = true);
    translate([0, 0, SHAFT_Z0]) cylinder(d = 22, h = 2);
    translate([0, 0, SHAFT_Z0]) cylinder(d = 5, h = SHAFT_L);
  }
}

// ============================================================
//  装配 / 剖面 / 打印排版
// ============================================================
module assembly(ghost = true) {
  color("#22d3ee") base();
  color("#3ddc97") translate([0, 0, BASE_H]) plate();
  color("#f0a742") translate([0, 0, HUB_Z0]) hub();
  color("#e6eef7") translate([0, 0, DISC_Z]) disc();
  if (ghost) motor_ref();
}

if (part == "assembly") {
  assembly(true);
} else if (part == "section") {
  difference() {
    assembly(true);
    translate([-200, 0, -20]) cube([400, 200, 200]);
  }
} else if (part == "base") {
  base();
} else if (part == "plate") {
  plate();
} else if (part == "hub") {
  hub();
} else if (part == "disc") {
  disc();
} else if (part == "layout") {
  base();
  translate([95, 0, 0]) plate();
  translate([-95, 0, 0]) disc();
  translate([0, 80, 0]) hub();
}
