# Architecture

## Control loop (as implemented in firmware)

![Control flowchart](figures/control_flowchart.png)

```
                    ┌──────────────────────────────┐
                    │            ESP32             │
   sensors ────────►│  read → threshold decision   │────────► actuators
   MQ-135  (CO2)    │  CO2 > 500 ppm → fan ON      │         DC fan (aeration)
   DHT22   (T/RH)   │  LDR dark      → LEDs ON     │         4× white grow LEDs
   LDR     (light)  └──────────────┬───────────────┘
                                   │ every 5 s
                    ┌──────────────▼───────────────┐
                    │        dual-cloud telemetry  │
                    │  Blynk IoT  → live dashboard │
                    │               + state events │
                    │  Apps Script → Google Sheets │
                    │               (long-term log)│
                    └──────────────────────────────┘
```

## Signal chain

| Stage | Component | Role |
|---|---|---|
| Sense | MQ-135 (analog, GPIO35) | CO₂ proxy — Rs/R0 curve → ppm, temperature-compensated |
| Sense | DHT22 (GPIO14) | temperature + humidity (also feeds the compensation term) |
| Sense | LDR module (GPIO32, digital) | dark/light state → photoperiod trigger |
| Decide | ESP32 (Arduino framework) | threshold logic: fan above 500 ppm, LEDs in darkness |
| Act | DC fan (GPIO26), 4× white LEDs (GPIO12/13/25/23) | aeration + photosynthetic light |
| Monitor | Blynk IoT (V0–V5) | live gauges, toggles, `logEvent` push notifications on actuator state changes |
| Store | Apps Script webhook → Google Sheets | one row per reading, every 5 s |
| Analyze | Jupyter + Pandas + Matplotlib/Seaborn | time-series cleanup, run comparison, efficiency figures |

## Enclosure

3.3 L borosilicate vessel, *Chlorella vulgaris* culture, sodium bicarbonate
CO₂ source, sealed dark chamber; sensor node and fan mounted on the lid
(prototype photographs in the README).
