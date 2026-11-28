/**
 * @file adc_driver.c
 * @brief Register-level ADC driver implementation using CMSIS <sam.h> for SAMD21G18A.
 *
 * Author: Gabriel Bute
 * Student ID: 816028830
 * Course: ECNG 3006 - Lab 3
 */

#include "adc_driver.h"

#define ADC_SYNC_TIMEOUT_CYCLES  (1000000UL)

static bool wait_gclk_sync(void) {
  uint32_t timeout = ADC_SYNC_TIMEOUT_CYCLES;
  while (GCLK->STATUS.bit.SYNCBUSY != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }
  return true;
}

static bool wait_adc_sync(void) {
  uint32_t timeout = ADC_SYNC_TIMEOUT_CYCLES;
  while (ADC->STATUS.bit.SYNCBUSY != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }
  return true;
}

bool init_adc(void) {
  uint32_t timeout = ADC_SYNC_TIMEOUT_CYCLES;
  uint32_t bias = 0UL;
  uint32_t linearity = 0UL;

  /* 1. Enable APBC bus clock and route GCLK0 (48 MHz) to ADC peripheral. */
  PM->APBCMASK.reg |= PM_APBCMASK_ADC;

  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_CLKEN |
                      GCLK_CLKCTRL_GEN_GCLK0 |
                      GCLK_CLKCTRL_ID_ADC;
  if (!wait_gclk_sync()) {
    return false;
  }

  /* 2. Disable and software-reset the ADC (never assume defaults are active). */
  ADC->CTRLA.reg = ADC_CTRLA_SWRST;
  while (ADC->CTRLA.bit.SWRST != 0U) {
    if (--timeout == 0U) {
      return false;
    }
  }
  if (!wait_adc_sync()) {
    return false;
  }

  /* 3. Load factory calibration constants from NVM Software Calibration Area. */
  bias = (*((uint32_t *)ADC_FUSES_BIASCAL_ADDR) & ADC_FUSES_BIASCAL_Msk) >>
         ADC_FUSES_BIASCAL_Pos;
  linearity = (*((uint32_t *)ADC_FUSES_LINEARITY_0_ADDR) & ADC_FUSES_LINEARITY_0_Msk) >>
              ADC_FUSES_LINEARITY_0_Pos;
  linearity |= ((*((uint32_t *)ADC_FUSES_LINEARITY_1_ADDR) & ADC_FUSES_LINEARITY_1_Msk) >>
                ADC_FUSES_LINEARITY_1_Pos) << 5;
  ADC->CALIB.reg = ADC_CALIB_BIAS_CAL(bias) | ADC_CALIB_LINEARITY_CAL(linearity);

  /* 4. Configure 12-bit resolution, DIV64 prescaler (48 MHz / 64 = 750 kHz ADC clock). */
  ADC->CTRLB.reg = ADC_CTRLB_PRESCALER_DIV64 | ADC_CTRLB_RESSEL_12BIT;
  if (!wait_adc_sync()) {
    return false;
  }

  /* 5. Reference: VDDANA / 2 (INTVCC1), paired with GAIN_DIV2 -> 0..VDDANA (3.3 V) range. */
  ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1;
  if (!wait_adc_sync()) {
    return false;
  }

  /* 6. Explicitly configure averaging (1 sample) and sample length (SAMPLEN = 5). */
  ADC->AVGCTRL.reg = ADC_AVGCTRL_SAMPLENUM_1;
  ADC->SAMPCTRL.reg = ADC_SAMPCTRL_SAMPLEN(5U);

  /* 7. Default single-ended input on internal SCALEDIOVCC (VDDANA / 4). */
  ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXNEG_GND |
                       ADC_INPUTCTRL_GAIN_DIV2 |
                       ADC_INPUTCTRL_MUXPOS_SCALEDIOVCC;
  if (!wait_adc_sync()) {
    return false;
  }

  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY | ADC_INTFLAG_OVERRUN | ADC_INTFLAG_WINMON;
  return true;
}

bool start_adc(void) {
  if (!wait_adc_sync()) {
    return false;
  }
  if (ADC->CTRLA.bit.ENABLE == 0U) {
    ADC->CTRLA.bit.ENABLE = 1U;
    if (!wait_adc_sync()) {
      return false;
    }
  }
  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
  ADC->SWTRIG.bit.START = 1U;
  return wait_adc_sync();
}

bool stop_adc(void) {
  if (!wait_adc_sync()) {
    return false;
  }
  ADC->CTRLA.bit.ENABLE = 0U;
  if (!wait_adc_sync()) {
    return false;
  }
  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY | ADC_INTFLAG_OVERRUN;
  return true;
}

bool is_done_adc(void) {
  return (ADC->INTFLAG.bit.RESRDY != 0U);
}

bool singlewrite_adc(uint8_t mux_channel) {
  if (!wait_adc_sync()) {
    return false;
  }
  ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXNEG_GND |
                       ADC_INPUTCTRL_GAIN_DIV2 |
                       ADC_INPUTCTRL_MUXPOS(mux_channel);
  return wait_adc_sync();
}

uint16_t singleread_adc(void) {
  uint32_t timeout = ADC_SYNC_TIMEOUT_CYCLES;
  uint16_t result = 0U;

  if (!start_adc()) {
    return 0U;
  }

  while (!is_done_adc()) {
    if (--timeout == 0U) {
      return 0U;
    }
  }

  if (!wait_adc_sync()) {
    return 0U;
  }
  result = (uint16_t)ADC->RESULT.reg;
  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
  return result;
}
