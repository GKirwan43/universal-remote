// Collision checker: render with -D 'part="none"' -D 'a="body"' -D 'b="battery"'
// If the two solids do not overlap, OpenSCAD reports an empty object.
include <../player_case.scad>
a = "body";
b = "battery";
tilt = 7; slide = 0;

// PCB + USB-C shell + a 2.5 mm high parts block over the board (kept 1 mm back from the short ends, 1.4 mm from the long edges)
module xiao_solid() {
    translate([-xiao_w/2, xiao_bot_y, front_t + cradle_h]) cube([xiao_w, xiao_l, xiao_pcb - 0.001]);
    xz_prism(xiao_bot_y - usb_over, xiao_bot_y + 7.3) translate([0, front_t + usb_H]) stadium(usb_rw, usb_rh);
    translate([-xiao_w/2 + 1.4, xiao_bot_y + 1.0, front_t + xiao_H1]) cube([xiao_w - 2.8, xiao_l - 2.0, 2.5]);
}

module solid(n) {
    if (n == "body") body();
    else if (n == "lid") translate([0, 0, body_d + lid_t]) rotate([0, 180, 0]) lid();
    else if (n == "deck") translate([0, 0, deck_z0 + deck_t]) rotate([0, 180, 0]) deck();
    else if (n == "battery") translate([-bat_w/2, bat_y0, bat_front]) cube([bat_w, bat_l, bat_t]);
    else if (n == "xiao") xiao_solid();
    // the same board tilted about its USB end while it goes in (tilt = angle, slide = mm still to go)
    else if (n == "xiaotilt") translate([0, xiao_bot_y + slide, front_t + cradle_h + 0.01]) rotate([tilt, 0, 0])
        translate([0, -xiao_bot_y, -(front_t + cradle_h)]) xiao_solid();
    else if (n == "pcb") translate([-pcb_w/2, pcb_cy - pcb_h/2, post_top]) cube([pcb_w, pcb_h, pcb_t]);
    // thin probe filling the air gap under one clip bar: must not touch the body
    else if (n == "clipgap") translate([clip_in - 0.1, pcb_cy - clip_len/2 + 0.01, front_t + 0.01]) cube([clip_t + 0.2, clip_len - 0.02, clip_lift - 0.02]);
    // free space the bar needs when it is pushed outward by 0.8 mm
    else if (n == "cliptravel") translate([clip_in + clip_t + 0.01, pcb_cy - clip_len/2 + 0.01, front_t + 0.01]) cube([0.8, clip_len - 0.02, clip_ztop - front_t]);
    else if (n == "oledback") translate([-pcb_w/2, pcb_cy - pcb_h/2, post_top + pcb_t]) cube([pcb_w, pcb_h, oled_back]);
    else if (n == "glass") translate([-glass_w/2, glass_cy - glass_ph/2, win_wall + glass_gap]) cube([glass_w, glass_ph, glass_h]);
    else if (n == "switches") for (bb = BUTTONS) translate([bb[0] - sw/2, yc + bb[1] - sw/2, sw_top]) cube([sw, sw, sw_h]);
    else if (n == "caps" && cap_link) translate([0, yc, front_t + fl_t]) rotate([0, 180, 0]) caps();
    else if (n == "caps") for (i = [0 : 5]) translate([BUTTONS[i][0], yc + BUTTONS[i][1], front_t + fl_t]) rotate([0, 180, 0]) cap(i);
    else if (n == "legs") for (bb = BUTTONS) translate([bb[0] - sw/2, yc + bb[1] - sw/2, deck_z0 + deck_t]) cube([sw, sw, leg_clear]);
}

intersection() { solid(a); solid(b); }
