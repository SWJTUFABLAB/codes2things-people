// Compact phone stand with a charging cable channel.
$fn = 64;

width = 78;
depth = 92;
height = 72;
front_lip = 8;
slot_width = 14;
slot_depth = 16;

module wedge() {
    polyhedron(
        points = [
            [0, 0, 0], [width, 0, 0], [width, depth, 0], [0, depth, 0],
            [0, 0, height], [width, 0, height], [width, depth, front_lip], [0, depth, front_lip]
        ],
        faces = [
            [0, 1, 2, 3], [0, 4, 5, 1], [1, 5, 6, 2],
            [2, 6, 7, 3], [3, 7, 4, 0], [4, 7, 6, 5]
        ]
    );
}

difference() {
    wedge();
    // Front slot keeps the charging connector clear.
    translate([(width - slot_width) / 2, -1, -1])
        cube([slot_width, slot_depth, front_lip + 3]);
    // Shallow relief reduces material while keeping the back rigid.
    translate([10, depth * 0.35, height * 0.25])
        rotate([90, 0, 0])
        cylinder(h = depth * 0.45, r = 9);
}

