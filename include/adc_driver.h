/**
 * @file adc_driver.h
 * @brief Register-level ADC driver for Arduino MKR Zero (ATSAMD21G18A) using <sam.h>.
 *
 * Author: Gabriel Bute
 * Student ID: 816028830
 * Course: ECNG 3006 - Lab 3
 */

#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

#include <sam.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes PM APBC clock, GCLK0, NVM factory calibration fuses,
 *        and configures the SAMD21 12-bit ADC peripheral without assuming defaults.
 *
 * @return true if initialization succeeded, false on synchronization timeout.
 */
bool init_adc(void);

/**
 * @brief Enables the ADC and triggers a single asynchronous conversion.
 *
 * @return true if conversion started successfully, false on timeout.
 */
bool start_adc(void);

/**
 * @brief Disables the ADC peripheral and clears pending result flags.
 *
 * @return true if the ADC stopped and synchronized, false on timeout.
 */
bool stop_adc(void);

/**
 * @brief Checks whether an asynchronous ADC conversion has completed.
 *
 * @return true if RESRDY is set, false otherwise.
 */
bool is_done_adc(void);

/**
 * @brief Writes the positive input MUX channel to ADC->INPUTCTRL.
 *
 * @param mux_channel SAMD21 MUXPOS channel value (e.g. ADC_INPUTCTRL_MUXPOS_SCALEDIOVCC_Val).
 * @return true if INPUTCTRL synchronized successfully, false on timeout.
 */
bool singlewrite_adc(uint8_t mux_channel);

/**
 * @brief Triggers a single conversion and returns the 12-bit ADC result.
 *
 * @return 12-bit unsigned conversion result (0..4095), or 0 on timeout.
 */
uint16_t singleread_adc(void);

#ifdef __cplusplus
}
#endif

#endif /* ADC_DRIVER_H */
