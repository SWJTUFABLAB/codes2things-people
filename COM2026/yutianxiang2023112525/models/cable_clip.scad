// Parametric cable clip for FDM printing.
$fn = 48;

clip_width = 18;
clip_depth = 16;
clip_height = 10;
slot_width = 7;
wall = 3;

module rounded_box(size, radius = 2) {
    minkowski() {
        cube([size[0] - 2 * radius, size[1] - 2 * radius, size[2] - 2 * radius]);
        sphere(radius);
    }
}

difference() {
    rounded_box([clip_width, clip_depth, clip_height], 2);
    translate([wall, -1, wall])
        cube([slot_width, clip_depth + 2, clip_height - wall + 1]);
    translate([clip_width - wall - slot_width, -1, wall])
        cube([slot_width, clip_depth + 2, clip_height - wall + 1]);
}

