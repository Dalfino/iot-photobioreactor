# IoT-Based Photobioreactor

**ESP32 closed-loop photobioreactor for microalgae CO₂ sequestration — sensing,
threshold control and dual-cloud telemetry, validated with a 61 % CO₂ removal run.**

![prototype](docs/figures/prototype_assembled.png)

![CO2 over time](docs/figures/co2_over_time.png)

*60-minute validation run, 18 May 2025: with automation (green) the chamber falls
from 550.75 to 213.47 ppm as the culture photosynthesises; without automation (blue)
the same biology drifts into a respiratory surge and a late tipping-point spike.*

| Metric | Result |
|---|---|
| CO₂ concentration (60 min, with automation) | **550.75 → 213.47 ppm** |
| CO₂ removed | **337.28 ppm ≈ 61.2 %** of the starting level |
| Without automation (same chamber) | 551 → 2205 ppm in 40 min, then 729 → 4022 ppm (tipping point) |
| Culture / vessel | *Chlorella vulgaris*, 3.3 L closed dark chamber, sodium bicarbonate CO₂ source |
| Control setpoint | fan aeration above 500 ppm; grow LEDs on in darkness |

## What it does

1. **Senses** the chamber continuously — MQ-135 (CO₂ proxy), DHT22 (temperature +
   humidity), LDR (light state).
2. **Decides on thresholds** — fan aeration whenever CO₂ exceeds 500 ppm; white grow
   LEDs whenever the chamber reads dark, so photosynthesis never starves.
3. **Reports to two clouds at once** — Blynk IoT for live gauges and push notifications
   on every actuator state change; Google Apps Script → Google Sheets as the structured
   long-term log (one row per reading, 5 s cadence).

## Hardware

| Component | Interface | Role |
|---|---|---|
| ESP32 (DevKit) | — | control + connectivity |
| MQ-135 gas sensor | ADC (GPIO35) | CO₂ proxy, Rs/R0 curve with temperature compensation |
| DHT22 | GPIO14 | temperature + humidity |
| LDR module | GPIO32 (digital) | dark/light detection |
| DC fan | GPIO26 | aeration / gas exchange |
| 4× white LEDs | GPIO12/13/25/23 | photosynthetic light source |
| Vessel | — | 3.3 L borosilicate, sealed dark chamber |

![electronics](docs/figures/prototype_electronics.png)

## Firmware

Single-sketch Arduino/ESP32 firmware ([`firmware/iot_photobioreactor.ino`](firmware/iot_photobioreactor.ino)):
sensor reads → threshold decisions → actuator drive → Blynk virtual-writes (V0–V5) →
Apps Script webhook POST. Credentials are placeholders by design — fill them in locally
(`BLYNK_AUTH_TOKEN`, Wi-Fi, webhook URL) and never commit them.

![Blynk live view](docs/figures/blynk_dashboard.png)

The cloud side is a ~40-line Apps Script webhook ([`cloud/apps_script_webhook.js`](cloud/apps_script_webhook.js))
that appends one row per reading. Offline analysis used Jupyter + Pandas with
Matplotlib/Seaborn for the run comparison.

## Repository map

| Path | What's there |
|---|---|
| `firmware/` | the ESP32 sketch (control loop, MQ-135 conversion, telemetry) |
| `cloud/` | Google Apps Script webhook (Sheets logger) |
| `data/` | validation-run endpoints and first/last-minute extracts, transcribed from the report |
| `docs/architecture.md` | signal chain + control loop (flowchart above) |
| `docs/figures/` | prototype, wiring diagram, control flowchart, result charts |

## Honest limitations

- **MQ-135 is a broad VOC sensor**, not an NDIR CO₂ meter — the ppm curve is the
  standard approximation and R0 (1185.54 Ω) comes from a clean-air burn-in that drifts
  over weeks. Directional trends are trustworthy; absolute ppm is indicative.
- **Threshold control has no hysteresis** — near the 500 ppm setpoint the fan can
  chatter. A dead-band or PID would fix it.
- **Apps Script webhook uses `setInsecure()`** on the ESP32 TLS client (redirect-chain
  workaround). Pin the cert or proxy through something with real verification before
  treating this as production telemetry.
- Single-run validation on one vessel — repeated runs and a second chamber would make
  the comparison statistically solid.

## Where it can go next

- NDIR sensor upgrade (MH-Z19 class) for calibrated CO₂.
- Hysteresis / PID, then the roadmap the report already points at:
  **machine-learning-based optimization** of light and aeration schedules.
- Second chamber as a permanent control group.

## Provenance

Final-year project report *"IoT-Based Photobioreactor"* — AMINURHAKIM BIN MOHD FUAD,
Bachelor of Information Technology (Hons) Internet of Things, Universiti Kuala Lumpur
(Malaysian Institute of Information Technology), March 2025. Supervised work; a
conference version was prepared with the supervisor (A. M. Fuad & A. Lajis).
The firmware here is the report's own Appendix A code, cleaned and released;
the 79-page report itself is a university submission and is not redistributed —
numbers are cross-checkable against it on request.

## License

MIT — see [LICENSE](LICENSE).
