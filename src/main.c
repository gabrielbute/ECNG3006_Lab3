/**
 * @file main.c
 * @brief PlatformIO Arduino MKR Zero pure-C runner for ADC unit test and timing benchmark.
 *
 * Author: Gabriel Bute
 * Student ID: 816028830
 * Course: ECNG 3006 - Lab 3
 */

#include <sam.h>
#include "adc_driver.h"
#include "adc_unit_test.h"

static volatile uint16_t last_scaled_iovcc = 0U;
static volatile uint16_t last_bandgap = 0U;
static volatile bool last_passed = false;
static adc_benchmark_report_t adc_q3_report;

static void delay_cycles(uint32_t count) {
  for (volatile uint32_t i = 0UL; i < count; i++) {
    __NOP();
  }
}

void setup(void) {
  PM->APBBMASK.reg |= PM_APBBMASK_PORT;
  PORT->Group[1].DIRSET.reg = PORT_PB08;
  PORT->Group[1].OUTCLR.reg = PORT_PB08;

  if (!init_adc()) {
    while (1) {
      PORT->Group[1].OUTTGL.reg = PORT_PB08;
      delay_cycles(400000UL);
    }
  }

  if (!adc_run_timing_benchmark(&adc_q3_report)) {
    PORT->Group[1].OUTSET.reg = PORT_PB08;
  }
}

void loop(void) {
  adc_test_result_t res;
  bool passed = adc_unit_test_step(&res);

  last_scaled_iovcc = res.sample_scaled_iovcc;
  last_bandgap = res.sample_bandgap;
  last_passed = passed;

  if (passed && adc_q3_report.valid) {
    PORT->Group[1].OUTTGL.reg = PORT_PB08;
  } else {
    PORT->Group[1].OUTSET.reg = PORT_PB08;
  }

  delay_cycles(2000000UL);
}
