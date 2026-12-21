# Case build guide: OLED + 6 buttons + XIAO ESP32-C3 + 700 mAh LiPo

[Back to the main README](../README.md)

A tall rectangular handheld case designed in OpenSCAD. The 0.96" OLED is at the top, six printed button caps (D-pad + Back) are under it, and the XIAO ESP32-C3 sits at the bottom (USB-C out of the bottom wall, so it charges from the bottom). The 702540 battery lies sideways **behind the OLED**. Nothing is stacked behind the buttons, which is what keeps the case thin (layout "B", about 20 mm; the earlier layout was 22 mm).

> **Status: designed and checked in software only.** All parts export as valid STLs and a pairwise overlap check found no collisions, but **nothing has been printed or fit-tested.** Items marked **ASSUMED** below are guesses; measure your real parts and edit the values at the top of `player_case.scad` before printing the full case.

## Files

```
player_case.scad         the parametric model (edit the values at the top)
stl/                     parts of the real case
test_prints/             small pieces to print first (fit tests)
previews/                renders
tools/                   collision_check.scad (overlap checker)
archive/oled_only_case/  the first, simpler OLED-only case (kept for reference)
```

| File (in `stl/`) | What it is |
|---|---|
| `player_body.stl` | Front shell: OLED window, 6 cap holes, posts, USB-C hole and the XIAO snap-in holder. |
| `player_button_caps.stl` | The **white** part of the button caps: the 5 D-pad caps plus the thin bars that join all 6 caps, so none can turn in its hole. Print together with `player_button_back.stl`. See `previews/linked_caps.png`. |
| `player_button_back.stl` | The **red** part: the Back cap, already lined up with the white part. In Bambu Studio import both STLs at once, answer **Yes** to loading them as a single object with multiple parts, then give each part its filament. They print as one joined piece. |
| `player_switch_deck.stl` | Flat plate that holds the 6 tactile switches behind the caps. |
| `player_lid.stl` | Flat back cover: thin locating lip and a stop that backs up the deck's Back-button corner. |

| File (in `test_prints/`) | What it is |
|---|---|
| `fit_button_cap.stl` | Front plate with ONE cap hole. Print it with one cap to check the fit/feel. |
| `fit_oled.stl` | OLED bezel + posts only. Print it to check the screen window and fit. |
| `fit_top_body.stl` + `fit_top_lid.stl` | Top 36 mm of the body (full depth) and the matching lid piece: screen window, clips, battery bay and the 2 top lid posts. Print both to check that the screen **and** the battery fit with the lid screwed on. |
| `fit_bottom_body.stl` (+ optional `fit_bottom_lid.stl`) | Bottom ~24 mm of the body: XIAO snap-in holder, USB-C hole and the 2 bottom lid posts. Print it first: click the XIAO in, check that the USB-C is flush and that a cable plugs in fully. |
| `fit_buttons.stl` | Button section only, no side walls: the front plate with all 6 cap holes and the 3 deck posts (heat-set inserts). Print it with the caps and `stl/player_switch_deck.stl`, press in 3 inserts and screw the deck on to check cap fit, switch press and the screw points. See `previews/test_buttons.png`. |
| `fit_battery.stl` | Battery holder only: a low slice of the body across the screen + battery band (OLED window, clips, the 4 battery ledges and end stops), no lid. Snap the OLED in, lay the battery on the ledges and check it sits flat, does not touch the OLED or its clips and can't slide sideways. See `previews/test_battery.png`. |
| `fit_port.stl` | ESP32 port only: the XIAO snap-in holder, the plate under it and just the piece of bottom wall around the USB-C hole (no side walls, no lid posts). Quicker than `fit_bottom_body.stl`: click the XIAO in and plug a cable in. See `previews/test_port.png`. |

## Overall size

- **49 x 100.5 x 19.95 mm** (W x H x D): body 17.95 mm deep + lid 2 mm.
- Depth is set by the **battery stack** behind the OLED (18.5 mm before `bat_gap` and `bat_z` were raised). The 8 mm switches (`sw_h`), 2 mm deck and trimmed legs end at z = 15.5, 2.45 mm short of the lid.
- Behind the OLED: PCB back at z = 5.2, clip teeth to z = 6.95, **3.2 mm air gap** (`bat_gap`; 1.2 mm was too little, a blob of glue behind the screen pushed the battery into the lid), battery 7.0 mm, 0.8 mm clearance (`bat_z`, room for the cell to swell). Parts or glue behind the PCB can be up to about 4.9 mm tall. Put a thin piece of soft foam between battery and lid if it rattles.
- **Lid corners:** the 4 lid posts stop 2 mm short of the lid's screw pads (`lid_post_gap`), so an insert that sits proud can't lift the corners. The lid closes on the case rim; tighten the screws gently, only until it is closed.
- **Battery holder:** the battery does not touch the screen. It rests on 4 ledges standing on the front wall under its two ends (the battery is 40 mm wide, the OLED only 27.5 mm, so the ends overhang it). Each ledge is 2.7 x 4 mm (`bat_pad_w`, `bat_pad_l`) with a 0.8 mm end stop on the outside that rises 2.5 mm up the battery's end (`bat_stop_t`, `bat_stop_h`), 0.4 mm play per end (`bat_side`). The ledges sit near the battery's corners so the leads and side wires pass between them. The lid keeps the battery from lifting off the ledges (0.8 mm play). See `previews/test_battery.png`.
- Top to bottom inside: OLED (battery behind it), 5 mm gap, buttons + deck, then the XIAO. The battery sits 2 mm above the deck's top edge (`wire_gap`, a channel for the wires) and 1.4 mm below the top lid posts.
- **Side wire channels:** 3 mm open on the left and right of the button deck (`side_wire`), 3.4 mm beside the deck screw posts, for the display and battery wires. Raising `side_wire` by 1 mm makes the case 2 mm wider. See `previews/wire_channels.png` (wires in red).
- Screen window: 22.744 x 11.864 mm (lit area 21.744 x 10.864 plus 0.5 mm margin each side), with a 1.2 mm rounded edge curving into it (`win_round`).
- **Rounded edges:** 3 mm round-over around the front face (`edge_front`), 2 mm around the back (`edge_back`), 0.6 mm on the button cap tops (`edge_cap`). The front and back faces print face-down, so each curve finishes in a 45-degree bevel where it meets the bed (`edge_bed_angle`; set it to 0 for a perfectly round edge, which needs supports or a resin printer). See `previews/rounded_edges.png`.
- The glass sits **1.7 mm** behind the front face (was 2.5 mm): the wall in front of the display is 1.6 mm (`win_wall`; 1.0 mm was too thin). The rest of the front wall stays 2.4 mm so the button caps keep their guide depth. Lower `win_wall` to bring the screen closer, raise it for a stiffer bezel.
- **The recess covers the whole module outline** (PCB 27.5 x 27.8 mm + 0.4 mm clearance per side = 28.3 x 28.6 mm, `mod_rec`), so the glass, PCB corners and the four OLED posts all sit inside it; the posts rise from the recess floor. Check your actual module with calipers (PCB size, glass-front to PCB-front thickness) and edit `pcb_w`, `pcb_h`, `stack_t`, `mod_rec` before printing. Print `fit_oled.stl` first.

## Components and the dimensions used

| Part | Value used | Source |
|---|---|---|
| OLED module (GME12864-11 style, SSD1306, I2C) | PCB 27.5 x 27.8 x 1.2 mm; active area 21.744 x 10.864 mm; top of active area 6.37 mm from PCB top edge; panel 26.7 x 19.26 mm; glass front to PCB back 3.5 mm (max); mounting holes 2.0 mm dia, centred 2.0 mm from the PCB edges | Datasheet drawing (GME12864-11.pdf). **Verify your Elegoo module with calipers**: the PCB width is +-0.5 mm. |
| Tactile switches (x6) | 6 x 6 mm through-hole, **8 mm tall** (seat to stem top, measured), legs 6.5 x 4.5 mm apart, ~100-160 gf | Set `sw_h` to your switch height; the case depth follows it. |
| Seeed XIAO ESP32-C3 | 21 x 17.8 mm PCB, **1.0 mm thick ASSUMED** (`xiao_pcb`); total height **4.5 mm ASSUMED**; USB-C shell 8.94 x 3.26 mm, sticking out **1.2 mm** past the PCB end (`usb_over`, **ASSUMED**) | Seeed wiki gives only 21 x 17.8 mm. Measure `usb_over` and `xiao_pcb`: they decide whether the USB-C ends flush. |
| LiPo battery, 702540, 700 mAh | 7.0 x 25 x 40 mm, lying sideways (40 mm across the case) | Label code. Measure the real thickness: pouch cells vary by about +-0.2 mm (`bat_t`, `bat_z`). Must have a protection circuit. The XIAO's fixed ~380 mA charge current is about 0.5C for this cell, which is fine. |
| Heat-set inserts (x7: 3 deck + 4 lid posts) | **M2 x 2 mm long** (what is on hand); hole in plastic 3.2 mm (`insert_hole_d`), posts 5.6 mm dia | Check your inserts' outer diameter and the maker's hole advice; edit `insert_hole_d` (and `ipost_d` = hole + 2.4). |
| Screws, deck + lid | **M2 x 6** | See below. |
| OLED PCB fixing | **Printed snap clips, no screws** (default, `oled_mount = "clip"`); M1.6 self-tapping is still available with `oled_mount = "screw"` | M2 x 6 cannot be used here, see below. |

### XIAO snap-in holder and flush USB-C

See `previews/xiao_snap_holder.png`. The holder is part of the **body**; the lid does not touch the XIAO.

- **To fit the board:** parts side toward you (toward the lid). Tilt it about 9 degrees, slide the USB-C into the oval hole, then press the far end down until both clips click. **To remove it:** pull the two clips away from the board with a fingernail and lift that end.
- **Open for wires:** both long sides (signal wires), 5 mm underneath (BAT+/BAT-), and a 2.4 mm gap on each side of the latch (`wire_w`) where the battery wires come out.
- The slot is 0.5 mm longer than the board's nominal 21 mm (`xiao_l_clr`; the first print was too short at the clip end).
- **One wide latch** in the middle of the far edge (10 x 1.2 mm, `latch_w` x `latch_t`, reaching 0.4 mm over the edge). It replaced two 3.3 x 1 mm corner clips, which were too flimsy. The arm starts 1.2 mm down in a pocket in the front wall (`latch_root`, leaving 1.2 mm of wall), so it is 7.2 mm long and bends gently. A rigid post at each far corner takes the push when a cable goes in. The middle 10 mm of the far edge's top 0.5 mm must be free of parts where the latch lands.
- Calculated latch strain is about 1.4 % (the first print's clips were 2.1 % and broke). Width does not add strain, so the wide latch holds harder without bending further. It is still across the print layers, so **PETG is safer** than PLA. Softer: lower `latch_t` or `latch_over`; longer: raise `latch_root` (leave at least 1.2 mm of front wall).
- **Flush USB-C:** depends on `usb_over` (1.2 mm, **ASSUMED**). Measure it.

### OLED snap clips (replace the 4 OLED screws)

See `previews/oled_clips.png`.

- One springy bar along each side of the PCB (0.8 mm thick, 18 mm long), held at both ends, with a tooth in the middle that reaches 0.5 mm over the PCB. Four 1.7 mm pins go through the PCB's corner holes to locate it.
- **The 0.6 mm gap under each bar must stay open**, or the bar can't bend. It prints as an 18 mm bridge: no supports there, and clear any sagging strands with a thin blade before fitting the screen.
- **Fit:** push the PCB in from the back, square to the posts, until both teeth click. To remove it, push each bar outward in the middle and lift the PCB.
- Calculated strain while snapping in is about 1.7 % (2.7 % if the PCB is 0.5 mm wide of nominal). **Use PETG**; PLA may crack.
- Tune with `clip_over` (reach), `clip_gap` (play), `clip_len` (softer if longer), `clip_lift` (gap underneath) and `pin_d`.
- The OLED header pins must be removed or replaced with wires.

### Screws (7 inserts, 7 x M2 x 6)

| Where | Qty | Screw | Range the model allows |
|---|---|---|---|
| Deck to its 3 posts (two lower + one in the empty top-row slot; no counterbore: heads sit on the back of the deck; 4.5 mm blind hole, insert in the top 2 mm) | 3 | **M2 x 6** | M2 x 4-6.2 |
| Lid to the 4 body corner posts (head recessed 1.6 mm in the lid; 5.0 mm blind hole) | 4 | **M2 x 6** | M2 x 5.4-8.1 |
| *Only with `oled_mount = "screw"`:* OLED PCB to its 4 posts (screw from behind, **self-tapping straight into the plastic, no insert**; pilot hole 1.4 mm x 2.3 mm deep) | 4 | M1.6 x 3 mm (2.7-3.5) | |

- The M2 x 6 screw is already at the top of what the model allows, so longer M2 screws are not needed (they would bottom out in the deck pocket or hit the front wall). M2 x 4 / x 5 also work for the deck, but the lid needs the full M2 x 6.
- Only 2 mm of the screw's thread is in the insert (about 1 x diameter): fine for a lid, but do not over-tighten.
- **The OLED posts cannot use M2 x 6**: the PCB sits only ~2.4 mm in front of the window wall, so a 6 mm screw would come out of the front. The module's 2.0 mm holes are also too tight for an M2 thread. That is why the OLED is held by snap clips instead.

## Button caps

- Each cap is a 9 x 9 mm rounded head in a 9.4 mm hole, sticking out 2.0 mm (`proud`; 0.8 mm looked too thin). A 11 mm flange behind the front wall stops it falling out and presses the switch (0.1 mm gap at rest).
- Symbols are engraved 0.4 mm deep.
- Layout as seen from the front: Back at top-left, Up top-middle; Left / Centre / Right in the middle row; Down below. Pitch 13 mm (X) and 14 mm (Y).
- If the caps stick, raise `cap_clr` (default 0.2 mm per side); if they rattle, lower it.
- The caps are joined into one piece by 6 short straight bars between the flanges (Centre to Up/Down/Left/Right, Back to Up and to the cap below it). The bars are white; the two at Back run 3 mm in under its red flange (`link_tuck`), so the red layers print on top of them and hold the two colours together. The caps stay square in their holes. Each bar is 3 mm wide (`link_w`) and 0.4 mm thick (`link_t`, 2 layers) and lies flat on the bed. If pressing one cap moves its neighbours, lower `link_t` to 0.2 or narrow `link_w`; if the bars snap, raise `link_t`. `cap_link = false` gives loose caps. **Untested.**

## Suggested pins (XIAO ESP32-C3)

| Function | Pin |
|---|---|
| Up | D0 |
| Down | D1 |
| Left | D2 |
| Right | D3 |
| Centre | D6 |
| Back | D10 |
| OLED SDA / SCL | D4 / D5 |
| OLED power | 3V3 and GND |

Wire each switch between its pin and GND (one shared ground bus) and use `INPUT_PULLUP` in firmware. Avoid D8 and D9 (boot-sensitive). D0-D3 can wake the chip from deep sleep.

## Wiring notes

- Solder 28-30 AWG silicone wire directly to the switch legs (trim legs to ~2 mm) and to the XIAO's castellated pads. No header pins: the OLED's header should be removed or replaced with wires too.
- Use one leg from each side of each switch (confirm with a multimeter: continuity only while pressed).
- Battery: the XIAO charges the LiPo itself (380 mA fast / 40 mA trickle per the Seeed wiki). Consider a small JST pigtail soldered to the BAT+/BAT- pads so the battery can be unplugged. **Check battery polarity with a multimeter before connecting**: many packs are wired opposite to the JST standard.
- Add hot glue or Kapton as strain relief on the XIAO pads.
- **Wire routing (new layout):** the battery nearly fills the width behind the OLED. Its leads come out of one 25 mm end; bend them straight down (2.5 mm room at each end) into the 2 mm channel between the battery and the deck's top edge, then run them down either side of the deck (3 mm channels, `side_wire`) to the XIAO. The OLED's 4 wires leave its top-edge pads; solder them **flat** to the PCB (there is only ~3 mm between the PCB back and the battery), then run them down past the battery's end or in front of it, through the same channel and down the side of the deck.
- Put a layer of Kapton tape on the back of the OLED PCB so the battery never presses on its solder joints.

## Printing

- **Material:** PETG (or PLA+ for a first try). 0.4 mm nozzle, 0.2 mm layers, 3-4 perimeters.
- **Body:** front face down. **Caps:** flange down (the engraved top faces up). **Deck:** as exported. **Lid:** outer face down (lip and deck stop point up). No supports should be needed.
- **Order:** (1) `fit_button_cap.stl` + one cap, or `fit_buttons.stl` + caps + deck for the whole button section, and `fit_port.stl` for the XIAO, (2) `fit_battery.stl` (quick battery holder check), then `fit_top_body.stl` + `fit_top_lid.stl` (screen + battery fit with the lid on; `fit_oled.stl` is a quicker screen-only check), then (3) the full set.
- **Screen + battery test:** snap the OLED in, solder or tape its wires flat, put Kapton on its back, lay the battery horizontally behind it (40 mm side across the width, leads at one end), then screw the lid piece on with 2 of the M2 inserts + screws. The lid must sit flat on the rim without the battery pushing it out, and the battery must rest on its 4 ledges with a visible gap to the OLED and its clips. The bottom edge is open on purpose (in the real case the deck's top edge stops the battery sliding down).

## Assembly order

1. Press M2 x 2 mm heat-set inserts into the 3 deck and 4 lid posts, from the open (back) end (the 4 OLED posts take screws directly) (soldering iron ~200-220 C for PLA, ~230 C for PETG; push in slowly and straight).
2. Drop the linked caps into their holes from the back, all at once (flange side toward you).
3. Press the OLED PCB onto its 4 posts from behind until the 2 clip teeth snap over its back face (pins go through the corner holes).
4. Press the switches into the deck's square pockets, trim and solder the wires, then continuity-test each. Looking at the pocket side the right way up, Back is top-left and the empty top slot (screw hole) is top-right. From the solder side it is the other way round.
5. Screw the deck onto its 3 posts (this also traps the caps). The lid's deck stop backs up the fourth corner once the lid is on.
6. Connect the OLED and button wires to the XIAO. Lay the battery behind the OLED (leads down into the wire channel), then snap the XIAO into the body (solder its wires first; BAT+/BAT- wires run under it and out through the gaps on either side of the latch).
7. Test everything, then fit the lid and screw it down with the 4 lid screws.

## Editing the design

Open `player_case.scad` in OpenSCAD and change the values at the top (all in mm), then press F6 and File > Export > STL (test parts go in `test_prints/`). Set `part` to `body`, `caps`, `cap_back`, `caps_preview`, `deck`, `lid`, `test_cap`, `test_oled`, `test_top`, `test_top_lid`, `test_bottom`, `test_bottom_lid`, `test_buttons`, `test_port`, `test_battery`, `both` (print layout) or `assembly` (ghost preview). The console prints checks: insert-pocket floor thickness, screw length ranges, and overall size.

Coordinate note: z = 0 is the front face and z grows toward the back; because you look at the front from -Z, +X appears on your **left** when viewing the front.

## Known open items

- Real XIAO thickness, USB-C height, exact battery thickness, switch leg spacing and insert outer diameter are unverified.
- The space behind the OLED PCB (`oled_back`, 1.5 mm) assumes small back-side parts and flat-soldered wires. If your module has taller parts, raise `oled_back` (the case gets that much deeper).
- OLED snap clips are untested: print `fit_oled.stl` and check that the PCB snaps in, does not rattle, and the bars do not crack. The README's PCB width (27.5 +-0.5 mm) matters: bar inner faces are 28.3 mm apart.
- No power switch or battery-connector cavity is modelled yet.
- The OLED header pins stick ~8 mm out the back: remove them or use wires.
