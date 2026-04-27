// ----------------------
// Parameters
// ----------------------
disk_diameter = 19.61;
disk_height   = 9.4;

arc_length = 12;
extension_radial = 6;

// ----------------------
// Derived values
// ----------------------
radius = disk_diameter / 2;
circumference = PI * disk_diameter;
angle = 360 * arc_length / circumference;   // ~85.3°

outer_radius = radius + extension_radial;

$fn = 200;


// ----------------------
// Module: 2D sector
// ----------------------
module sector(r, ang) {
    polygon(
        points = concat(
            [[0,0]],
            [ for (a = [0 : 1 : ang])
                [ r*cos(a), r*sin(a) ]
            ]
        )
    );
}


// ----------------------
// Ring sector only
// ----------------------
linear_extrude(height = disk_height)
difference() {
    sector(outer_radius, angle);
    sector(radius, angle);
}