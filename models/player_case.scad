// Mini "iPod" case: 0.96" SSD1306 OLED + 6 separate printed button caps
// (D-pad + Back) + Seeed XIAO ESP32-C3 + 702540 700 mAh LiPo. M2 x 2 mm heat-set inserts + M2 x 6 screws.
//
// Layout "B" (slim): the battery lies sideways BEHIND THE OLED, the XIAO sits BELOW the
// buttons with its USB-C out of the bottom wall. Nothing is stacked behind the buttons.
//
// Z axis: z = 0 is the FRONT face, z grows toward the back. +Y is the top.
//
// Parts (printed separately):
//   body      front shell: OLED window, 6 cap holes, posts, USB-C hole, XIAO snap-in holder
//   caps      the WHITE part of the 6 joined caps ("cap_back" = the RED part, aligned with it: load both
//             STLs together as one object with two parts for a multi-colour print;
//             "caps_preview" = all 6 in place, in colour) (head pokes through the front, flange stops it
//             falling out, flange back face presses the switch). Print flange-down.
//   deck      flat plate that holds the 6 tactile switches behind the caps
//   lid       flat back cover with a thin locating lip and a deck stop
//   test_cap  front plate with ONE cap hole -> print with one cap to check feel/fit
//   test_oled the OLED bezel + posts only (fit check for the display)
//   assembly  ghost view of everything (preview only, not for printing)
//
// Order of assembly: inserts into posts -> drop the 6 caps into their holes from
// the back -> OLED PCB on its 4 posts (screw from behind) -> switches in the deck
// -> deck on its 3 posts (this also traps the caps) -> wire it up -> battery behind
// the OLED -> snap the XIAO into the body -> lid onto the body.
// (OLED PCB: with oled_mount = "clip" it snaps in from behind; "screw" uses 4 M1.6 self-tapping screws.)
//
// part = "both" | "body" | "caps" | "cap_back" | "caps_preview" | "deck" | "lid" | "test_cap" | "test_oled" | "test_top" | "test_top_lid"
//        | "test_bottom" | "test_bottom_lid" | "test_buttons" | "test_port" | "test_battery" | "assembly"

part = "both";

/* ---------------- OLED module (GME12864-11 datasheet) ---------------- */
pcb_w   = 27.5;   pcb_h = 27.8;   pcb_t = 1.2;
stack_t = 3.5;    // glass front -> PCB back ("max 3.50")
lit_w   = 21.744; lit_h = 10.864; lit_top = 6.37;   // active area, from PCB top edge
hole_d  = 2.0;    hole_in = 2.0;                    // PCB corner holes
win_pad = 0.5;    // window margin around the active area (wider = better viewing angle)
glass_gap = 0.1;
win_wall  = 1.6;  // wall thickness in front of the glass (thin local wall; the rest of the front stays front_t). 1.0 was too flimsy.
win_round = 1.2;  // radius of the rounded edge going into the screen window (keep below win_wall)
mod_rec   = 0.4;  // clearance per side of the back-side recess around the WHOLE OLED module (PCB outline, posts included)
oled_pilot_d = 1.4;  oled_pilot_len = 2.3;   // OLED posts: M1.6 self-tapping screw straight into the plastic (no insert)
// OLED PCB fixing: "clip" = 2 printed spring bars + 4 locating pins (no screws), "screw" = M1.6 self-tapping screws in the posts
oled_mount = "clip";
// One bar along each side of the PCB, held at both ends, with a tooth in the middle. It must be FREE underneath
// (clip_lift) or it can't bend. It flexes sideways (in X), along its layers = strong. It prints as a short bridge.
clip_t     = 0.8;   // bar thickness (2 perimeters)
clip_len   = 18.0;  // free length between the two end blocks (longer = softer, but a longer bridge to print)
clip_root  = 2.5;   // length of each end block
clip_lift  = 0.6;   // air gap between the front wall and the bar (3 layers)
clip_tooth = 5.0;   // tooth length along the PCB edge
clip_over  = 0.9;   // how far the tooth reaches in from the bar's inner face (0.5 over the PCB)
clip_gap   = 0.15;  // play between the PCB back face and the tooth underside
pin_d      = 1.7;   pin_h = 1.0;   // locating pins through the PCB's 2.0 mm holes (pin_h < PCB thickness)

/* ---------------- Buttons (separate printed caps) ---------------- */
cap_w    = 9.0;   // cap head size (rounded square)
cap_clr  = 0.2;   // clearance per side between head and hole (raise if caps stick)
cap_r    = 2.0;   // corner radius of the head
fl_extra = 2.0;   // flange is this much wider than the head (1.0 overlap per side)
fl_t     = 1.0;   // flange thickness
proud    = 2.0;   // how far the cap head sticks out of the front face at rest (0.8 looked too thin)
cap_gap  = 0.1;   // gap between the flange back face and the switch stem
btn_px   = 13.0;  // button pitch, X
btn_py   = 14.0;  // button pitch, Y
sw       = 6.0;   // tactile switch body size
sw_h     = 8.0;   // switch height, seat -> top of stem (measured 8 mm; 5 mm switches save 3 mm depth)
sw_leg_x = 6.5;   sw_leg_y = 4.5;   // leg spacing of a 6x6 THT switch
leg_clear = 2.0;  // room behind the deck for trimmed legs + solder
engrave  = 0.4;   // depth of the symbols on the cap tops
// The 6 caps print as ONE two-colour piece (Back red, the rest white), joined by a short straight bar across the gap between neighbouring flanges,
// so none can turn in its hole. The bars are wide but thin, so they print as solid strips and still flex a little.
cap_link   = true;   // false = loose caps in a row (old layout)
link_t     = 0.4;    // bar thickness (2 layers at 0.2). Thinner = softer
link_w     = 3.0;    // bar width (along the gap)
link_tuck  = 3.0;    // how far the white bars run in UNDER the red Back flange, so red layers print on top and grip them

/* ---------------- Other components ---------------- */
xiao_w = 17.8;  xiao_l = 21.0;  xiao_t = 4.5;   // XIAO ESP32-C3: PCB outline (without the USB-C overhang), total height (check)
xiao_pcb = 1.0;                                 // XIAO PCB thickness (MEASURE)
// USB-C receptacle (standard top-mount shell, stadium shaped). MEASURE usb_over: it decides "flush".
usb_rw   = 8.94;  usb_rh = 3.26;                // shell width x height
usb_over = 1.2;                                 // how far the shell sticks out past the PCB's end edge
usb_clr  = 0.25;                                // clearance around the shell in the bottom wall
// Snap-in holder on the inside of the FRONT shell (the lid is a plain cover). The board lies parts-side toward
// the lid: the USB-C shell goes into a closed hole in the bottom wall, then the far end clicks under ONE wide
// springy latch in the middle. Open for wires: both long sides (signals), underneath (BAT+/BAT-), and a gap on
// each side of the latch at the far end (battery wires out).
cradle_h  = 5.0;   // height of the board above the front wall = room for the battery wires, and the latches' spring length
snap_gap  = 0.15;  // play around the PCB
xiao_l_clr = 0.5;  // extra length at the latch end (the real board was a tight fit at 21.0)
latch_w   = 10.0;  // width of the single latch, centred on the board's far edge (wider = holds harder, same strain)
wire_w    = 2.4;   // open gap on EACH side of the latch, between it and the corner post, for the battery wires
latch_t   = 1.2;   // latch thickness (thinner = softer)
latch_over = 0.4;  // how far the latch reaches over the PCB's far edge (less = less bending while it snaps in)
latch_root = 1.2;  // the arm starts this far down in a pocket in the front wall: a longer arm bends more gently
// LiPo 702540, 700 mAh: 7.0 thick x 25 x 40 mm. Lies SIDEWAYS behind the OLED (40 mm along X).
bat_t  = 7.0;   bat_w  = 40.0;  bat_l  = 25.0;  // bat_w = along X (its length), bat_l = along Y (its width)
bat_xy = 0.6;                                   // clearance above / below the battery (Y)
bat_end = 1.0;                                  // room at each end (X) for the leads to bend down
bat_z  = 0.8;                                   // clearance behind the battery (cells vary +-0.2 and swell with age; 0.3 was too tight)
oled_back = 1.5;  // room behind the OLED PCB for its back-side parts + flat-soldered wires
bat_gap   = 5.2;  // (was 1.2: glue on the back of the OLED pushed the battery into the lid) air gap between the OLED clip tops / OLED back parts and the battery face: the battery rests
                  // on ledges at its two ends (beyond the OLED), so it never presses on the screen
bat_pad_w  = 2.7; // how far each ledge reaches in under the battery end (X)
bat_pad_l  = 4.0; // ledge length along the battery end (Y); 2 per end, near the corners (wires pass between)
bat_stop_t = 0.8; // end stop on the outside of each ledge: keeps the battery from sliding sideways
bat_stop_h = 2.5; // how far the stop rises above the ledge (up the battery's end)
bat_side   = 0.4; // play between the battery end and each stop
wire_gap  = 2.0;  // channel between the deck's top edge and the battery for wires
side_wire = 3.0;  // open channel down each side, between the deck's edge and the side wall, for the display + battery
                  // wires (raise for thicker wire: the case gets 2 mm wider per 1 mm)

/* ---------------- Inserts + screws (M2 x 2 mm inserts, M2 x 6 screws) ---------------- */
// Deck + lid posts use M2 heat-set inserts (2 mm long). The 4 OLED posts are separate (post_d, self-tapping M1.6).
insert_hole_d = 3.2;  insert_len = 2.0;          // hole in the plastic for the insert: CHECK your insert's OD / maker's advice
screw_len     = 6.0;                             // M2 x 6
ipost_d       = 5.6;                             // deck + lid post diameter (insert hole + 1.2 mm wall)
post_d        = 4.0;                             // OLED post diameter
screw_clear_d = 2.4;  cbore_d = 4.2;             // M2 clearance hole, head counterbore
deck_cbore_h  = 0;                               // deck: no counterbore (heads sit on the back of the deck, there is room)
lid_cbore_h   = 1.6;                             // lid: head recessed (pan/button head ~1.3-1.6 mm)
deck_pocket_d = 4.5;  lid_pocket_d = 5.0;        // blind hole depth in the post (insert goes in at the open end, screw tip runs on into the hole)


/* ---------------- Case settings ---------------- */
fit = 0.4;  wall = 2.0;  front_t = 2.4;  lid_t = 2.0;  lip_h = 1.0;  lip_w = 1.2;   // lip = thin locating ring
lip_gap = 0.15;  corner = 4.0;  cluster_gap = 5.0;

/* ---------------- Rounded edges ---------------- */
edge_front = 3.0;  // round-over radius around the front face (keep below corner)
edge_back  = 2.0;  // round-over radius around the back face (max = lid_t)
edge_cap   = 0.6;  // round-over radius on top of the button caps
// The case faces print face-down. A true curve starts almost flat there and droops, so below this
// angle (from the bed) the curve turns into a straight bevel. 45 = prints without supports,
// 0 = perfectly round (needs supports or a resin printer).
edge_bed_angle = 45;

/* ---------------- Derived layout ---------------- */
fl_w  = cap_w + fl_extra;                      // flange size
deck_mb  = 1.5;   // deck margin below the button cluster
xiao_gap = 1.9;   // between the XIAO and the deck's bottom edge: the latch and its travel fit in here
deck_px = 16.3;                                // X of the lower deck posts (the screws beside the Down button)
deck_w  = 2*(deck_px + ipost_d/2 + 0.4);       // just covers the posts; does NOT follow the case width, so the side channels stay open
cav_w = max(pcb_w + 2*fit, bat_w + 2*bat_end, 2*btn_px + fl_w + 1.0, deck_w + 2*side_wire);
// The XIAO's PCB end reaches into the bottom wall (so the USB-C shell ends flush with the outside face).
usb_in = max(0, wall - usb_over);              // how far the PCB end sits inside the bottom wall
// top -> bottom: OLED, gap, buttons, deck margin, XIAO (USB at the bottom wall). The battery is behind the OLED.
cav_h = fit + pcb_h + cluster_gap + (2*btn_py + fl_w) + deck_mb + xiao_gap + max(1, xiao_l + xiao_l_clr + 0.2 - usb_in);
out_w = cav_w + 2*wall;   out_h = cav_h + 2*wall;

// OLED sits at the top
oled_top = cav_h/2 - fit;
pcb_cy   = oled_top - pcb_h/2;
oled_bot = oled_top - pcb_h;
win_w = lit_w + 2*win_pad;  win_h = lit_h + 2*win_pad;
win_cy = pcb_cy + pcb_h/2 - lit_top - lit_h/2;
glass_h = stack_t - pcb_t;
// Glass panel, GME12864-11 datasheet. VERIFY with calipers on your actual module: the
// recess below is cut to these numbers and the glass now sits only glass_gap from the wall.
glass_w = 26.7;  glass_ph = 19.26;             // glass panel size
glass_top = 4.27;                              // PCB top edge -> top of the glass panel
glass_cy = pcb_cy + pcb_h/2 - glass_top - glass_ph/2;
rec_w = pcb_w + 2*mod_rec;  rec_h = pcb_h + 2*mod_rec;   // recess = whole module outline (PCB + clearance)
post_top = win_wall + glass_h + glass_gap;     // z of the OLED PCB front face (glass sits ~1.1 mm behind the surface)
clip_in   = rec_w/2;                           // inner face of the clip bars (= recess edge, 0.4 mm outside the PCB)
clip_tz0  = post_top + pcb_t + clip_gap;       // z of the tooth underside
clip_ztop = clip_tz0 + 1.6;                    // top of the bars (the tooth has a lead-in ramp)

// button cluster (D-pad + Back at top-left)
// The front face is z=0 and you look at it from -Z, so +X appears on your LEFT.
// Order: Up, Down, Left, Right, Center, Back (Back is top-left as seen from the front).
BUTTONS = [[0, btn_py], [0, -btn_py], [btn_px, 0], [-btn_px, 0], [0, 0], [btn_px, btn_py]];
yc     = oled_bot - cluster_gap - fl_w/2 - btn_py;   // D-pad centre Y
cl_top = yc + btn_py + fl_w/2;
cl_bot = yc - btn_py - fl_w/2;
head_h = front_t + proud;                      // cap head height (through the wall + proud)
cap_top = -proud;                              // z of the cap's finger face at rest
sw_top  = front_t + fl_t + cap_gap;            // z of the switch stem tip
// deck
deck_t  = 2.0;
deck_z0 = sw_top + sw_h;                       // front face of the deck
deck_y0 = cl_bot - deck_mb;   deck_y1 = cl_top;   // top edge level with the top flanges (the battery sits above it)
deck_h  = deck_y1 - deck_y0;  deck_cy = (deck_y0 + deck_y1)/2;
deck_yb = cl_bot + 5.5;     // lower deck posts sit beside the Down button, clear of the L/R row
// 3 deck posts: two lower ones + one in the empty top-row slot (top-right as seen from the front).
// The Back corner of the deck is backed up by a stop on the lid instead of a 4th post.
DECK_POSTS = [[-deck_px, deck_yb], [deck_px, deck_yb], [-btn_px, yc + btn_py]];
deck_stop   = [btn_px + sw/2 + 2.0, yc + btn_py + sw/2 + 1.6];   // beside the Back switch legs
deck_stop_d = 3.0;

// depth stack: battery behind the OLED decides the depth
bat_front = max(oled_mount == "clip" ? clip_ztop : 0, post_top + pcb_t + oled_back) + bat_gap;   // z of the battery's front face
body_d  = max(bat_front + bat_t + bat_z, deck_z0 + deck_t + leg_clear + 1.0);   // z of the lid's inner face
bat_rib_h = body_d - (bat_front + bat_t + bat_z);                   // free space behind the battery, filled by ribs on the lid
lipface = body_d - lip_h;                                        // z where the lid posts end (lid lip pads sit here)
lid_px  = cav_w/2 - 2.5;
lid_py  = cav_h/2 - 2.0;
LID_POSTS = [[-lid_px, lid_py], [lid_px, lid_py],
             [-lid_px, -lid_py], [lid_px, -lid_py]];
// XIAO sits at the bottom (USB toward the bottom wall), below the deck
xiao_bot_y = -cav_h/2 - usb_in;                                  // PCB end edge (USB end)
xiao_top_y = xiao_bot_y + xiao_l + xiao_l_clr;                   // slot's far edge (end wall sits 0.2 beyond it)
// heights above the front wall's inner face (z = front_t + H)
xiao_H1   = cradle_h + xiao_pcb;                                 // PCB top face = USB shell bottom
usb_H     = xiao_H1 + usb_rh/2;                                  // USB shell centre line
usb_ow    = usb_rw + 2*usb_clr;  usb_oh = usb_rh + 2*usb_clr;    // hole in the bottom wall
latch_L   = xiao_H1 + latch_root;                                // free length of the latch arm
echo(str("XIAO latch: bends ", latch_over, " mm over ", latch_L, " mm, strain ~",
         100*1.5*latch_t*latch_over/(latch_L*latch_L), " % (want < 1.5 for PLA, < 2.5 for PETG)"));
// battery lies sideways behind the OLED, above the deck's top edge
bat_y0 = deck_y1 + wire_gap;                                     // battery bottom edge
bat_y1 = bat_y0 + bat_l;                                         // battery top edge

$fn = 40;

echo(str("Case outside: ", out_w, " x ", out_h, " x ", body_d + lid_t, " mm (W x H x D)"));
echo(str("Side wire channels: ", (cav_w - deck_w)/2, " mm beside the deck, ", cav_w/2 - deck_px - ipost_d/2,
         " mm beside the deck posts, ", (cav_w - bat_w)/2, " mm at each battery end"));
echo(str("Battery ribs on the lid: ", bat_rib_h, " mm tall (0 = none needed)"));
echo(str("Window: ", win_w, " x ", win_h, " mm, centre Y = ", win_cy - 0));
echo(str("Switch stem tip at z=", sw_top, " (", cap_gap, " mm behind the cap flange); deck front at z=", deck_z0));
echo(str("Cap: head ", cap_w, " mm in a ", cap_w + 2*cap_clr, " mm hole, flange ", fl_w, " mm, total height ", fl_t + head_h, " mm"));
echo(str("OLED recess (whole module): ", rec_w, " x ", rec_h, " mm, floor at z=", win_wall, "; posts rise from the recess floor"));echo(str("Glass front is ", win_wall + glass_gap, " mm behind the front face; OLED PCB front at z=", post_top));
echo(str("Floor under OLED screw pilots / deck insert pockets: ", post_top - oled_pilot_len, " / ", deck_z0 - deck_pocket_d, " mm (want >= 1.0; deck pocket must stay behind z=", front_t, ")"));
echo(str("Battery: front face z=", bat_front, " (OLED PCB back z=", post_top + pcb_t, ", clip tops z=", clip_ztop, ")",
         " | Y ", bat_y0, "..", bat_y1, " vs deck top ", deck_y1, " and lid-post bottoms ", lid_py - ipost_d/2, " (want battery top below it)"));
echo(str("Trimmed legs end z=", deck_z0 + deck_t + leg_clear, " vs lid inner face z=", body_d,
         " | XIAO end wall y=", xiao_top_y + 0.2, " vs deck bottom y=", deck_y0));
echo(str("XIAO: PCB bottom ", cradle_h, " mm above the front wall (wire room), PCB end ", usb_in, " mm into the bottom wall,",
         " USB-C shell sticks out ", usb_in + usb_over - wall, " mm past the outside face (0 = flush), tallest part ", body_d - (front_t + cradle_h + xiao_t), " mm from the lid"));
// bar held at both ends, pushed sideways by d in the middle: bending + stretching, in %
function clip_strain(d) = 100*(12*clip_t*d/(clip_len*clip_len) + 2.47*d*d/(clip_len*clip_len));
echo(str("OLED mount: ", oled_mount, " | clip bar strain while snapping in, PCB nominal / 0.5 mm wide: ",
         clip_strain(pcb_w/2 - (clip_in - clip_over)), " / ", clip_strain(pcb_w/2 + 0.25 - (clip_in - clip_over)), " % (want < 3 for PETG)",
         " | tooth underside z=", clip_tz0, " vs PCB back z=", post_top + pcb_t, ", bar top z=", clip_ztop));
echo(str("Screws: OLED PCB M1.6 self-tapping x ", pcb_t + 1.5, "-", pcb_t + oled_pilot_len,
         " | deck M2 x ", deck_t - deck_cbore_h + insert_len, "-", deck_t - deck_cbore_h + deck_pocket_d - 0.3,
         " | lid M2 x ", lid_t - lid_cbore_h + lip_h + insert_len, "-", lid_t - lid_cbore_h + lip_h + lid_pocket_d - 0.3,
         " (using M2 x ", screw_len, ")"));
echo(str("Deck screw tip at z=", deck_z0 + deck_t - deck_cbore_h - screw_len, ", pocket floor z=", deck_z0 - deck_pocket_d));

module rrect(w, h, r, t) {
    linear_extrude(t) offset(r) square([w - 2*r, h - 2*r], center = true);
}
// Edge round-over profile: list of [inset from the side wall, height above the face], face -> side.
// a0 > 0 replaces the flattest part of the curve with a straight bevel at a0 degrees.
function edge_profile(r, a0, n = 10) = concat(
    a0 > 0 ? [[r*(1 - sin(a0)) + r*(1 - cos(a0))/tan(a0), 0]] : [],
    [for (i = [0 : n]) let (a = a0 + (90 - a0)*i/n) [r*(1 - sin(a)), r*(1 - cos(a))]]);

// rrect() with the edge around its z = 0 face rounded over with radius er.
module soft_rrect(w, h, r, t, er, a0 = edge_bed_angle) {
    p = edge_profile(er, a0);
    for (i = [0 : len(p) - 2]) hull()
        for (q = [p[i], p[i + 1]])
            translate([0, 0, min(q[1], t - 0.001)]) rrect(w - 2*q[0], h - 2*q[0], r - q[0], 0.001);
    if (t > er) translate([0, 0, er]) rrect(w, h, r, t - er);
}

// Cutter for an opening in the z = 0 face whose edge is rounded over with radius er.
module soft_window(w, h, r, er, a0 = edge_bed_angle) {
    p = edge_profile(er, a0);
    // widest at the face: the profile is measured from the straight wall of the opening
    translate([0, 0, -0.01]) rrect(w + 2*p[0][0], h + 2*p[0][0], r + p[0][0], 0.011);
    for (i = [0 : len(p) - 2]) hull()
        for (q = [p[i], p[i + 1]])
            translate([0, 0, q[1]]) rrect(w + 2*q[0], h + 2*q[0], r + q[0], 0.001);
}

// 2D stadium (USB-C shell outline), centred
module stadium(w, h) hull() for (s = [-1, 1]) translate([s*(w - h)/2, 0]) circle(d = h, $fn = 32);
// Extrude a 2D profile drawn in (x, z) along Y, from y0 to y1
module xz_prism(y0, y1) translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(y1 - y0, convexity = 6) children();

module at_oled_holes() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*(pcb_w/2 - hole_in), pcb_cy + sy*(pcb_h/2 - hole_in), 0]) children();
}

/* ======================== BODY ======================== */
module cap_hole() {
    // through hole in the front wall for one cap
    translate([0, 0, -0.5]) rrect(cap_w + 2*cap_clr, cap_w + 2*cap_clr, cap_r + cap_clr, front_t + 1.0);
}

/* ======================== CAPS ======================== */
// Local frame = print orientation: z = 0 is the FLANGE (on the bed), the finger
// face is at the top. Symbols read correctly when you look down at the cap.
// kind: 0 up, 1 down, 2 left, 3 right, 4 centre, 5 back
module symbol(kind) {
    if (kind <= 3) rotate([0, 0, [0, 180, 90, -90][kind]])
        polygon([[0, 2.3], [-2.1, -1.7], [2.1, -1.7]]);
    else if (kind == 4) difference() { circle(d = 4.2); circle(d = 2.2); }
    else {   // back: a "<" chevron, 4.2 mm tall like the arrows and the ring
        for (s = [[[0.95, 1.6], [-0.95, 0]], [[-0.95, 0], [0.95, -1.6]]])
            hull() { translate(s[0]) circle(d = 1.0, $fn = 16); translate(s[1]) circle(d = 1.0, $fn = 16); }
    }
}
module cap(kind = 0) {
    difference() {
        union() {
            rrect(fl_w, fl_w, cap_r + fl_extra/2, fl_t);                      // flange
            // head: top edge rounded (it faces up on the printer, so a true curve is fine)
            translate([0, 0, fl_t + head_h]) mirror([0, 0, 1]) soft_rrect(cap_w, cap_w, cap_r, head_h + 0.01, edge_cap, 0);
        }
        translate([0, 0, fl_t + head_h - engrave]) linear_extrude(engrave + 0.01) symbol(kind);
    }
}

// Pairs of BUTTONS indices joined by a link: centre to Up/Down/Left/Right, Back to Up and to its neighbour below.
CAP_LINKS  = [[4, 0], [4, 1], [4, 2], [4, 3]];
BACK_LINKS = [[5, 0], [5, 2]];   // Back first: that end is tucked under its flange by link_tuck
// Print frame of the linked caps: the caps are turned over (180 deg about Y) to go in, so case X becomes -X here.
function cap_print_xy(i) = [-BUTTONS[i][0], BUTTONS[i][1]];

// One straight bar between two neighbouring flanges (a, b = print-frame centres, in a row or a column),
// reaching ra / rb mm into the flanges of a / b.
module cap_link_between(a, b, ra = 0.6, rb = 0.6) {
    horiz = abs(b[0] - a[0]) > abs(b[1] - a[1]);
    lo = horiz ? (a[0] < b[0] ? a : b) : (a[1] < b[1] ? a : b);
    hi = horiz ? (a[0] < b[0] ? b : a) : (a[1] < b[1] ? b : a);
    g0 = (horiz ? lo[0] : lo[1]) + fl_w/2 - (lo == a ? ra : rb);
    g1 = (horiz ? hi[0] : hi[1]) - fl_w/2 + (lo == a ? rb : ra);
    c  = horiz ? lo[1] : lo[0];
    if (horiz) translate([g0, c - link_w/2, 0]) cube([g1 - g0, link_w, link_t]);
    else       translate([c - link_w/2, g0, 0]) cube([link_w, g1 - g0, link_t]);
}

module back_links() for (l = BACK_LINKS) cap_link_between(cap_print_xy(l[0]), cap_print_xy(l[1]), link_tuck);

// which: "white" = the D-pad caps + all bars, "red" = the Back cap minus the bars under it, "all" = both
module caps(which = "all") {
    ids = which == "white" ? [0 : 4] : which == "red" ? [5 : 5] : [0 : 5];
    if (cap_link) {
        difference() {
            for (i = ids) translate(cap_print_xy(i)) cap(i);
            if (which == "red") back_links();
        }
        if (which != "red") {
            for (l = CAP_LINKS) cap_link_between(cap_print_xy(l[0]), cap_print_xy(l[1]));
            back_links();
        }
    } else
        for (i = ids) translate([(i - 2.5) * (fl_w + 3), 0, 0]) cap(i);
}

// One spring bar on the +X side (x absolute, y relative to the PCB centre). Mirrored for the other side.
module clip_unit() {
    z0 = front_t + clip_lift;
    // end blocks, standing on the front wall
    for (s = [-1, 1]) translate([clip_in, s*(clip_len + clip_root)/2 - clip_root/2, front_t - 0.01])
        cube([clip_t + 2.0, clip_root, clip_ztop - front_t + 0.01]);
    // the bar, free underneath
    translate([clip_in, -clip_len/2 - 0.5, z0]) cube([clip_t, clip_len + 1.0, clip_ztop - z0]);
    // tooth in the middle: flat underside, ramp on the back so the PCB pushes the bar outward
    translate([0, clip_tooth/2, 0]) rotate([90, 0, 0]) linear_extrude(clip_tooth)
        polygon([[clip_in + 0.2, clip_tz0], [clip_in - clip_over, clip_tz0], [clip_in - clip_over, clip_tz0 + 0.4],
                 [clip_in, clip_ztop], [clip_in + 0.2, clip_ztop]]);
}
module oled_clips() {
    for (sx = [-1, 1]) translate([0, pcb_cy, 0]) scale([sx, 1, 1]) clip_unit();
    // locating pins through the PCB holes
    at_oled_holes() translate([0, 0, post_top - 0.01]) cylinder(d1 = pin_d, d2 = pin_d - 0.5, h = pin_h + 0.01);
}

// Battery holder: 4 ledges standing on the front wall under the battery's ends (outside the OLED), each with
// a short end stop. The battery rests on the ledges bat_gap clear of the OLED; the lid ribs hold it there.
module battery_holder() {
    for (sx = [-1, 1], y = [bat_y0 + 1.0, bat_y1 - 1.0 - bat_pad_l]) scale([sx, 1, 1]) translate([0, y, front_t - 0.01]) {
        translate([bat_w/2 - bat_pad_w, 0, 0]) cube([bat_pad_w + bat_side + 0.01, bat_pad_l, bat_front - front_t + 0.01]);
        translate([bat_w/2 + bat_side, 0, 0]) cube([bat_stop_t, bat_pad_l, bat_front + bat_stop_h - front_t + 0.01]);
    }
}

module body() {
    difference() {
        union() {
            difference() {
                soft_rrect(out_w, out_h, corner, body_d, edge_front);
                translate([0, 0, front_t]) rrect(cav_w, cav_h, 1, body_d);
                // back-side recess over the WHOLE OLED module (glass + PCB + post area): wall in front is win_wall thick
                translate([0, pcb_cy, win_wall]) rrect(rec_w, rec_h, 1, front_t - win_wall + 0.01);
            }
            // OLED PCB posts (rise from the recess floor at z = win_wall)
            at_oled_holes() translate([0, 0, win_wall - 0.01]) cylinder(d = post_d, h = post_top - win_wall + 0.01);
            if (oled_mount == "clip") oled_clips();
            // deck posts
            for (p = DECK_POSTS) translate([p[0], p[1], front_t - 0.01]) cylinder(d = ipost_d, h = deck_z0 - front_t + 0.01);
            translate([0, 0, front_t - 0.01]) xiao_holder();
            battery_holder();
            // lid posts (tall, fused to the nearest wall)
            for (p = LID_POSTS) hull() {
                translate([p[0], p[1], front_t - 0.01]) cylinder(d = ipost_d, h = lipface - front_t + 0.01);
                if (p[0] != 0) translate([p[0] > 0 ? cav_w/2 - 0.2 : -cav_w/2 - 0.0, p[1] - 0.1, front_t - 0.01]) cube([0.2, 0.2, lipface - front_t + 0.01]);
                else translate([p[0] - 0.1, p[1] < 0 ? -cav_h/2 - 0.0 : cav_h/2 - 0.2, front_t - 0.01]) cube([0.2, 0.2, lipface - front_t + 0.01]);
            }
        }
        // OLED window: straight cut + rounded edge curving in from the front face
        translate([0, win_cy, -0.01]) rrect(win_w, win_h, 0.8, front_t + 0.02);
        translate([0, win_cy, 0]) soft_window(win_w, win_h, 0.8, win_round);
        // self-tapping screw pilots for the OLED PCB (no inserts here)
        if (oled_mount != "clip")
            at_oled_holes() translate([0, 0, post_top - oled_pilot_len]) cylinder(d = oled_pilot_d, h = oled_pilot_len + 0.01);
        for (p = DECK_POSTS) translate([p[0], p[1], deck_z0 - deck_pocket_d]) cylinder(d = insert_hole_d, h = deck_pocket_d + 0.01);
        for (p = LID_POSTS) translate([p[0], p[1], lipface - lid_pocket_d]) cylinder(d = insert_hole_d, h = lid_pocket_d + 0.01);
        // 6 cap holes
        for (b = BUTTONS) translate([b[0], yc + b[1], 0]) cap_hole();
        // pocket in the front wall around the XIAO latch arm, so the arm starts lower (longer = less strain)
        translate([-latch_w/2 - 0.3, xiao_top_y + snap_gap - 0.3, front_t - latch_root])
            difference() {
                cube([latch_w + 0.6, latch_t + 0.6, latch_root + 0.01]);
                translate([0.3, 0.3, -0.01]) cube([latch_w, latch_t, latch_root + 0.03]);
            }
        // closed USB-C hole in the BOTTOM wall. 2D profile: x, and z (case z).
        xz_prism(-out_h/2 - 0.01, -cav_h/2 + 0.01) translate([0, front_t + usb_H]) stadium(usb_ow, usb_oh);
        // pocket on the inside of the bottom wall for the PCB's end (a little taller than the PCB, so it can tilt in)
        if (usb_in > 0) translate([-(xiao_w/2 + 0.2), xiao_bot_y - 0.2, front_t + cradle_h])
            cube([xiao_w + 0.4, usb_in + 0.21, xiao_pcb + 0.4]);
    }
}

/* ======================== DECK (local z: 0 = back/cbore face, deck_t = switch face) ======================== */
// The part is turned over (180 deg about Y) to go into the case, so its local X is the case's -X.
// deck_flat() is drawn in case X; deck() mirrors it. Never place deck() with mirror(): a print can't be mirrored.
module deck() mirror([1, 0, 0]) deck_flat();
module deck_flat() {
    difference() {
        translate([0, deck_cy, 0]) rrect(deck_w, deck_h, 2, deck_t);
        for (p = DECK_POSTS) translate([p[0], p[1], -0.01]) {
            cylinder(d = screw_clear_d, h = deck_t + 0.02);
            if (deck_cbore_h > 0) cylinder(d = cbore_d, h = deck_cbore_h + 0.01);
        }
        for (b = BUTTONS) translate([b[0], yc + b[1], 0]) {
            translate([-(sw + 0.2)/2, -(sw + 0.2)/2, deck_t - 0.6]) cube([sw + 0.2, sw + 0.2, 0.61]);
            for (sx = [-1, 1], sy = [-1, 1])
                translate([sx*sw_leg_x/2, sy*sw_leg_y/2, -0.01]) cylinder(d = 1.4, h = deck_t + 0.02, $fn = 16);
        }
    }
}

/* ======================== LID (local z: 0 = outer face, lid_t = inner face) ======================== */
// The battery rests directly on the lid's inner face. A thin ring lip locates the lid;
// it is left out across the battery band (the battery fills the width there).
// Pads under the 4 lid posts carry the screws.
// Like the deck, the lid is turned over to go on: lid() mirrors lid_flat(), which is drawn in case X.
module lid() mirror([1, 0, 0]) lid_flat();
module lid_flat() {
    lf = lid_t;
    iw = cav_w - 2*lip_gap;    ih = cav_h - 2*lip_gap;
    difference() {
        union() {
            soft_rrect(out_w, out_h, corner, lid_t, edge_back);
            translate([0, 0, lf - 0.01]) {
                difference() {
                    rrect(iw, ih, 1, lip_h + 0.01);
                    translate([0, 0, -0.01]) rrect(iw - 2*lip_w, ih - 2*lip_w, 0.5, lip_h + 0.03);
                    translate([-cav_w/2 - 1, bat_y0 - bat_xy, -0.01]) cube([cav_w + 2, bat_l + 2*bat_xy, lip_h + 0.03]);
                }
                // pads under the lid posts (kept inside the cavity outline)
                intersection() {
                    for (p = LID_POSTS) translate([p[0], p[1], 0]) cylinder(d = ipost_d, h = lip_h + 0.01);
                    rrect(iw, ih, 1, lip_h + 0.01);
                }
                // deck stop: backs up the Back-button corner of the deck (0.1 mm short of touching)
                translate([deck_stop[0], deck_stop[1], 0]) cylinder(d = deck_stop_d, h = body_d - (deck_z0 + deck_t) - 0.1 + 0.01);
                // battery ribs: when the switches make the case deeper than the battery needs, these fill the gap
                // so the battery can't rattle (bat_z clearance kept)
                if (bat_rib_h > 0.3) for (f = [0.2, 0.5, 0.8])
                    translate([-(bat_w - 4)/2, bat_y0 + f*bat_l - 0.6, 0]) cube([bat_w - 4, 1.2, bat_rib_h + 0.01]);
            }
        }
        for (p = LID_POSTS) translate([p[0], p[1], -0.01]) {
            cylinder(d = screw_clear_d, h = lf + lip_h + 0.1);
            cylinder(d = cbore_d, h = lid_cbore_h + 0.01);
        }
    }
}

// Extrude a 2D profile drawn in (y, height) along X, from x0 to x1
module yz_prism(x0, x1) translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0, convexity = 6) children();

// XIAO snap-in holder, drawn in case X/Y with z = height above the front wall's inner face.
//   USB end:  a shelf under the PCB end (the hole and the pocket in the bottom wall hold this end down)
//   far end:  on each side of the open middle (battery wires) a springy latch, and outside it a rigid corner post
//             (shelf + backstop + side guide): the posts, not the latches, take the push when a cable is plugged in
module xiao_holder() {
    yb = xiao_bot_y;  yt = xiao_top_y;
    xo = xiao_w/2 + snap_gap;                  // inner face of the side guides
    translate([-xo, -cav_h/2 - 0.5, 0]) cube([2*xo, yb + 1.2 + cav_h/2 + 0.5, cradle_h]);
    for (s = [-1, 1]) scale([s, 1, 1]) {
        xp = latch_w/2 + wire_w;               // inner face of the corner post (wire gap between it and the latch)
        translate([xp, yt + snap_gap, 0]) cube([xo + 1.2 - xp, 1.2, xiao_H1 + 0.5]);
        translate([xp, yt - 1.2, 0]) cube([xo + 1.2 - xp, 1.2 + snap_gap + 0.01, cradle_h]);
        translate([xo, yt - 1.8, 0]) cube([1.2, 1.8 + snap_gap + 0.01, xiao_H1 + 0.5]);
    }
    // the single latch: arm, tooth with a lead-in ramp
    yz_prism(-latch_w/2, latch_w/2) {
        ya = yt + snap_gap;
        polygon([[ya, -latch_root], [ya + latch_t, -latch_root], [ya + latch_t, xiao_H1 + 1.7], [ya + latch_t - 0.4, xiao_H1 + 1.7],
                 [yt - latch_over, xiao_H1 + 0.5], [yt - latch_over, xiao_H1 + 0.1], [ya, xiao_H1 + 0.1]]);
    }
}

/* ======================== TEST PARTS ======================== */
module test_cap() {
    // a plate with one cap hole, identical to the real body; print it plus one cap
    difference() {
        rrect(24, 24, 2, front_t);
        cap_hole();
    }
    // the flange ledge the cap rests against is the plate's back face
}
module test_oled() {
    intersection() {
        body();
        translate([0, pcb_cy, 0]) rrect(out_w + 1, pcb_h + 2*fit + 2*wall + 1, 1, (oled_mount == "clip" ? clip_ztop : post_top) + 0.4);
    }
}

// Top section of the case: OLED window + clips + the battery bay behind it + the 2 top lid posts.
// Print test_top (front face down) and test_top_lid (outer face down), snap the OLED in, lay the
// battery behind it and screw the lid slice on with the 2 top screws. The bottom edge is open
// (the real deck's top edge, which stops the battery sliding down, is not included).
test_y0 = deck_y1 - 0.5;   // cut just above the top row of cap holes
module test_top() {
    intersection() {
        body();
        translate([-out_w, test_y0, -1]) cube([2*out_w, out_h, body_d + 2]);
    }
}
module test_top_lid() {
    intersection() {
        lid();
        translate([-out_w, test_y0, -1]) cube([2*out_w, out_h, lid_t + body_d + 2]);
    }
}

// Battery holder test: a low slice of the body across the screen + battery band (OLED window, clips, the 4
// battery ledges and their end stops). Snap the OLED in, lay the battery on the ledges and check that it sits
// flat, clears the OLED by the air gap (bat_gap) and can't slide sideways. Quick to print: no lid, low walls.
// The lid does NOT fit this piece (use test_top + test_top_lid for that), so the lid posts are cut to short stubs
// without screw holes: sliced at the wall height they ended up flush with the walls and looked like real screw points.
bat_test_y0 = bat_y0 - 1.5;
bat_test_y1 = pcb_cy + rec_h/2 + 1.5;
module test_battery() {
    stub_z = lipface - lid_pocket_d - 0.5;      // just below the screw holes
    difference() {
        intersection() {
            body();
            translate([-out_w, bat_test_y0, -1]) cube([2*out_w, bat_test_y1 - bat_test_y0, bat_front + bat_stop_h + 2.0]);
        }
        intersection() {   // only inside the cavity, so the walls stay whole
            translate([0, 0, stub_z]) rrect(cav_w, cav_h, 1, body_d);
            for (s = [-1, 1]) translate([s*lid_px - ipost_d, lid_py - ipost_d/2 - 0.1, stub_z]) cube([2*ipost_d, 2*ipost_d, body_d]);
        }
    }
}

// Bottom section of the case: the XIAO snap-in holder, USB-C hole and the 2 bottom lid posts.
// Print test_bottom (front face down), click the XIAO in and plug a cable in. test_bottom_lid is optional.
// The top edge is open (cut just below the Down button's cap hole).
test_by1 = xiao_top_y + 2.0;
module test_bottom() {
    intersection() {
        body();
        translate([-out_w, -out_h, -1]) cube([2*out_w, test_by1 + out_h, body_d + 2]);
    }
}
module test_bottom_lid() {
    intersection() {
        lid();
        translate([-out_w, -out_h, -1]) cube([2*out_w, test_by1 + out_h, lid_t + body_d + 2]);
    }
}

// Button section: the front plate under the D-pad + Back with all 6 cap holes and the 3 deck posts
// (heat-set inserts), no side walls. Print it with the caps, the switch deck and 3 inserts + screws
// to check the cap fit, the switch press and the screw points without printing the whole case.
// The lid's stop for the deck's Back corner is not included.
module test_buttons() {
    intersection() {
        body();
        translate([-(cav_w/2 - 0.1), deck_y0 - 0.5, -1]) cube([cav_w - 0.2, deck_h + 2.0, body_d + 2]);   // 0.1 in from the side walls, clear of the XIAO latches
    }
}

// Bottom port: the XIAO snap-in holder, the front plate under it and only the piece of the bottom wall
// around the USB-C hole (no side walls, no lid posts). Click the XIAO in and plug a cable in.
port_hw = xiao_w/2 + 2.5;                                        // half width of the port test
port_zt = front_t + usb_H + usb_oh/2 + 1.5;                      // top of the port test (1.5 mm above the USB-C hole)
module test_port() {
    intersection() {
        body();
        union() {
            translate([-port_hw, -cav_h/2, -1]) cube([2*port_hw, xiao_top_y + 2.0 + cav_h/2, port_zt + 1]);
            translate([-port_hw, -out_h/2 - 1, -1]) cube([2*port_hw, out_h/2 - cav_h/2 + 1.01, port_zt + 1]);
        }
    }
}

/* ======================== ASSEMBLY (preview only) ======================== */
module ghost(c, a = 0.6) color(c, a) children();
module assembly() {
    // cut-away so the inside is visible (removes the +X half of the shell)
    color("lightgray", 0.35) difference() {
        body();
        translate([0.01, -200, -1]) cube([200, 400, 100]);
    }
    ghost("orange", 0.9) difference() { translate([0, 0, body_d + lid_t]) rotate([0, 180, 0]) lid(); translate([0.01, -200, -1]) cube([200, 400, 100]); }
    ghost("seagreen", 0.9) difference() { translate([0, 0, deck_z0 + deck_t]) rotate([0, 180, 0]) deck(); translate([0.01, -200, -1]) cube([200, 400, 100]); }
    // OLED PCB + glass
    ghost("navy", 0.9) translate([-pcb_w/2, pcb_cy - pcb_h/2, post_top]) cube([pcb_w/2, pcb_h, pcb_t]);
    ghost("black", 0.9) translate([-glass_w/2, glass_cy - glass_ph/2, win_wall + glass_gap]) cube([glass_w/2, glass_ph, glass_h]);
    // switches
    for (b = BUTTONS) if (b[0] <= 0) ghost("red", 0.9) translate([b[0] - sw/2, yc + b[1] - sw/2, sw_top]) cube([sw, sw, sw_h]);
    // caps (rotate 180 deg about Y: flange back toward +z, finger face at z = -proud)
    if (cap_link)
        for (c = ["white", "red"]) ghost(c, 1) difference() { translate([0, yc, front_t + fl_t]) rotate([0, 180, 0]) caps(c); translate([0.01, -200, -1]) cube([200, 400, 100]); }
    else for (i = [0 : 5]) if (BUTTONS[i][0] <= 0)
        ghost(i == 5 ? "red" : "white", 1) translate([BUTTONS[i][0], yc + BUTTONS[i][1], front_t + fl_t]) rotate([0, 180, 0]) cap(i);
    // XIAO + battery
    ghost("purple", 0.9) translate([-xiao_w/2, xiao_bot_y, front_t + cradle_h]) cube([xiao_w/2, xiao_l, xiao_pcb]);
    ghost("silver", 1) xz_prism(xiao_bot_y - usb_over, xiao_bot_y + 7.3) translate([0, front_t + usb_H]) stadium(usb_rw, usb_rh);
    ghost("gold", 0.9) translate([-bat_w/2, bat_y0, bat_front]) cube([bat_w/2, bat_l, bat_t]);
}

if (part == "body") body();
else if (part == "caps") caps("white");
else if (part == "cap_back") caps("red");
else if (part == "caps_preview") for (c = ["white", "red"]) color(c) caps(c);
else if (part == "deck") deck();
else if (part == "lid") lid();
else if (part == "test_cap") test_cap();
else if (part == "test_oled") test_oled();
else if (part == "test_top") test_top();
else if (part == "test_top_lid") test_top_lid();
else if (part == "test_bottom") test_bottom();
else if (part == "test_bottom_lid") test_bottom_lid();
else if (part == "test_buttons") test_buttons();
else if (part == "test_port") test_port();
else if (part == "test_battery") test_battery();
else if (part == "assembly") assembly();
else if (part == "none") {}
else {
    body();
    translate([out_w + 6, 0, 0]) lid();
    translate([-(out_w + 6), deck_cy, 0]) deck();
}
