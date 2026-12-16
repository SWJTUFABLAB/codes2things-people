// music-light 结构件（OpenSCAD 参数化模型）
W = 120; D = 120; H = 24;
wall = 2.4;  r = 3;
post_od = 8; post_h = 18; hole_d = 2.8; post_inset = 10;
t_acry = 2.7;
slot = t_acry + 0.1;
gap = 1.0;
vent_d = 5;
$fn = 64;

inner_w = W - 2*wall;
panel   = inner_w - 2*gap;
frame_h = post_h;
echo(inner_w=inner_w, panel=panel, slot=slot);

module rounded_box(w, d, h, rr) {
  hull() for (x=[-1,1], y=[-1,1])
    translate([x*(w/2-rr), y*(d/2-rr), 0]) cylinder(h=h, r=rr);
}

// 底座
module base() {
  difference() {
    union() {
      difference() {
        rounded_box(W, D, H, r);
        translate([0,0,wall]) rounded_box(inner_w, inner_w, H, max(r-wall,0.5));
      }
      for (x=[-1,1], y=[-1,1])
        translate([x*(W/2-post_inset), y*(D/2-post_inset), 0])
          cylinder(h=post_h, d=post_od);
    }
    for (x=[-1,1], y=[-1,1])
      translate([x*(W/2-post_inset), y*(D/2-post_inset), -1])
        cylinder(h=post_h+2, d=hole_d);
    translate([0, D/2, wall+7]) cube([12, wall+2, 10], center=true);
    for (a=[-28,0,28])
      rotate([0,0,a]) translate([0,-D/2,H*0.6]) rotate([90,0,0])
        cylinder(h=wall+2, d=vent_d, center=true);
  }
}

// 角码（3D 打印，用来拼亚克力侧框）
module corner_bracket(len=24, h=frame_h, arm=6) {
  difference() {
    union() { cube([len, arm, h]); cube([arm, len, h]); }
    translate([0, arm/2-slot/2, -1]) cube([len-arm+0.6, slot, h+2]);
    translate([arm/2-slot/2, 0, -1]) cube([slot, len-arm+0.6, h+2]);
  }
}

// 平面件（导出 DXF 用）
arm_str = 6;
module panel_2d() { offset(r=4) square([panel, panel], center=true); }
module strip_2d() { square([panel-2*arm_str, t_acry], center=true); }

//base();
corner_bracket();
// panel_2d();
// strip_2d();
