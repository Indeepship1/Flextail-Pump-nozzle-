// =============================================================================
// Two-tank auto top-off -- printed parts (OpenSCAD, units = mm)
// Select a part:  openscad -D 'part="sensor_holder"' -o out.stl ato_parts.scad
// or run ./render_all.sh to export everything.
//
// Material: PETG (enclosure: ASA, feeder spare #44), TPU for "sensor_pad".  4+ walls, 40%+ infill.
// Tube sinker: 100% infill.
// !! MEASURE your actual parts and edit the parameters below before printing !!
// =============================================================================

part = "all";   // sensor_base | sensor_holder | sensor_pad | outlet_clamp | outlet_clip | wall_clip |
                // lid_bulkhead | lid_ring | tube_sinker | enclosure_base | enclosure_lid |
                // coupon_main_pocket | all

$fn = 64;
eps = 0.01;

// ---------- common hardware ----------
tube_od    = 6.35;   // 1/4" airline tubing OD (measure: some airline is 4x6 mm -> 6.0)
tube_bore  = tube_od + 0.25;  // snug friction fit
m3_clear   = 3.4;
m3_tap     = 2.6;    // self-tapping M3 into plastic
m3_nut_af  = 5.6;    // across flats (+ clearance)
m3_nut_t   = 2.6;

// ---------- XKC-Y25 sensor (measure yours!) ----------
sensor_w   = 28.0;   // width  (horizontal on the glass)
sensor_h   = 28.0;   // height (vertical on the glass)
sensor_t   = 11.0;   // thickness, sensing face to back
sensor_cable_w = 6;  // cable exit notch width (top of holder)
sens_clr   = 0.4;    // clearance per side

// sensor rail base (taped to the glass with VHB)
rail_w     = 10;     // width of each side rail
base_h     = 90;     // total height -> about 50 mm of vertical adjustment
base_t     = 5;      // thickness (sensor face sits in the window, flush with the glass)
base_end   = 6;      // solid bridge at top and bottom
pad_t      = 1.0;    // TPU pad behind the sensor (presses its face onto the glass)

// ---------- rim outlet clip ----------
rim_t      = 8.0;    // thickness of the tank rim/frame (measure!)
rim_clr    = 0.6;
clip_w     = 15;     // clip width
clip_t     = 3;
clip_out_drop = 22;  // outside leg length
clip_in_drop  = 28;  // inside leg length
clip_arm      = 22;  // how far the tube ring sits inward from the glass

// ---------- rim outlet CLAMP (feeder spares #26 M4 thumb screw, #27 M4 nut, #28 pads) ----------
glass_max  = 10.0;   // thickest glass / rim the clamp takes
clamp_w    = 20;
jaw_in_t   = 5;  jaw_out_t = 10;
jaw_depth  = 25;
m4_hole    = 4.4;  m4_nut_af = 7.0; m4_nut_t = 3.2;

// ---------- reservoir lid bulkhead ----------
hole_d     = 51;     // hole drilled in the stock bucket lid (2" hole saw = 50.8)
lid_t      = 2.5;    // stock bucket lid thickness at the hole
flange_extra = 9;    // flange overlap past the hole (radius)
n_tube_ports = 2;    // suction lines (one per pump)

// ---------- controller enclosure ----------
box_L = 180; box_W = 110; box_H = 55;  // inner dimensions
wall  = 2.4;
relay_board   = [75, 55];  // 4ch relay module board size
relay_holes   = [69.5, 49.5]; // its mounting-hole spacing (measure!)
// main board = the fish feeder's 50 x 70 perfboard (ESP32 DevKit in headers + MP1584 + connectors),
// held in a snap pocket with the feeder's proven fit values (test coupon B)
MAIN_L = 70.0; MAIN_W = 50.0; MAIN_T = 1.6;
POCKET_CLR  = 0.15;        // board-to-pocket clearance per side
POCKET_WALL = 1.2;
SNAP_TAB_W  = 10.0;        // flexing tab width (two, middle of the long walls)
SNAP_LIP    = 0.9;         // hook overhang from the wall
MAIN_REST   = 4.0;         // board sits this high (clearance for the solder side)
main_x0 = 92; main_y0 = 8; // pocket inner corner; ESP32 USB end toward +X
INSERT_HOLE = 4.0; INSERT_DEPTH = 6.0;   // M3 heat-set inserts (feeder spares #24)
pump_cut_d    = 28;        // wall cut-out for the pump motor (measure!)
pump_ear_span = 40;        // pump mounting-ear hole spacing (measure!)
pump_x        = [110, 158];// pump centres along the front wall
gland_d       = 12.7;      // PG7 cable gland
gland_x       = [30, 60, 90];
dc_jack_d     = 8.2;       // feeder spare #19: panel-mount 5.5x2.1 jack, M8 thread

// =============================================================================
// Sensor mount: rail base (VHB to glass) + sliding holder, locked by 2x M3
// =============================================================================
win_w = sensor_w + 2*sens_clr;
base_w = win_w + 2*rail_w;
slot_x = win_w/2 + rail_w/2;               // slot centres (+/-)
slot_len = base_h - 2*base_end - 8;

module sensor_base() {
    difference() {
        translate([-base_w/2, 0, 0]) cube([base_w, base_h, base_t]);
        // sensor window (through)
        translate([-win_w/2, base_end, -eps]) cube([win_w, base_h - 2*base_end, base_t + 2*eps]);
        for (s = [-1, 1]) {
            // M3 slot (through)
            translate([s*slot_x, base_h/2, -eps])
                hull() for (d = [-1, 1]) translate([0, d*slot_len/2, 0])
                    cylinder(d = m3_clear, h = base_t + 2*eps);
            // nut channel on the glass side (nuts drop in before taping)
            translate([s*slot_x - m3_nut_af/2 - 0.3, base_h/2 - slot_len/2 - 4, -eps])
                cube([m3_nut_af + 0.6, slot_len + 8, m3_nut_t + 0.3]);
            // height ticks every 5 mm on the front face of the rails
            for (y = [base_end + 4 : 5 : base_h - base_end - 4])
                translate([s*(base_w/2) - (s > 0 ? 2.5 : 0), y - 0.3, base_t - 0.6])
                    cube([2.5, 0.6, 0.6 + eps]);
        }
    }
}

hold_h = sensor_h + 2*sens_clr + 8;
pocket_d = sensor_t - base_t + pad_t - 0.4;   // 0.4 mm squeeze on the pad
hold_t = pocket_d + 3;

module sensor_holder() {
    // printed roof-down: the pocket opens upward on the bed
    difference() {
        translate([-base_w/2, 0, 0]) cube([base_w, hold_h, hold_t]);
        // sensor pocket
        translate([-win_w/2, 4, 3]) cube([win_w, sensor_h + 2*sens_clr, pocket_d + eps]);
        // cable exit notch at the top
        translate([-sensor_cable_w/2, hold_h - 4 - eps, 3]) cube([sensor_cable_w, 4 + 2*eps, pocket_d + eps]);
        // M3 clearance + counterbore (screw head on the room side)
        for (s = [-1, 1]) translate([s*slot_x, hold_h/2, -eps]) {
            cylinder(d = m3_clear, h = hold_t + 2*eps);
            cylinder(d = 6.2, h = 2.0);
        }
    }
}

module sensor_pad() {
    cube([sensor_w - 1, sensor_h - 1, pad_t]);
}

// =============================================================================
// Rim outlet clip: hooks over the rim and holds the tube end above the water (air gap)
// Profile drawn in XY (X across the rim, Y vertical), extruded clip_w.
// =============================================================================
module outlet_clip() {
    g = rim_t + rim_clr;
    ring_od = tube_bore + 5;
    ring_x = g + clip_t + clip_arm;
    ring_y = -clip_in_drop + clip_t/2;
    difference() {
        union() {
            linear_extrude(clip_w) {
                translate([-clip_t, 0]) square([g + 2*clip_t, clip_t]);           // top bridge
                translate([-clip_t, -clip_out_drop]) square([clip_t, clip_out_drop]); // outside leg
                translate([g, -clip_in_drop]) square([clip_t, clip_in_drop]);     // inside leg
                translate([g, -clip_in_drop]) square([clip_t + clip_arm, clip_t]); // arm
                // grip bump on the outside leg
                translate([0, -clip_out_drop + 4]) circle(r = 0.8, $fn = 16);
            }
            // tube ring (vertical bore in use)
            translate([ring_x, ring_y - 5, clip_w/2]) rotate([-90, 0, 0]) cylinder(d = ring_od, h = 10);
        }
        translate([ring_x, ring_y - 5 - eps, clip_w/2]) rotate([-90, 0, 0]) cylinder(d = tube_bore, h = 10 + 2*eps);
    }
}

// =============================================================================
// Rim outlet CLAMP: the fish feeder's thumb-screw clamp idea, for glass/rim up to glass_max.
// Profile in XY (X across the glass, outside = -X, Y vertical), extruded clamp_w.
// Inner jaw (water side) carries an arm with the tube ring at rim height (air gap).
// The M4 nut drops into a slot from the top; the screw is turned from outside.
// Stick a rubber pad (feeder spare #28) on the inner jaw face.
// =============================================================================
module outlet_clamp() {
    ch = glass_max + 1;
    ring_od = tube_bore + 5;
    ring_x = ch + jaw_in_t + 18;
    screw_y = -jaw_depth/2 - 1;
    difference() {
        union() {
            linear_extrude(clamp_w) {
                translate([-jaw_out_t, 0]) square([jaw_out_t + ch + jaw_in_t, clip_t]);    // top bridge
                translate([-jaw_out_t, -jaw_depth]) square([jaw_out_t, jaw_depth]);     // outer jaw
                translate([ch, -jaw_depth]) square([jaw_in_t, jaw_depth]);              // inner jaw
                translate([ch, 0]) square([ring_x - ch, clip_t]);                       // arm (top level)
                translate([ch + jaw_in_t, -6]) polygon([[0, 0], [6, 6], [0, 6]]);       // arm gusset
            }
            translate([ring_x, clip_t - 10, clamp_w/2]) rotate([-90, 0, 0]) cylinder(d = ring_od, h = 10);
        }
        // tube bore
        translate([ring_x, clip_t - 10 - eps, clamp_w/2]) rotate([-90, 0, 0]) cylinder(d = tube_bore, h = 10 + 2*eps);
        // M4 screw through the outer jaw
        translate([-jaw_out_t - eps, screw_y, clamp_w/2]) rotate([0, 90, 0]) cylinder(d = m4_hole, h = jaw_out_t + 2*eps);
        // nut slot from the top (nut bears on the outer material when tightened)
        translate([-6.6, screw_y - m4_nut_af/cos(30)/2 - 0.2, clamp_w/2 - (m4_nut_af + 0.2)/2])
            cube([m4_nut_t + 0.4, -screw_y + clip_t + m4_nut_af, m4_nut_af + 0.2]);
    }
}

// =============================================================================
// Wall clip: snap ring for the tube + hook channel for the flat Cat6 cable
// =============================================================================
module wall_clip(len = 10) {
    r_in = tube_bore/2; r_out = r_in + 2;
    cx = 9; cy = 2.5 + r_out - 1;   // ring overlaps the base (no tangent contact)
    difference() {
        linear_extrude(len) {
            translate([-8, 0]) square([42, 2.5]);                    // base strip
            difference() {                                           // tube C-ring
                translate([cx, cy]) circle(r = r_out);
                translate([cx, cy]) circle(r = r_in);
                translate([cx - (tube_od*0.8)/2, cy]) square([tube_od*0.8, r_out + 1]); // snap opening
            }
            translate([20, 0]) square([2, 6.1]);                     // cable post
            translate([20, 4.6]) square([11, 1.5]);                  // cable roof
            translate([29.5, 4.0]) square([1.5, 1]);                 // retaining barb
        }
        // countersunk screw hole (or use VHB under the base)
        translate([-4, 2.5 + eps, len/2]) rotate([90, 0, 0]) {
            cylinder(d = m3_clear, h = 3);
            cylinder(d1 = 6.5, d2 = m3_clear, h = 1.6);
        }
    }
}

// =============================================================================
// Reservoir lid bulkhead: drill one 2" hole in the stock bucket lid.
// Flange on top, clamp ring underneath, 3x M3 through the lid.
// =============================================================================
fl_d = hole_d + 2*flange_extra;
bolt_r = hole_d/2 + flange_extra/2;

module lid_bulkhead() {
    difference() {
        union() {
            cylinder(d = fl_d, h = 3);                                  // flange
            translate([0, 0, -lid_t]) cylinder(d = hole_d - 0.6, h = lid_t + eps); // spigot
            for (i = [0 : n_tube_ports - 1]) rotate(i * 360 / n_tube_ports)
                translate([hole_d/4, 0, 0]) cylinder(d = tube_bore + 5, h = 13); // strain-relief bosses
        }
        for (i = [0 : n_tube_ports - 1]) rotate(i * 360 / n_tube_ports)
            translate([hole_d/4, 0, -lid_t - eps]) cylinder(d = tube_bore, h = 20);
        translate([0, 0, -lid_t - eps]) cylinder(d = 2.5, h = 10);       // vent hole
        for (a = [30 : 120 : 359]) rotate(a) translate([bolt_r, 0, -eps]) {
            cylinder(d = m3_clear, h = 4);
            translate([0, 0, 1.4]) cylinder(d = 6.2, h = 2);           // counterbore
        }
    }
}

module lid_ring() {
    difference() {
        cylinder(d = fl_d, h = 4);
        translate([0, 0, -eps]) cylinder(d = hole_d - 0.6 + 0.6, h = 4 + 2*eps);
        for (a = [30 : 120 : 359]) rotate(a) translate([bolt_r, 0, -eps]) {
            cylinder(d = m3_clear, h = 5);
            cylinder(d = m3_nut_af / cos(30), h = m3_nut_t + 0.3, $fn = 6); // nut trap
        }
    }
}

// Keeps each suction tube end on the bottom of the bucket. Print at 100% infill.
module tube_sinker() {
    difference() {
        cylinder(d = 26, h = 30);
        translate([0, 0, -eps]) cylinder(d = tube_bore, h = 30 + 2*eps);
        // side windows so water reaches the tube end
        for (a = [0, 90]) translate([0, 0, 6]) rotate([90, 0, a]) cylinder(d = 5, h = 30, center = true);
    }
}

// =============================================================================
// Controller enclosure: ESP32 + relay board + buck converter + 2 pumps
// Mount it ABOVE the reservoir waterline with the glands facing DOWN (drip loops).
// =============================================================================
oL = box_L + 2*wall; oW = box_W + 2*wall; oH = box_H + wall;
boss_d = 7;

module standoff(h = 5) {
    difference() { cylinder(d = 6, h = h); translate([0, 0, 1]) cylinder(d = m3_tap, h = h); }
}
// Snap pocket for the 50 x 70 main board. Origin = pocket inner corner on the floor.
// Board rests on 4 corner pads (MAIN_REST high); two flexing tabs in the long walls hook over it.
pk_L = MAIN_L + 2*POCKET_CLR; pk_W = MAIN_W + 2*POCKET_CLR;
pk_H = MAIN_REST + MAIN_T + 2.6;
module main_pocket() {
    hook_z = MAIN_REST + MAIN_T + 0.1;
    // walls, with slots that free the two tabs
    difference() {
        translate([-POCKET_WALL, -POCKET_WALL, 0]) cube([pk_L + 2*POCKET_WALL, pk_W + 2*POCKET_WALL, pk_H]);
        translate([0, 0, -eps]) cube([pk_L, pk_W, pk_H + 2*eps]);
        for (y = [-POCKET_WALL - eps, pk_W - eps]) for (sx = [-1, 1])
            translate([pk_L/2 + sx*(SNAP_TAB_W/2 + 0.4) - 0.4, y, 1.5]) cube([0.8, POCKET_WALL + 2*eps, pk_H]);
        // wire exits at the 4 corners
        for (x = [-POCKET_WALL - eps, pk_L - 3.5 + eps], y = [-POCKET_WALL - eps, pk_W - eps])
            translate([x, y, MAIN_REST + MAIN_T]) cube([3.5 + POCKET_WALL, POCKET_WALL + 2*eps, 5]);
    }
    // hooks on the tabs (45 deg lead-in on top)
    for (side = [0, 1]) translate([pk_L/2 - SNAP_TAB_W/2, side ? pk_W : 0, hook_z])
        mirror([0, side, 0]) rotate([90, 0, 90]) linear_extrude(SNAP_TAB_W)
            polygon([[0, 0], [SNAP_LIP, 0], [0, SNAP_LIP + 1.2]]);
    // corner rest pads
    for (x = [0, pk_L - 6], y = [0, pk_W - 6]) translate([x, y, 0]) cube([6, 6, MAIN_REST]);
}

module enclosure_base() {
    difference() {
        union() {
            difference() {
                translate([-wall, -wall, -wall]) cube([oL, oW, oH]);
                cube([box_L, box_W, box_H + eps]);
            }
            // lid screw bosses
            for (x = [boss_d/2, box_L - boss_d/2], y = [boss_d/2, box_W - boss_d/2])
                translate([x, y, 0]) difference() {
                    cylinder(d = boss_d, h = box_H);
                    translate([0, 0, box_H - INSERT_DEPTH]) cylinder(d = INSERT_HOLE, h = INSERT_DEPTH + eps);
                }
            // relay board standoffs (board at x 9..84, y 9..64)
            for (dx = [-1, 1], dy = [-1, 1])
                translate([9 + relay_board[0]/2 + dx*relay_holes[0]/2, 9 + relay_board[1]/2 + dy*relay_holes[1]/2, 0])
                    standoff(5);
            // main board snap pocket (ESP32 USB end toward +X)
            translate([main_x0, main_y0, 0]) main_pocket();
            // external mounting tabs
            for (x = [20, box_L - 20], y = [-wall - 10, box_W + wall])
                translate([x - 8, y, -wall]) difference() {
                    cube([16, 10, 3]);
                    translate([8, 5, -eps]) cylinder(d = 4.5, h = 4);
                }
        }
        // pump cut-outs + ear holes in the front wall (y = box_W)
        for (px = pump_x) translate([px, box_W - eps, box_H/2]) rotate([-90, 0, 0]) {
            cylinder(d = pump_cut_d, h = wall + 2*eps);
            for (s = [-1, 1]) translate([s*pump_ear_span/2, 0, 0]) cylinder(d = m3_clear, h = wall + 2*eps);
        }
        // cable glands in the back wall (y = 0): power, Tank A cable, Tank B Cat6
        for (gx = gland_x) translate([gx, -wall - eps, box_H*0.65]) rotate([-90, 0, 0])
            cylinder(d = gland_d, h = wall + 2*eps);
        // DC jack in the left wall
        translate([-wall - eps, 85, box_H*0.65]) rotate([0, 90, 0]) cylinder(d = dc_jack_d, h = wall + 2*eps);
        // label: which relay is which (embossed into the floor)
        translate([10, 70, -0.6]) linear_extrude(0.6 + eps)
            text("R1 A-FILL  R2 A-HIGH  R3 B-FILL  R4 B-HIGH", size = 3.2);
    }
}

module enclosure_lid() {
    difference() {
        union() {
            translate([-wall, -wall, 0]) cube([oL, oW, 2.4]);
            // locating lip
            translate([0.4, 0.4, -2]) difference() {
                cube([box_L - 0.8, box_W - 0.8, 2]);
                translate([1.6, 1.6, -eps]) cube([box_L - 4, box_W - 4, 2 + 2*eps]);
            }
        }
        // screw holes
        for (x = [boss_d/2, box_L - boss_d/2], y = [boss_d/2, box_W - boss_d/2])
            translate([x, y, -3]) cylinder(d = m3_clear, h = 10);
        // vent slots above the relay board
        for (i = [0 : 7]) translate([15 + i*8, 18, -3]) cube([3, 40, 10]);
        // LED window + USB access slot above the ESP32's USB end (+X edge of the main board)
        translate([main_x0 + pk_L - 12, main_y0 + pk_W/2 - 8, -3]) cylinder(d = 5, h = 10);
        translate([main_x0 + pk_L - 8, main_y0 + pk_W/2 - 7, -3]) cube([14, 14, 10]);
    }
}

// =============================================================================
if (part == "sensor_base")    sensor_base();
if (part == "sensor_holder")  sensor_holder();
if (part == "sensor_pad")     sensor_pad();
if (part == "outlet_clamp")   outlet_clamp();
if (part == "outlet_clip")    outlet_clip();      // fixed-fit alternative (measure rim_t)
if (part == "coupon_main_pocket") { translate([-3, -3, -1.2]) cube([pk_L + 6, pk_W + 6, 1.2]); main_pocket(); }
if (part == "wall_clip")      wall_clip();
if (part == "lid_bulkhead")   lid_bulkhead();
if (part == "lid_ring")       lid_ring();
if (part == "tube_sinker")    tube_sinker();
if (part == "enclosure_base") enclosure_base();
if (part == "enclosure_lid")  enclosure_lid();
if (part == "all") {          // preview layout only
    sensor_base();
    translate([60, 0, 0]) sensor_holder();
    translate([110, 0, 0]) sensor_pad();
    translate([0, -60, 0]) outlet_clamp();
    translate([60, -60, 0]) wall_clip();
    translate([150, -60, 0]) lid_bulkhead();
    translate([230, -60, 0]) lid_ring();
    translate([150, 20, 0]) tube_sinker();
    translate([0, 120, 0]) enclosure_base();
    translate([0, 260, 0]) enclosure_lid();
}
