# ECNG 3006 - Lab 3: Embedded System: Signal and System Integrity

**Target Platform:** Arduino MKR Zero (`ATSAMD21G18A`, ARM Cortex-M0+)  
**Programming Interface:** CMSIS / Register-level (`<sam.h>`)

## Selected Approaches
- **Questions 1–4 (Peripheral & Power Budget):**
  - [ ] Absolute Timing Reference (RTC)
  - [x] **Analog to Digital Converter (ADC)** — Internal 12-bit SAR `ADC` peripheral on `ATSAMD21G18A` (`GCLK0 = 48 MHz`, `DIV64` -> `750 kHz` ADC clock, NVM factory calibration fuses, `INTVCC1` + `GAIN_DIV2`)
  - [ ] Non-Volatile Storage (NVM / Flash / SD)
- **Question 5 (Cheddar Real-Time Scheduling):**
  - [ ] Rate-Monotonic Scheduling (RMS)
  - [x] **Deadline-Monotonic Scheduling (DM)** — Preemptive single-processor Cheddar model (`DEADLINE_MONOTONIC_PROTOCOL`)
  - [ ] Least Laxity First Scheduling (LLF)

## Project Structure
- [platformio.ini](platformio.ini) — PlatformIO configuration (`atmelsam`, `board = mkrzero`, `framework = arduino`, `upload_protocol = sam-ba`).
- [include/adc_driver.h](include/adc_driver.h) — C header prototyping the 6 ADC routines (`init_adc`, `start_adc`, `stop_adc`, `is_done_adc`, `singlewrite_adc`, `singleread_adc`).
- [src/adc_driver.c](src/adc_driver.c) — Register-level `<sam.h>` C implementation for the `ATSAMD21G18A` 12-bit `ADC`.
- [include/adc_unit_test.h](include/adc_unit_test.h) / [src/adc_unit_test.c](src/adc_unit_test.c) — Pure C unit test and 48 MHz `TC4` execution-time benchmark (`100` samples per routine).
- [src/main.c](src/main.c) — Pure `<sam.h>` C runner executing the timing benchmark and continuous ADC read/write unit tests while toggling `PB08` on pass.
- [bin/firmware.bin](bin/firmware.bin) — Compiled ADC application binary (`13,040` bytes).
- [evidence/ECNG_3006_LAB_3_Q_2.mp4](evidence/ECNG_3006_LAB_3_Q_2.mp4) — Question 2 build, upload, and hardware execution capture video.
- [docs/ECNG_3006_Lab_3_ADC_Q1_Q3.md](docs/ECNG_3006_Lab_3_ADC_Q1_Q3.md) — Written responses and execution-time analysis for Questions 1–3.
- [power_budget/ECNG_3006_Lab_3_Q4_Power_Budget_ADC.xlsx](power_budget/ECNG_3006_Lab_3_Q4_Power_Budget_ADC.xlsx) — Question 4 battery power budget spreadsheet for the ADC configuration (Off 50% / StandBy 30% / On 20%).
- [cheddar/lab3_q5_dm.xmlv3](cheddar/lab3_q5_dm.xmlv3) — Question 5 Cheddar model configured with `DEADLINE_MONOTONIC_PROTOCOL`.

## Build & Upload (PlatformIO)
- Build: `pio run` (outputs `.pio/build/mkrzero/firmware.bin`)
- Upload via bootloader: `pio run -t upload`
- Serial Monitor: `pio device monitor` (`115200` baud)
