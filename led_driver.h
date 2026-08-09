/**
 * @file led_driver.h
 * @brief Constant Current LED Driver for LP-MSPM0H3216
 * 
 * This module provides a constant current LED driver implementation
 * using PWM and ADC feedback for closed-loop current regulation.
 */

#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Configuration Definitions
 *============================================================================*/

/* LED Driver Configuration */
#define LED_DRIVER_PWM_FREQ_HZ      20000u      /* PWM frequency: 20 kHz */
#define LED_DRIVER_ADC_SAMPLE_RATE  100000u     /* ADC sample rate: 100 kHz */
#define LED_DRIVER_CONTROL_LOOP_HZ  10000u      /* Control loop frequency: 10 kHz */

/* Current Settings (in mA) */
#define LED_DRIVER_MIN_CURRENT_MA   1u          /* Minimum LED current */
#define LED_DRIVER_MAX_CURRENT_MA   500u        /* Maximum LED current */
#define LED_DRIVER_DEFAULT_CURRENT_MA 100u      /* Default LED current */

/* Current Sense Resistor (in milliohms) */
#define LED_DRIVER_SENSE_RESISTOR_MOHM  100u    /* 0.1 ohm sense resistor */

/* ADC Reference Voltage (in mV) */
#define LED_DRIVER_ADC_REF_MV       3000u       /* 3.0V reference */

/* ADC Resolution */
#define LED_DRIVER_ADC_RESOLUTION   14u         /* 14-bit ADC */

/* PWM Timer Configuration */
#define LED_DRIVER_PWM_TIMER        GPTIMER_A0
#define LED_DRIVER_PWM_CHANNEL      0

/* ADC Configuration */
#define LED_DRIVER_ADC_INSTANCE     ADC0
#define LED_DRIVER_ADC_CHANNEL      ADC_POS_INPUT0

/* GPIO Pin Definitions */
#define LED_DRIVER_PWM_PORT         GPIO_PORT_A
#define LED_DRIVER_PWM_PIN          4u          /* PA4 - Timer PWM output */
#define LED_DRIVER_SENSE_PORT       GPIO_PORT_A
#define LED_DRIVER_SENSE_PIN        1u          /* PA1 - ADC input for current sense */

/*==============================================================================
 * Type Definitions
 *============================================================================*/

/**
 * @brief LED Driver Status Codes
 */
typedef enum {
    LED_DRIVER_OK = 0,
    LED_DRIVER_ERROR_INIT,
    LED_DRIVER_ERROR_CONFIG,
    LED_DRIVER_ERROR_OVERCURRENT,
    LED_DRIVER_ERROR_UNDERCURRENT,
    LED_DRIVER_ERROR_OPEN_LED,
    LED_DRIVER_ERROR_SHORT_CIRCUIT,
    LED_DRIVER_ERROR_ADC,
    LED_DRIVER_ERROR_PWM,
    LED_DRIVER_NOT_INITIALIZED
} led_driver_status_t;

/**
 * @brief LED Driver State Structure
 */
typedef struct {
    uint32_t target_current_ma;           /* Target current in mA */
    uint32_t measured_current_ma;         /* Measured current in mA */
    uint32_t pwm_duty_cycle;              /* Current PWM duty cycle (0-10000) */
    bool enabled;                         /* Driver enabled flag */
    bool fault_detected;                  /* Fault detection flag */
    led_driver_status_t last_error;       /* Last error code */
    uint32_t fault_count;                 /* Fault counter */
} led_driver_state_t;

/**
 * @brief LED Driver Configuration Structure
 */
typedef struct {
    uint32_t target_current_ma;           /* Initial target current */
    uint32_t max_current_ma;              /* Maximum allowed current */
    uint32_t min_current_ma;              /* Minimum allowed current */
    uint32_t sense_resistor_mohm;         /* Current sense resistor value */
    uint32_t pwm_frequency_hz;            /* PWM switching frequency */
    uint32_t control_loop_hz;             /* Control loop update rate */
    bool soft_start_enabled;              /* Enable soft-start feature */
    uint32_t soft_start_time_ms;          /* Soft-start duration */
    bool open_led_detection;              /* Enable open LED detection */
    bool short_circuit_detection;         /* Enable short circuit detection */
} led_driver_config_t;

/*==============================================================================
 * Function Prototypes
 *============================================================================*/

/**
 * @brief Initialize the LED driver hardware and software
 * @param config Pointer to configuration structure
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_Init(const led_driver_config_t *config);

/**
 * @brief Deinitialize the LED driver
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_DeInit(void);

/**
 * @brief Enable the LED driver output
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_Enable(void);

/**
 * @brief Disable the LED driver output
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_Disable(void);

/**
 * @brief Set the target LED current
 * @param current_ma Target current in mA
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_SetCurrent(uint32_t current_ma);

/**
 * @brief Get the current LED current setting
 * @param current_ma Pointer to store current value
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_GetCurrent(uint32_t *current_ma);

/**
 * @brief Get the measured LED current
 * @param current_ma Pointer to store measured current value
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_GetMeasuredCurrent(uint32_t *current_ma);

/**
 * @brief Get the driver state
 * @param state Pointer to state structure
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_GetState(led_driver_state_t *state);

/**
 * @brief Clear any fault conditions
 * @return LED_DRIVER_OK on success, error code otherwise
 */
led_driver_status_t LED_Driver_ClearFault(void);

/**
 * @brief Main control loop function - call periodically
 * @note Should be called at LED_DRIVER_CONTROL_LOOP_HZ rate
 */
void LED_Driver_ControlLoop(void);

/**
 * @brief ADC conversion complete callback
 * @note Called from interrupt context
 */
void LED_Driver_ADC_Callback(void);

/**
 * @brief Get string representation of error code
 * @param error Error code
 * @return Pointer to error string
 */
const char* LED_Driver_GetErrorString(led_driver_status_t error);

#ifdef __cplusplus
}
#endif

#endif /* LED_DRIVER_H */
