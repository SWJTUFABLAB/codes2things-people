// Light-duty desk hook with two countersunk mounting holes.
$fn = 64;

plate_w = 58;
plate_h = 48;
plate_t = 5;
hook_len = 28;
hook_r = 5;
hole_r = 2.2;

difference() {
    union() {
        translate([0, 0, plate_t / 2])
            cube([plate_w, plate_h, plate_t], center = true);
        translate([0, -plate_h / 2 - hook_len / 2 + 2, -hook_r])
            rotate([90, 0, 0])
            cylinder(h = hook_len, r = hook_r, center = true);
        translate([0, -plate_h / 2 - hook_len + 2, -hook_r * 2])
            cube([plate_w * 0.55, hook_r * 2, hook_r * 2], center = true);
    }
    for (x = [-plate_w / 2 + 10, plate_w / 2 - 10]) {
        translate([x, 0, -1])
            cylinder(h = plate_t + 2, r = hole_r);
        translate([x, 0, plate_t - 1.2])
            cylinder(h = 2, r1 = hole_r * 2.1, r2 = hole_r);
    }
}

