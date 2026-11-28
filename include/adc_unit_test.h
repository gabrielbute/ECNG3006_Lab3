/**
 * @file adc_unit_test.h
 * @brief Unit test and timing instrumentation interface for the SAMD21G18A ADC driver.
 *
 * Author: Gabriel Bute
 * Student ID: 816028830
 * Course: ECNG 3006 - Lab 3
 */

#ifndef ADC_UNIT_TEST_H
#define ADC_UNIT_TEST_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ADC_BENCHMARK_SAMPLES_PER_ROUTINE  (100U)
#define ADC_CHANNEL_PATTERN_COUNT          (4U)

typedef struct {
  uint8_t written_channel;
  uint8_t readback_channel;
  uint16_t sample_scaled_iovcc;
  uint16_t sample_bandgap;
  bool write_ok;
  bool passed;
} adc_test_result_t;

typedef struct {
  uint32_t sample_count;
  uint32_t min_ticks;
  uint32_t max_ticks;
  uint64_t total_ticks;
  uint32_t avg_ticks;
} adc_timing_stats_t;

typedef struct {
  uint32_t timer_overhead_ticks;
  adc_timing_stats_t write_overall;
  adc_timing_stats_t write_by_channel[ADC_CHANNEL_PATTERN_COUNT];
  adc_timing_stats_t read_overall;
  adc_timing_stats_t read_scaled_iovcc;
  adc_timing_stats_t read_bandgap;
  bool valid;
} adc_benchmark_report_t;

/**
 * @brief Executes one read/write unit-test cycle against the ADC peripheral.
 *
 * Writes MUXPOS channels (SCALEDIOVCC and BANDGAP), verifies register write
 * readback, triggers conversions, and checks that 12-bit readings fall within
 * valid hardware bounds.
 *
 * @param result Pointer to output struct populated with test telemetry.
 * @return true if the test cycle passed, false otherwise.
 */
bool adc_unit_test_step(adc_test_result_t *result);

/**
 * @brief Benchmarks singlewrite_adc() and singleread_adc() over 100 samples each
 *        using TC4/TC5 in 32-bit mode at 48 MHz.
 *
 * @param report Output benchmark report with min/max/avg CPU ticks (at 48 MHz).
 * @return true if benchmarking completed successfully, false otherwise.
 */
bool adc_run_timing_benchmark(adc_benchmark_report_t *report);

#ifdef __cplusplus
}
#endif

#endif /* ADC_UNIT_TEST_H */
