// Case for a 0.96" SSD1306 OLED module (GME12864-11 style, 4-pin I2C, 128x64),
// using heat-set inserts. Dimensions come from the GME12864-11 datasheet drawing.
//
// Parts:  BODY (front bezel + walls + 4 insert posts, open at the back)
//         LID  (plate + short plug-in lip, 4 counterbored screw holes, pin window)
//         TEST (fast fit-check coupon: bezel + posts only -- PRINT THIS FIRST)
//
// How it goes together: the OLED glass sits just behind the inside of the front
// wall, the PCB rests on the 4 posts, the lid lip presses the back of the PCB,
// and four screws go lid -> PCB corner hole -> heat-set insert in the post.
// The 4 header pins stick out of the back of the PCB through a window in the lid.
//
// NOTE: the PCB mounting holes are 2.0 mm, so M2 screws (2.0 mm thread) do NOT
// fit through them. Defaults below assume M1.6 screws + M1.6 heat-set inserts.
//
// All dimensions in mm. part = "both" (print layout), "body", "lid" or "test"

part = "both";

/* ---------------- From the datasheet (verify with calipers) ---------------- */
pcb_w   = 27.5;   // PCB width  (datasheet 27.5 +-0.5)
pcb_h   = 27.8;   // PCB height (datasheet 27.8 +-0.2)
pcb_t   = 1.2;    // PCB thickness
stack_t = 3.5;    // glass front -> PCB back (datasheet "max 3.50")
lit_w   = 21.744; // active area width
lit_h   = 10.864; // active area height
lit_top = 6.37;   // PCB top edge -> top of the active area
lit_dx  = 0.0;    // active area is centred left/right
hole_d  = 2.0;    // PCB mounting hole diameter (R1.00)
hole_in = 2.0;    // hole centre distance from PCB edges (X and Y)
win_pad = 0.3;    // window margin around the active area, each side
pin_side = 1;     // header is on the TOP edge (+1). -1 = bottom edge

/* ---------------- Heat-set insert + screw: SET THESE FROM YOUR PARTS ---------------- */
insert_hole_d = 2.6;  // hole in plastic (maker's recommended value for your insert)
insert_len    = 2.5;  // insert length
insert_extra  = 1.0;  // extra pocket depth (melt overflow + screw tip)
post_d        = 4.0;  // post outer diameter (limited by the glass, see echo)
screw_clear_d = 1.9;  // lid clearance hole for the screw
cbore_d       = 3.6;  // counterbore for the screw head
cbore_h       = 1.2;  // counterbore depth (>= screw head height)

/* ---------------- Case settings ---------------- */
fit     = 0.4;    // clearance around the PCB each side (PCB width is +-0.5)
glass_gap = 0.1;  // gap between glass and bezel so the glass is never crushed
wall    = 2.0;    // side wall thickness
front_t = 2.4;    // front wall (bezel) thickness
lid_t   = 2.0;    // lid plate thickness
lip_h   = 1.0;    // how far the lid lip plugs into the body
lip_gap = 0.15;   // clearance between lid lip and body walls
slack   = 0.1;    // spare depth between PCB back and lid lip
corner  = 3.0;    // outer corner radius
pin_win_w = 12.0; // lid window for the header (4 pins = 7.62, plus a Dupont plug)
pin_win_h = 5.0;  // window depth measured in from the PCB edge

/* ---------------- Derived ---------------- */
cav_w   = pcb_w + 2*fit;
cav_h   = pcb_h + 2*fit;
glass_h = stack_t - pcb_t;
cav_d   = stack_t + lip_h + slack + glass_gap;
out_w   = cav_w + 2*wall;
out_h   = cav_h + 2*wall;
body_d  = front_t + cav_d;
win_w   = lit_w + 2*win_pad;
win_h   = lit_h + 2*win_pad;
win_cy  = pcb_h/2 - lit_top - lit_h/2;
pocket_d = insert_len + insert_extra;
post_top = front_t + glass_h + glass_gap;   // Z of the PCB front face
floor_t = post_top - pocket_d;              // plastic left under the pocket
under_head = (lid_t - cbore_h) + lip_h + pcb_t + slack;
panel_top = 4.27;                           // PCB top edge -> top of glass panel
post_to_glass = panel_top - (hole_in + post_d/2);
$fn = 48;

echo(str("Window: ", win_w, " x ", win_h, " mm, centre Y = ", win_cy));
echo(str("Plastic floor under insert pocket: ", floor_t, " mm (want >= 1.0)"));
echo(str("Post wall around insert: ", (post_d - insert_hole_d)/2, " mm (want >= 0.7)"));
echo(str("Post-to-glass clearance: ", post_to_glass, " mm (want > 0)"));
echo(str("Screw length range: ", under_head + insert_len*0.8, " to ",
         under_head + pocket_d - 0.3, " mm"));
if (floor_t < 1.0) echo("WARNING: floor under insert too thin -> raise front_t or use a shorter insert");
if (post_to_glass <= 0) echo("WARNING: post touches the glass -> reduce post_d");

module rrect(w, h, r, t) {
    linear_extrude(t) offset(r) square([w - 2*r, h - 2*r], center = true);
}

module at_holes() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*(pcb_w/2 - hole_in), sy*(pcb_h/2 - hole_in), 0]) children();
}

module body() {
    difference() {
        union() {
            difference() {
                rrect(out_w, out_h, corner, body_d);
                translate([0, 0, front_t]) rrect(cav_w, cav_h, 1, cav_d + 0.01);
            }
            // insert posts up to the PCB front face
            at_holes() translate([0, 0, front_t - 0.01])
                cylinder(d = post_d, h = post_top - front_t + 0.01);
        }
        // display window
        translate([lit_dx, win_cy, -0.01]) rrect(win_w, win_h, 0.8, front_t + 0.02);
        // heat-insert pockets (open toward the back)
        at_holes() translate([0, 0, post_top - pocket_d])
            cylinder(d = insert_hole_d, h = pocket_d + 0.01);
    }
}

module lid() {
    difference() {
        union() {
            rrect(out_w, out_h, corner, lid_t);
            translate([0, 0, lid_t - 0.01])
                rrect(cav_w - 2*lip_gap, cav_h - 2*lip_gap, 1, lip_h + 0.01);
        }
        at_holes() {
            translate([0, 0, -0.01]) cylinder(d = screw_clear_d, h = lid_t + lip_h + 0.1);
            translate([0, 0, -0.01]) cylinder(d = cbore_d, h = cbore_h + 0.01);
        }
        // window for the 4-pin header sticking out the back of the PCB
        translate([-pin_win_w/2,
                   pin_side > 0 ? pcb_h/2 - pin_win_h : -pcb_h/2 - 0.2,
                   -0.01])
            cube([pin_win_w, pin_win_h + 0.2, lid_t + lip_h + 0.1]);
    }
}

// fit-check coupon: bezel + window + posts + a short rim
module test() {
    intersection() {
        body();
        rrect(out_w + 1, out_h + 1, 1, post_top + 0.4);
    }
}

if (part == "body") body();
else if (part == "lid") lid();
else if (part == "test") test();
else {
    body();
    translate([out_w + 6, 0, 0]) lid();
}
