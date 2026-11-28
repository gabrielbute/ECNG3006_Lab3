/**
 * @file adc_unit_test.c
 * @brief Pure C unit test and TC4 48 MHz execution-time instrumentation for SAMD21G18A ADC.
 *
 * Author: Gabriel Bute
 * Student ID: 816028830
 * Course: ECNG 3006 - Lab 3
 */

#include "adc_unit_test.h"
#include "adc_driver.h"

#define ADC_TC_SYNC_TIMEOUT_CYCLES  (1000000UL)
#define ADC_TC_COUNT_REG_OFFSET     (0x10U)

static const uint8_t kAdcTestChannels[ADC_CHANNEL_PATTERN_COUNT] = {
  ADC_INPUTCTRL_MUXPOS_SCALEDIOVCC_Val,
  ADC_INPUTCTRL_MUXPOS_BANDGAP_Val,
  ADC_INPUTCTRL_MUXPOS_SCALEDCOREVCC_Val,
  ADC_INPUTCTRL_MUXPOS_PIN0_Val
};

static bool wait_tc4_sync(void) {
  uint32_t timeout = ADC_TC_SYNC_TIMEOUT_CYCLES;
  while (TC4->COUNT32.STATUS.bit.SYNCBUSY != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }
  return true;
}

static bool init_tc4_timer_48mhz(void) {
  uint32_t timeout = ADC_TC_SYNC_TIMEOUT_CYCLES;

  PM->APBCMASK.reg |= PM_APBCMASK_TC4 | PM_APBCMASK_TC5;

  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_CLKEN |
                      GCLK_CLKCTRL_GEN_GCLK0 |
                      GCLK_CLKCTRL_ID_TC4_TC5;
  while (GCLK->STATUS.bit.SYNCBUSY != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }

  TC4->COUNT32.CTRLA.reg = TC_CTRLA_SWRST;
  if (!wait_tc4_sync()) {
    return false;
  }
  timeout = ADC_TC_SYNC_TIMEOUT_CYCLES;
  while (TC4->COUNT32.CTRLA.bit.SWRST != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }

  TC4->COUNT32.CTRLA.reg = TC_CTRLA_MODE_COUNT32 | TC_CTRLA_PRESCALER_DIV1;
  if (!wait_tc4_sync()) {
    return false;
  }

  TC4->COUNT32.COUNT.reg = 0UL;
  if (!wait_tc4_sync()) {
    return false;
  }

  TC4->COUNT32.CTRLA.bit.ENABLE = 1U;
  if (!wait_tc4_sync()) {
    return false;
  }

  TC4->COUNT32.READREQ.reg = TC_READREQ_RCONT | TC_READREQ_ADDR(ADC_TC_COUNT_REG_OFFSET);
  return wait_tc4_sync();
}

static void stats_init(adc_timing_stats_t *stats) {
  stats->sample_count = 0UL;
  stats->min_ticks = 0xFFFFFFFFUL;
  stats->max_ticks = 0UL;
  stats->total_ticks = 0ULL;
  stats->avg_ticks = 0UL;
}

static void stats_record(adc_timing_stats_t *stats, uint32_t ticks) {
  stats->sample_count++;
  if (ticks < stats->min_ticks) {
    stats->min_ticks = ticks;
  }
  if (ticks > stats->max_ticks) {
    stats->max_ticks = ticks;
  }
  stats->total_ticks += (uint64_t)ticks;
}

static void stats_finalize(adc_timing_stats_t *stats) {
  if (stats->sample_count > 0UL) {
    stats->avg_ticks = (uint32_t)(stats->total_ticks / (uint64_t)stats->sample_count);
  } else {
    stats->min_ticks = 0UL;
  }
}

bool adc_unit_test_step(adc_test_result_t *result) {
  uint8_t ch_iovcc = ADC_INPUTCTRL_MUXPOS_SCALEDIOVCC_Val;
  uint8_t ch_bg = ADC_INPUTCTRL_MUXPOS_BANDGAP_Val;
  uint8_t readback = 0U;
  uint16_t v_iovcc = 0U;
  uint16_t v_bg = 0U;
  bool ok = true;

  if (result == 0) {
    return false;
  }

  /* 1. Write SCALEDIOVCC channel (VDDANA/4 ~ 0.825V -> ~1024 counts), discard 1st conversion. */
  ok = singlewrite_adc(ch_iovcc);
  readback = (uint8_t)ADC->INPUTCTRL.bit.MUXPOS;
  (void)singleread_adc();
  v_iovcc = singleread_adc();

  /* 2. Write BANDGAP channel (1.1V -> ~1365 counts), discard 1st conversion. */
  ok = ok && singlewrite_adc(ch_bg);
  (void)singleread_adc();
  v_bg = singleread_adc();

  result->written_channel = ch_iovcc;
  result->readback_channel = readback;
  result->sample_scaled_iovcc = v_iovcc;
  result->sample_bandgap = v_bg;
  result->write_ok = ok && (readback == ch_iovcc);
  result->passed = result->write_ok &&
                   (v_iovcc > 600U) && (v_iovcc < 1500U) &&
                   (v_bg > 900U) && (v_bg < 1800U);

  return result->passed;
}

bool adc_run_timing_benchmark(adc_benchmark_report_t *report) {
  uint32_t t0 = 0UL;
  uint32_t t1 = 0UL;
  uint32_t overhead = 0UL;

  if (report == 0) {
    return false;
  }

  report->valid = false;
  stats_init(&report->write_overall);
  for (uint32_t c = 0U; c < ADC_CHANNEL_PATTERN_COUNT; c++) {
    stats_init(&report->write_by_channel[c]);
  }
  stats_init(&report->read_overall);
  stats_init(&report->read_scaled_iovcc);
  stats_init(&report->read_bandgap);

  if (!init_tc4_timer_48mhz()) {
    return false;
  }

  (void)TC4->COUNT32.COUNT.reg;
  t0 = TC4->COUNT32.COUNT.reg;
  t1 = TC4->COUNT32.COUNT.reg;
  overhead = (t1 - t0);
  report->timer_overhead_ticks = overhead;

  /* Ensure ADC is enabled and warm before benchmarking conversions. */
  if (!start_adc()) {
    return false;
  }
  (void)singleread_adc();

  /* 1. Benchmark singlewrite_adc() across 100 samples (25 per channel pattern). */
  for (uint32_t i = 0U; i < ADC_BENCHMARK_SAMPLES_PER_ROUTINE; i++) {
    uint32_t idx = i % ADC_CHANNEL_PATTERN_COUNT;
    uint8_t ch = kAdcTestChannels[idx];
    uint32_t ts = TC4->COUNT32.COUNT.reg;
    bool ok = singlewrite_adc(ch);
    uint32_t te = TC4->COUNT32.COUNT.reg;
    uint32_t elapsed = (te - ts);
    elapsed = (elapsed > overhead) ? (elapsed - overhead) : 0UL;

    if (!ok) {
      return false;
    }
    stats_record(&report->write_overall, elapsed);
    stats_record(&report->write_by_channel[idx], elapsed);
  }

  /* 2. Benchmark singleread_adc(): 50 on SCALEDIOVCC + 50 on BANDGAP. */
  if (!singlewrite_adc(ADC_INPUTCTRL_MUXPOS_SCALEDIOVCC_Val)) {
    return false;
  }
  for (uint32_t i = 0U; i < (ADC_BENCHMARK_SAMPLES_PER_ROUTINE / 2U); i++) {
    uint32_t ts = TC4->COUNT32.COUNT.reg;
    volatile uint16_t val = singleread_adc();
    uint32_t te = TC4->COUNT32.COUNT.reg;
    uint32_t elapsed = (te - ts);
    elapsed = (elapsed > overhead) ? (elapsed - overhead) : 0UL;
    (void)val;

    stats_record(&report->read_overall, elapsed);
    stats_record(&report->read_scaled_iovcc, elapsed);
  }

  if (!singlewrite_adc(ADC_INPUTCTRL_MUXPOS_BANDGAP_Val)) {
    return false;
  }
  for (uint32_t i = 0U; i < (ADC_BENCHMARK_SAMPLES_PER_ROUTINE / 2U); i++) {
    uint32_t ts = TC4->COUNT32.COUNT.reg;
    volatile uint16_t val = singleread_adc();
    uint32_t te = TC4->COUNT32.COUNT.reg;
    uint32_t elapsed = (te - ts);
    elapsed = (elapsed > overhead) ? (elapsed - overhead) : 0UL;
    (void)val;

    stats_record(&report->read_overall, elapsed);
    stats_record(&report->read_bandgap, elapsed);
  }

  stats_finalize(&report->write_overall);
  for (uint32_t c = 0U; c < ADC_CHANNEL_PATTERN_COUNT; c++) {
    stats_finalize(&report->write_by_channel[c]);
  }
  stats_finalize(&report->read_overall);
  stats_finalize(&report->read_scaled_iovcc);
  stats_finalize(&report->read_bandgap);

  report->valid = true;
  return true;
}
