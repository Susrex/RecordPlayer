# Bill of materials – DIY record player

## Mechanics

| # | Part | Qty | Material / source | File |
|---|---|---|---|---|
| 1 | Top board | 1 | 6 mm MDF, laser cut | `laser_cut/top_board_6mm.dxf` |
| 2 | Platter discs (A, B1, B2, C, D) | 5 | 3 mm MDF, laser cut, glued | `laser_cut/platter_discs_3mm_x5.dxf` |
| 3 | Bearing housing | 1 | PLA, 3D printed | `3d_print/bearing_housing.stl` |
| 4 | Bottom cap | 1 | PLA, 3D printed | `3d_print/bottom_cap_m5.stl` |
| 5 | Platter hub | 1 | PLA, 3D printed | `3d_print/hub_v6_flange100_3setscrews.stl` |
| 6 | Record spindle plug | 1 | PLA, 3D printed | `3d_print/record_spindle_plug_v4_ribs9.0_short.stl` |
| 7 | Motor pulley | 1 | PLA, 3D printed | `3d_print/pulley_v4_D.stl` |
| 8 | Legs | 9 | PLA, 3D printed | `3d_print/leg_20x100_M3.stl` |
| 9 | Tonearm pivot base | 1 | PLA, 3D printed | `3d_print/pivot_base_v7_44mm_bearings_top_bottom.stl` |
| 10 | Tonearm fork | 1 | PLA, 3D printed | `3d_print/pivot_fork_v8_wire_hole_through.stl` |
| 11 | Tonearm collar | 1 | PLA, 3D printed | `3d_print/pivot_collar_10mm_v3_wire_hole.stl` |
| 12 | Headshell | 1 | PLA, 3D printed | `3d_print/tonearm_headshell_10mm_tube.stl` |
| 13 | Counterweight | 1 | PLA, 3D printed | `3d_print/tonearm_counterweight_10mm_big_48x40.stl` |
| 14 | Ball bearing 608 (8 × 22 × 7) | 4 | 2 spindle, 2 tonearm pivot | lab |
| 15 | Steel rod Ø8 mm (spindle) | 1 | hardened steel | lab |
| 16 | Delrin ball 7.9 mm + M5 washer (thrust bearing) | 1 | | lab |
| 17 | Round PU belt 3 mm, welded loop ≈ 945 mm | 1 | RS 309-8202 | bought |
| 18 | Aluminium tube Ø10 × 1 mm (tonearm) | 1 | | bought |
| 19 | Magnet, small neodymium | 1 | speed sensor | lab |
| 20 | M3 grub screw + nut (hub) | 3 | | lab |
| 21 | M3 screws, nuts, lock nuts (housing, pivot, hinge, legs, motor, hub) | ~30 | | lab |
| 22 | NEMA stepper 14HS20-1504S (35x35x52)| 1 | | lab |
| 23 | servo TGY1501 | 1 | | lab |
| 24 | Lift arm | 1 | PLA, 3D printed | `design/3d_print/lift_arm.step` |
| 25 | Lift arm circle cap | 1 | PLA, 3D printed | `design/3d_print/lift_arm_cicle_cap.step` |
| 26 | Lift arm gate | 1 | PLA, 3D printed | `design/3d_print/lift_arm_gate.step` |
| 27 | Lift circle | 1 | PLA, 3D printed | `design/3d_print/lift_circle.step` |
| 28 | Platform bottom | 1 | PLA, 3D printed | `design/3d_print/platform_bottom.step` |
| 29 | Platform top | 1 | PLA, 3D printed | `design/3d_print/platform_top.step` |
| 30 | Stepper cap | 1 | PLA, 3D printed | `design/3d_print/stepper_cap.step` |
| 31 | Stepper case | 1 | PLA, 3D printed | `design/3d_print/stepper_case.step` |
| 32 | Stepper coupling | 1 | PLA, 3D printed | `design/3d_print/stepper_coupling.step` |
| 33 | Stepper stand | 1 | PLA, 3D printed | `design/3d_print/stepper_stand.step` |

## Electronics

| # | Part | Qty | Use |
|---|---|---|---|
| 1 | Arduino Uno | 1 | controller |
| 2 | Stepper motor NEMA 17 | 1 | platter drive |
| 3 | Stepper driver A4988 | 2 | platter motor, rotation of tonearm lifter |
| 4 | Hall sensor module HW-484 | 2 | platter speed, detection of tonearm |
| 5 | Push button | 3 | platter start / stop, place and remove tonearm |
| 6 | Capacitor 100 µF | 2 | driver motor supply |
| 7 | 12 V DC power supply + DC jack | 1 | motors and Arduino |
| 8 | Breadboard + jumper wires | 1 | wiring |

## Audio

| # | Part | Qty | Use |
|---|---|---|---|
| 1 | Cartridge Shure M75MB Type 2 | 1 | stylus |
| 2 | 4-wire cable (2 × servo cable) | 1 | cartridge to RCA, through the tube |
| 3 | RCA cable (one end cut and soldered) | 1 | tonearm to preamp |
| 4 | Phono preamp (MM / RIAA) | 1 | |
| 5 | Active speakers with RCA input | 1 pair | |
