# ESP32 Two-Zone Smart Street Lighting

Simulation of a **two-zone smart street lighting** system on **Wokwi / ESP32**: one shared light sensor, two PIR sensors, two PWM LED channels, three control strategies, and a local HTTP dashboard — with control logic running entirely on the edge.

> **Validity note.** Every **Wh figure is a simulation-model estimate**, derived from assumed luminaire power of **0 / 14 / 25 / 40 W** at 0 / 30 / 60 / 100 % brightness over **120 lamp-seconds** per strategy. These are **not** physical wattmeter measurements.
>
> **Remote monitoring** here is the ESP32's **local HTTP web dashboard** (`/api/status`, read-only, 800 ms polling). It is not Telegram, MQTT, or a cloud service.

| | |
|---|---|
| **Group** | 15 — Class RI3BB |
| **Members** | Ali Sajjad Makarim (25/566079/SV/27031) · Muhammad Daffa Izdihar (25/560183/SV/26399) · Salma Nur Rodiah (25/561157/SV/26522) |
| **Lecturer** | Ir. Ardhi Wicaksono Santoso, S.Kom., M.Cs. |
| **Institution** | Applied Bachelor of Internet Engineering Technology, DTEDI, Vocational College, Universitas Gadjah Mada (2026) |
| **Simulation** | <https://wokwi.com/projects/483107727649101825> |
| **Presentation video (YouTube)** | <https://youtu.be/1ofKviHtED0> |

## System overview

- **Two independent zones** (A/B); control keeps working **without internet**.
- **One shared LDR** (GPIO34) with hysteresis: night at `ADC ≥ 2300`, day at `ADC ≤ 2000`.
- **Two PIR sensors** (GPIO27 Zone A, GPIO26 Zone B) with a **10 s hold** started on the PIR falling edge at night (effective active window ≈ 12 s).
- **Two PWM channels** (GPIO25 Zone A, GPIO33 Zone B) through 220 Ω resistors.
- **60 s replay** run 10× faster: 10 s day (`ADC 1001`) + 50 s night (`DEMO_NIGHT_ADC = 3431`), three PIR triggers, **120 lamp-seconds** per strategy.

| Condition | Conventional A/B | Local Adaptive A/B | Inter-Zone Coordination A/B |
|---|---|---|---|
| Day | 0 % / 0 % | 0 % / 0 % | 0 % / 0 % |
| Night, quiet | 100 % / 100 % | 30 % / 30 % | 30 % / 30 % |
| Night, one zone active | 100 % / 100 % | 100 % / 30 % | 100 % / **60 %** |
| Night, both zones active | 100 % / 100 % | 100 % / 100 % | 100 % / 100 % |

```mermaid
flowchart LR
  LDR[LDR GPIO34] --> E[ESP32<br/>hysteresis · 3 modes · 10 s hold]
  PA[PIR A GPIO27] --> E
  PB[PIR B GPIO26] --> E
  E --> LA[PWM A GPIO25 → LED 220 Ω]
  E --> LB[PWM B GPIO33 → LED 220 Ω]
  E --> H[HTTP /api/status<br/>local dashboard]
```

## Results (simulation-model estimates)

| Strategy | Energy | Saving vs Conventional | Note |
|---|---:|---:|---|
| Conventional | 1.111111 Wh | 0.00 % | 100 % all night |
| Local Adaptive | 0.648889 Wh | **41.60 %** | 30 % when quiet |
| Inter-Zone Coordination | 0.734444 Wh | **33.90 %** | passive zone raised 30 % → 60 % |

The 100 %-brightness runtime is **identical for Local Adaptive and Inter-Zone Coordination — 36 lamp-seconds each, versus 100 lamp-seconds for Conventional**. Both strategies switch to 100 % on exactly the same motion frames, so the entire **+0.085556 Wh (+13.18 %)** gap of Coordination is attributable to **28 lamp-seconds** of passive-zone output raised from **14 W (30 %) to 25 W (60 %)**.

The theoretical saving bound is **0–65 %**, depending on traffic density along the corridor.

## Repository layout

```
.
├─ README.md
├─ LICENSE                          # MIT (2026)
├─ .gitignore
├─ SmartStreetLighting15/           # sketch folder, ready for Arduino IDE & Wokwi
│  ├─ SmartStreetLighting15.ino     # 3 modes, 60 s replay, HTTP server
│  ├─ diagram.json                  # Wokwi netlist (pinout)
│  ├─ wokwi.toml                    # build/ paths relative to this folder
│  ├─ log-pengujian.csv             # 14 replay LOG rows (night ADC 3431)
│  └─ perbandingan-energi.csv       # duration + Wh + saving per strategy
└─ docs/
   ├─ Laporan_Proyek_Simulasi_IoT_Kelompok_15_Archive.pdf
   ├─ Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pdf
   ├─ Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pptx
   ├─ CATATAN-ARSIP.md              # ADC reconciliation + archive links
   └─ figures/                      # 8 report figures (PNG)
```

## Running the simulation

**Wokwi Web** — open the [public project](https://wokwi.com/projects/483107727649101825), click *Start Simulation*, then open the *Serial Monitor*.

**Wokwi for VS Code** — open the `SmartStreetLighting15/` folder (it holds `wokwi.toml` and `SmartStreetLighting15.ino`), run `Wokwi: Start Simulator`, then open the dashboard at `http://localhost:8180`. On Wokwi Web, the dashboard is reached through the *Private IoT Gateway* at `http://localhost:9080`. `wokwi.toml` points to `build/SmartStreetLighting15.ino.bin` and `.elf`, which are produced by compiling the sketch and are not committed (`build/` is ignored).

Serial Monitor commands:

| Input | Action |
|---|---|
| `1` / `2` / `3` | Switch display mode: Conventional / Local Adaptive / Coordination |
| `D` | Run the 60 s replay (10×) and print `LOG` + `ENERGY` for all three modes |

Manual test: drag the LDR *Illumination* slider from 500 to 10 lux, then trigger PIR A or B.

The sketch uses `analogWrite()` only — no core-specific LEDC calls — so it builds against both **ESP32 Arduino Core 2.x and 3.x**. Duty values 0–255 map to the 0 / 30 / 60 / 100 % levels.

## Limitations

- Luminaire power is still a **model assumption** (0/14/25/40 W); no measured driver curve yet.
- One shared LDR for both zones; coordination is still **symmetric** (no knowledge of the user's direction of travel).
- The local dashboard has **no authentication** and is reachable only from the same network.
- Abnormal-condition tests (false trigger, fail-safe, surge) have not been executed.

## Realization roadmap

| Stage | Focus |
|---|---|
| Lab scale (BOM est. IDR 1,458,600) | 40 W luminaire + isolated *dimmable driver* (0–10 V/DALI), real power measurement (`INA219`/`PZEM-004T`), calibration, fail-safe testing |
| Production scale | Directional *look-ahead* (radar/sensor sequencing), LoRaWAN/NB-IoT + **Central Management System (CMS)**, IP65/66 & surge protection (IEC 61000-4-5), watchdog, TLS, secure boot, signed OTA |

## Documents & links

The full report and the presentation slides are written in **Indonesian**; this README is the English summary.

| Document | Link |
|---|---|
| Archive report (45 pages, Indonesian) | [`docs/Laporan_Proyek_Simulasi_IoT_Kelompok_15_Archive.pdf`](docs/Laporan_Proyek_Simulasi_IoT_Kelompok_15_Archive.pdf) |
| Presentation slides (PDF, Indonesian) | [`docs/Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pdf`](docs/Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pdf) |
| Presentation slides (PPTX, Indonesian) | [`docs/Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pptx`](docs/Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pptx) |
| Presentation video (YouTube, Public) | <https://youtu.be/1ofKviHtED0> |
| Submission video (Google Drive) | [drive.google.com/file/d/1QnOCjU2pNIm69lKCq8nTdXv614U4-MYX](https://drive.google.com/file/d/1QnOCjU2pNIm69lKCq8nTdXv614U4-MYX/view?usp=sharing) |
| Wokwi simulation | <https://wokwi.com/projects/483107727649101825> |
| Archive notes | [`docs/CATATAN-ARSIP.md`](docs/CATATAN-ARSIP.md) |

## License

Academic project by Group 15, Applied Bachelor of Internet Engineering Technology, DTEDI, Vocational College, Universitas Gadjah Mada (2026). Code and documentation are released under the [MIT License](LICENSE) for portfolio and learning use; attribution is appreciated.
