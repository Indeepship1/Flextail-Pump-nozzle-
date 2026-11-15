# Two-Tank Aquarium Auto Top-Off (ATO)

Fills two 5-gal tanks about 20 ft apart from one reservoir.
- **Two independent non-contact sensors per tank**, wired so either one can stop the pump.
- The sensors switch the pumps through relays, so **filling works without any code**.
- An **ESP32 only monitors** the sensors and alerts you at **http://tank-ato.local**.

It is built to match the [fish feeder](https://github.com/Indeepship1/fish-feeder): the same ESP32 + 50 × 70 perfboard main board, MP1584 buck, 12 V supply and DC jack, and the same firmware stack (PlatformIO, WiFiManager setup portal, web page, OTA updates). **About two dozen BOM lines come from the feeder spares** (see `BOM.csv`, column "From feeder spares?").

## Layout
```
[5-gal bucket reservoir] ── printed lid bulkhead ── 2 suction tubes (with sinkers)
        │
[Controller box, ASA] main board (ESP32 + MP1584) · 4-ch relay board · 2 peristaltic pumps
   │  ~2 ft tube + sensor cable           │  ~20 ft tube + flat Cat6 along the wall
 TANK A                                 TANK B
   FILL sensor (XKC-Y25, outside glass, at the water line)
   HIGH sensor (XKC-Y25, ~½" above the line)        ← backup cutoff
   Thumb-screw rim clamp: tube end held above the water (air gap)
```

## Wiring: see [wiring_diagram.svg](wiring_diagram.svg)
```
12V+ ─► R1 (A-FILL) COM→NO ─► R2 (A-HIGH) COM→NO ─► Pump A+   Pump A− ─► GND
12V+ ─► R3 (B-FILL) COM→NO ─► R4 (B-HIGH) COM→NO ─► Pump B+   Pump B− ─► GND
DC jack ─► Wago 12V / GND ─► pumps (22 AWG, off-board) and J1 on the main board
```

**Main board (feeder-style 50 × 70 perfboard, uncut):**

| Part | Connection |
|---|---|
| J1 (5.08 screw terminal) | 12 V in → MP1584 IN+; C1 100 µF across 12 V / GND |
| MP1584EN (on 4 male pins) | OUT 5 V → ESP32 VIN, J2-1, J3-1, J4-1, J5-VCC. **Check it reads ~5.0 V before plugging in the modules** |
| ESP32 DevKit V1 (female headers) | GPIO32 A-FILL · GPIO33 A-HIGH · GPIO25 B-FILL · GPIO26 B-HIGH · GPIO27 RES · GND |
| D1–D5 BAT43 | anode → GPIO, cathode (band) → that sensor's OUT net |
| R1–R5 10 kΩ (optional) | GPIO → 3V3: stronger pull-up against noise on the 20 ft run |
| J2 Tank A, J3 Tank B (JST-XH 4) | 1 = 5 V, 2 = GND, 3 = FILL OUT, 4 = HIGH OUT |
| J4 Reservoir (3 pins) | 5 V, GND, RES OUT |
| J5 → relay board (6 pins, Dupont) | VCC, GND, IN1 = A-FILL, IN2 = A-HIGH, IN3 = B-FILL, IN4 = B-HIGH |

Each sensor OUT net connects three things: the connector pin, the relay IN pin, and its diode's cathode. Example: A-FILL = J2-3 = J5-IN1 = D1 cathode.

**Fail-safe polarity (important):** set each sensor's black MODE wire so OUT **pulls low when it sees NO water**. A relay then closes only when its sensor is powered, healthy and dry. A dead sensor, broken wire or lost 5 V leaves the relay open, so the pump stops. Confirm this on the bench, because wire colours vary between sellers.

**Tank B over flat Cat6 (8 wires):** 5 V on 2 wires, GND on 2 wires, FILL, HIGH, 2 spare.

### Safety layers per tank
1. FILL sensor + relay
2. HIGH sensor + relay (independent backup)
3. Any sensor, wire or power fault opens the relay, so the pump stops
4. Mechanical outlet timer limits daily run time (2 × 15 min ≈ 3 L/day per tank worst case)
5. Peristaltic pumps can't siphon, and the air gap at the outlet stops back-siphoning

## Parts: [BOM.csv](BOM.csv)
Same columns as the feeder BOM, plus **"From feeder spares?"**.
- **To buy: about $139.** Breakdown: 5× XKC-Y25, relay board, 2 pumps, BAT43 diodes, flat Cat6, PG7 glands, Wagos, outlet timer, tubing + barbs, M3 top-up, VHB, bucket.
- **About $131** if you skip the reservoir sensor. Add about $10 if your spares have no JST-XH housings and crimps.
- **From the feeder spares:** ESP32, 12 V supply, DC jack, MP1584, perfboard, headers, J1, JST-XH headers, 100 µF cap, 10 k resistors, Dupont leads, 3-core wire, heat-shrink, M3 inserts + screws, M4 thumb screws + nuts, rubber pads, silicone, ASA/PETG/TPU, USB cable.
- **Not used:** NEMA 17, TMC2209, A3144 + magnet, silica gel. The pumps are DC peristaltics switched by relays.
- You need **2** M4 thumb screws and nuts (one clamp per tank). Buy one more if your spares only have one.

## Printed parts: `cad/ato_parts.scad` → `cad/stl/`
Edit the parameters at the top of the file to match **your measured** parts, then run `cad/render_all.sh`. The ones most likely to need changing are `sensor_w/h/t`, `glass_max`, `tube_od`, `pump_cut_d`, `pump_ear_span` and `relay_holes`. The 50 × 70 board pocket uses the feeder's proven fit values (`POCKET_CLR` 0.15, `SNAP_LIP` 0.9).

| Part | Qty | Material | Notes |
|---|---|---|---|
| `coupon_main_pocket` | 1 | ASA | **Print first.** The perfboard should snap in and stay put (same check as feeder coupon B). |
| `enclosure_base` + `enclosure_lid` | 1 each | ASA | 50 × 70 snap pocket, relay standoffs, pump cut-outs, 3× PG7, 8.2 mm DC jack hole, M3 heat-set inserts in the lid bosses. Mount above the reservoir with the glands facing down. |
| `sensor_base` | 4 (+1) | PETG | VHB to the outside of the glass. Drop 2 M3 nuts into the back channels first. About 50 mm of height adjustment. |
| `sensor_holder` | 4 (+1) | PETG | Print pocket-up. 2× M3×14 lock it to the base. |
| `sensor_pad` | 4 (+1) | TPU | Goes behind the sensor and presses its face onto the glass. |
| `outlet_clamp` | 2 | PETG | Thumb-screw rim clamp for glass/rim up to 10 mm. The M4 nut drops into the slot from the top. Rubber pad on the inner jaw. Tube ring at rim height. |
| `outlet_clip` | – | PETG | Optional friction-fit alternative (set `rim_t`). |
| `wall_clip` | ~15 | PETG | Tube + flat-cable clip. |
| `lid_bulkhead` + `lid_ring` | 1 each | PETG | 2" hole in the stock bucket lid. |
| `tube_sinker` | 2 | PETG, 100% infill | Keeps the suction tube ends on the bucket floor. |

The reservoir sensor goes on the **outside of the bucket wall**, near the bottom, in a sensor_base + holder.

## Firmware: `firmware/` (PlatformIO, monitoring only)
Same workflow as the feeder:
1. `cd firmware && pio run -t upload` over USB. **Unplug 12 V while on USB.**
2. Join WiFi **TankATO-Setup** and pick your network.
3. Open **http://tank-ato.local**. In Settings, set your time zone (POSIX TZ) and the measured pump rate.
4. Later updates over WiFi: `pio run -e ota -t upload`.

**Web page:** a card per tank (level OK / filling, mL, fills and pump minutes today, live sensor states), reservoir status, latched alerts with an Acknowledge button, a 20-entry history log, and settings.
**API:** `GET /api/status` · `POST /api/settings` · `POST /api/ack` · `POST /api/log/clear` · `POST /api/wifi/reset`.
**Alerts:** fill running too long (default 5 min) · HIGH sensor tripped (or dead) · sensor disagreement (HIGH wet while FILL dry) · FILL sensor chatter (> 40 changes/h) · reservoir empty.
**On-board LED:** slow blink = alert, fast blink = no WiFi.

**Host test of the alert logic:** run `g++ -std=c++17 -Iinclude test/test_alerts/test_alerts.cpp -o test_alerts && ./test_alerts`.

## Commissioning
1. **Each sensor on the bench:** wire it to 5 V and a relay channel. Set the MODE wire so the relay is **ON in air** and **OFF** when the sensor is held against a cup of water. With a multimeter, check the ESP32 GPIO reads below 0.8 V when the sensor is dry.
2. **Fail-safe test:** unplug each sensor and confirm its relay drops out and the pump stops.
3. **Redundancy test:** for each tank, wet only the FILL sensor (pump stops), then wet only the HIGH sensor (pump stops).
4. **ESP32 independence:** unplug the ESP32 and confirm filling still works. Plug it back in and simulate each fault to confirm every alert appears on the page.
5. **Install:** FILL sensor at the water line, away from the filter outflow (ripple causes chatter). HIGH sensor ½" above it. No labels or metal between the sensor and the water. The glass must be no thicker than about 20 mm.
6. Watch the levels and history for a week, then shorten the outlet-timer windows to match your evaporation.
7. **Maintenance:** replace the peristaltic pump tubing about once a year. Wipe the glass at each sensor occasionally.
