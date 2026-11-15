#!/usr/bin/env bash
# Export every part to stl/. Requires OpenSCAD on PATH.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p stl
for p in sensor_base sensor_holder sensor_pad outlet_clamp outlet_clip wall_clip lid_bulkhead lid_ring tube_sinker enclosure_base enclosure_lid coupon_main_pocket; do
  echo "-> $p"
  openscad -q -D "part=\"$p\"" -o "stl/$p.stl" ato_parts.scad
done
echo "Done. STLs in $(pwd)/stl"
