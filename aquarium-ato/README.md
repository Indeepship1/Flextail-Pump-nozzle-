# Two-Tank Aquarium Auto Top-Off (ATO)

Fills two 5-gal tanks about 20 ft apart from one reservoir.
- **Two independent non-contact sensors per tank**, wired so either one can stop the pump.
- The sensors switch the pumps through relays, so **filling works without any code**.
- An **ESP32 only monitors** the sensors and sends alerts.

## Layout
```
[5-gal bucket reservoir] ── printed lid bulkhead ── 2 suction tubes
        │
[Controller box] 12V supply · 4-ch relay board · buck 5V · ESP32 (monitor) · 2 peristaltic pumps
   │  ~2 ft tube + cable                  │  ~20 ft tube + flat Cat6 along the wall
 TANK A                                 TANK B
   FILL sensor (XKC-Y25, outside glass, at water line)
   HIGH sensor (XKC-Y25, ~½" above the line)        ← backup cutoff
   Rim outlet clip: tube end 1" above the water (air gap)
```

## Wiring
```
12V+ ─► R1 (A-FILL) COM→NO ─► R2 (A-HIGH) COM→NO ─► Pump A+   Pump A− ─► 12V−
12V+ ─► R3 (B-FILL) COM→NO ─► R4 (B-HIGH) COM→NO ─► Pump B+   Pump B− ─► 12V−

12V ─► buck 5V ─► relay board VCC (+ JD-VCC jumper on), all XKC sensors (brown/blue), ESP32 5V/VIN
XKC yellow OUT ─► relay IN1..IN4 (low-level trigger)
XKC yellow OUT ─►|── ESP32 GPIO 32 / 33 / 25 / 26 (reservoir: 27)
                 Schottky BAT43 or 1N5817, cathode (band) toward XKC OUT; internal pull-up on GPIO
Wall ─► mechanical outlet timer ─► 12V supply
```

**Fail-safe polarity (important):** use each sensor's black MODE wire to set it so OUT **pulls low when it sees NO water**. Then a relay closes only when its sensor is powered, healthy and dry. A dead sensor, broken wire or lost 5V leaves the relay open, so the pump stops. Some listings use different colours: confirm the behaviour on the bench (see Commissioning).

**Tank B over Cat6 (8 wires):** 5V on 2 wires, GND on 2 wires, FILL OUT, HIGH OUT, 2 spare.

### Safety layers per tank
1. FILL sensor + relay
2. HIGH sensor + relay (independent backup)
3. Any sensor, wire or power fault opens the relay, so the pump stops
4. Mechanical outlet timer limits daily run time (2 × 15 min ≈ 3 L/day per tank worst case)
5. Peristaltic pumps can't siphon, and the air gap at the outlet stops back-siphoning

## BOM (≈ $135–145)
Links are Amazon searches, so pick a well-reviewed listing. AliExpress is about 50% cheaper but slow.

| Part | Qty | ~Cost | Link |
|---|---|---|---|
| ESP32 dev board (WROOM-32) | 1 | $7 | [Amazon](https://www.amazon.com/s?k=ESP32+WROOM+32+development+board) |
| XKC-Y25-NPN non-contact level sensor (4 tank + 1 optional reservoir) | 5 | $40 | [Amazon](https://www.amazon.com/s?k=XKC-Y25-NPN+non+contact+liquid+level+sensor) |
| 4-ch 5V relay module, optocoupled, low-level trigger | 1 | $8 | [Amazon](https://www.amazon.com/s?k=4+channel+5V+relay+module+optocoupler+low+level+trigger) |
| Buck converter 12V→5V (LM2596) | 1 | $7 | [Amazon](https://www.amazon.com/s?k=LM2596+buck+converter) |
| 12V 2A power supply + female barrel pigtail | 1 | $9 | [Amazon](https://www.amazon.com/s?k=12V+2A+power+supply+5.5x2.1+with+female+barrel+pigtail) |
| 12V peristaltic pump, ~100 ml/min, 3×5 mm tube | 2 | $20 | [Amazon](https://www.amazon.com/s?k=12V+peristaltic+pump+3x5mm+tube) |
| Flat Cat6 cable, 25 ft | 1 | $8 | [Amazon](https://www.amazon.com/s?k=flat+cat6+ethernet+cable+25ft) |
| Schottky diodes BAT43 / 1N5817 (pack) | 1 | $6 | [Amazon](https://www.amazon.com/s?k=1N5817+schottky+diode+pack) |
| PG7 cable glands (pack) | 1 | $6 | [Amazon](https://www.amazon.com/s?k=PG7+cable+gland+nylon) |
| Wago 221 lever connectors | 1 pk | $8 | [Amazon](https://www.amazon.com/s?k=wago+221+lever+nuts+assortment) |
| Mechanical 24-hr outlet timer | 1 | $8 | [Amazon](https://www.amazon.com/s?k=24+hour+mechanical+outlet+timer) |
| Airline tubing 50 ft + barbed reducer assortment | 1 ea | $17 | [Amazon](https://www.amazon.com/s?k=aquarium+airline+tubing+50ft+silicone) |
| M3 screws + nuts assortment | 1 | $7 | [Amazon](https://www.amazon.com/s?k=M3+screw+nut+assortment+stainless) |
| VHB double-sided tape | 1 | $6 | [Amazon](https://www.amazon.com/s?k=3M+VHB+tape+1+inch) |
| 5-gal bucket + lid | 1 | $5 | Home Depot / Lowe's |

To save about $8, skip the reservoir sensor. The pumps can run dry without damage, and the "fill too long" alert will catch an empty reservoir.

## Printed parts: `cad/ato_parts.scad` → `cad/stl/`
Edit the parameters at the top of the file to match **your measured** sensors, rim, pumps and boards, then run `cad/render_all.sh`. The parameters most likely to need changing are `sensor_w/h/t`, `rim_t`, `tube_od`, `pump_cut_d`, `pump_ear_span` and `relay_holes`.

| Part | Qty | Material | Notes |
|---|---|---|---|
| `sensor_base` | 4 (+1) | PETG | VHB to the outside of the glass. Drop 2 M3 nuts into the back channels first. About 50 mm of height adjustment, ticks every 5 mm. |
| `sensor_holder` | 4 (+1) | PETG | Print pocket-up. 2× M3 screws lock it to the base at any height. |
| `sensor_pad` | 4 (+1) | **TPU** | Goes behind the sensor and presses its face flat onto the glass. |
| `outlet_clip` | 2 | PETG | Hooks over the rim. Cut the tube so its end is ≥1" above the water. |
| `wall_clip` | ~15 | PETG | Snap-in tube ring + flat-cable hook. Screw or VHB. |
| `lid_bulkhead` + `lid_ring` | 1 each | PETG | Drill a 2" hole in the stock bucket lid. 3× M3 clamp through the lid. |
| `tube_sinker` | 2 | PETG, 100% infill | Keeps the suction tube ends on the bucket floor. |
| `enclosure_base` + `enclosure_lid` | 1 each | PETG | Relay standoffs, slide-in rails for the ESP32 and buck, pump cut-outs, 3× PG7 glands. Mount above the reservoir with the glands facing down. |

The reservoir sensor goes on the **outside of the bucket wall**, near the bottom, in a sensor_base + holder.

## Firmware: `esphome/ato-monitor.yaml` (monitoring only)
1. Copy `esphome/secrets.example.yaml` to `secrets.yaml` and fill in your WiFi details.
2. Flash over USB: `esphome run ato-monitor.yaml`. Later updates go over WiFi.
3. Open `http://tank-ato-monitor.local` for live status. Home Assistant is optional: see `esphome/home-assistant-alerts.yaml` for phone push alerts.

**Alerts:** fill running longer than 5 min · HIGH sensor tripped (or dead) · sensor disagreement (HIGH wet while FILL dry) · fill sensor chatter · reservoir empty.
**Stats:** fills per day, pump minutes per day, and estimated mL per day for each tank. Set `pump_ml_per_min` after measuring a 1-min run into a cup.

## Commissioning
1. **Each sensor on the bench:** 5V + relay channel. Set the MODE wire so the relay is **ON in air** and **OFF** when the sensor is held against a cup of water. With a multimeter, check the ESP32 GPIO reads below 0.8 V when the sensor is dry.
2. **Fail-safe test:** unplug each sensor and confirm its relay drops out and the pump stops.
3. **Redundancy test:** for each tank, wet only the FILL sensor (pump stops), then wet only the HIGH sensor (pump stops).
4. **ESP32 independence:** unplug the ESP32 and confirm filling still works. Plug it back in and simulate each fault to confirm every alert fires.
5. **Install:** FILL sensor at the waterline, away from the filter outflow (ripple causes chatter). HIGH sensor ½" above it. No labels or metal between the sensor and the water. The glass must be no thicker than about 20 mm.
6. Watch the levels and alert log for a week, then shorten the outlet-timer windows to match your evaporation.
7. **Maintenance:** replace the peristaltic pump tubing about once a year. Wipe the glass at each sensor occasionally.
