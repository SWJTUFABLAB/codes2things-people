// mm; measure your components before printing
$fn=40;
part="body";
W=100; D=75; H=38; t=2; clearance=0.5;
module body(){difference(){cube([W,D,H]);translate([t,t,t])cube([W-2*t,D-2*t,H]); // cable slot, open at top
translate([W-12,-1,H-12])cube([9,t+2,13]);
// LED hole
translate([15,-1,20])rotate([-90,0,0])cylinder(d=5.2,h=t+2);
}}
module lid(){union(){cube([W,D,2]);translate([t+clearance,t+clearance,2])difference(){cube([W-2*(t+clearance),D-2*(t+clearance),4]);translate([2,2,-1])cube([W-2*(t+clearance)-4,D-2*(t+clearance)-4,6]);}}}
if(part=="body")body();else lid();
