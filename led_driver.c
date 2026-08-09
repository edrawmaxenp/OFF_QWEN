/**
 * @file led_driver.c
 * @brief Constant Current LED Driver Implementation for LP-MSPM0H3216
 * 
 * This module implements a closed-loop constant current LED driver using:
 * - PWM for LED power control
 * - ADC for current sensing feedback
 * - PI controller for current regulation
 * - Fault detection and protection
 */

#include "led_driver.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* TI DriverLib includes for LP-MSPM0H3216 */
#include "ti/driverlib/mcu/driverlib.h"

/*==============================================================================
 * Private Definitions
 *============================================================================*/

/* PWM Timer Period (calculated based on clock and frequency) */
#define PWM_TIMER_PERIOD        (SYSTEM_CPU_FREQUENCY_HZ / LED_DRIVER_PWM_FREQ_HZ)

/* ADC Maximum Value (14-bit resolution) */
#define ADC_MAX_VALUE           ((1UL << LED_DRIVER_ADC_RESOLUTION) - 1)

/* Duty Cycle Scaling Factor */
#define DUTY_CYCLE_SCALE        10000u

/* Control Loop Parameters */
#define PI_CONTROLLER_KP        50u         /* Proportional gain */
#define PI_CONTROLLER_KI        10u         /* Integral gain */
#define INTEGRAL_WINDUP_LIMIT   5000u       /* Anti-windup limit */

/* Fault Detection Thresholds */
#define OPEN_LED_THRESHOLD_MA   5u          /* Below this = open LED */
#define SHORT_CIRCUIT_THRESHOLD_MA  550u    /* Above this = short circuit */

/*==============================================================================
 * Private Type Definitions
 *============================================================================*/

typedef struct {
    int32_t error_sum;          /* Integral term accumulator */
    int32_t last_error;         /* Previous error for derivative (if needed) */
} pi_controller_t;

/*==============================================================================
 * Private Variables
 *============================================================================*/

static bool g_initialized = false;
static led_driver_state_t g_driver_state;
static led_driver_config_t g_driver_config;
static pi_controller_t g_pi_controller;

/* ADC conversion buffer */
static uint32_t g_adc_current_reading = 0;
static volatile bool g_adc_conversion_complete = false;

/*==============================================================================
 * Private Function Prototypes
 *============================================================================*/

static led_driver_status_t init_pwm_timer(void);
static led_driver_status_t init_adc(void);
static led_driver_status_t init_gpio(void);
static void update_pwm_duty_cycle(uint32_t duty_cycle);
static uint32_t adc_to_current_ma(uint32_t adc_value);
static uint32_t current_ma_to_duty_cycle(uint32_t current_ma);
static void pi_controller_reset(pi_controller_t *controller);
static uint32_t pi_controller_update(pi_controller_t *controller, 
                                      int32_t target, 
                                      int32_t measured);
static void check_fault_conditions(void);

/*==============================================================================
 * Public Function Implementations
 *============================================================================*/

/**
 * @brief Initialize the LED driver hardware and software
 */
led_driver_status_t LED_Driver_Init(const led_driver_config_t *config)
{
    led_driver_status_t status;
    
    if (config == NULL) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    /* Validate configuration parameters */
    if ((config->target_current_ma < config->min_current_ma) ||
        (config->target_current_ma > config->max_current_ma) ||
        (config->max_current_ma > LED_DRIVER_MAX_CURRENT_MA) ||
        (config->sense_resistor_mohm == 0)) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    /* Store configuration */
    memcpy(&g_driver_config, config, sizeof(led_driver_config_t));
    
    /* Initialize driver state */
    memset(&g_driver_state, 0, sizeof(led_driver_state_t));
    g_driver_state.target_current_ma = config->target_current_ma;
    g_driver_state.enabled = false;
    g_driver_state.fault_detected = false;
    
    /* Reset PI controller */
    pi_controller_reset(&g_pi_controller);
    
    /* Initialize GPIO pins */
    status = init_gpio();
    if (status != LED_DRIVER_OK) {
        return LED_DRIVER_ERROR_INIT;
    }
    
    /* Initialize PWM timer */
    status = init_pwm_timer();
    if (status != LED_DRIVER_OK) {
        return LED_DRIVER_ERROR_PWM;
    }
    
    /* Initialize ADC for current sensing */
    status = init_adc();
    if (status != LED_DRIVER_OK) {
        return LED_DRIVER_ERROR_ADC;
    }
    
    /* Enable interrupts */
    Interrupt_enable(INT_ADC0);
    
    g_initialized = true;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Deinitialize the LED driver
 */
led_driver_status_t LED_Driver_DeInit(void)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    /* Disable LED driver output */
    LED_Driver_Disable();
    
    /* Disable interrupts */
    Interrupt_disable(INT_ADC0);
    
    /* Deinitialize ADC */
    ADC_disable(ADC_BASE);
    ADC_turnOffSampleAndHold(ADC_BASE, ADC_TRIGGER_0);
    
    /* Deinitialize PWM timer */
    GPTimer_stopCounter(GPTIMER_A0_BASE);
    GPTimer_disableModule(GPTIMER_A0_BASE);
    
    /* Reset state */
    memset(&g_driver_state, 0, sizeof(led_driver_state_t));
    memset(&g_pi_controller, 0, sizeof(pi_controller_t));
    g_initialized = false;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Enable the LED driver output
 */
led_driver_status_t LED_Driver_Enable(void)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    if (g_driver_state.fault_detected) {
        return LED_DRIVER_ERROR_INIT;  /* Cannot enable with fault */
    }
    
    /* Start PWM output */
    GPTimer_startCounter(GPTIMER_A0_BASE);
    
    /* Start ADC conversions */
    ADC_enable(ADC_BASE);
    ADC_startConversion(ADC_BASE, ADC_TRIGGER_0);
    
    g_driver_state.enabled = true;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Disable the LED driver output
 */
led_driver_status_t LED_Driver_Disable(void)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    /* Stop PWM output */
    GPTimer_stopCounter(GPTIMER_A0_BASE);
    
    /* Stop ADC conversions */
    ADC_stopConversion(ADC_BASE, ADC_TRIGGER_0);
    ADC_disable(ADC_BASE);
    
    g_driver_state.enabled = false;
    g_driver_state.pwm_duty_cycle = 0;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Set the target LED current
 */
led_driver_status_t LED_Driver_SetCurrent(uint32_t current_ma)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    /* Validate current range */
    if ((current_ma < g_driver_config.min_current_ma) ||
        (current_ma > g_driver_config.max_current_ma)) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    g_driver_state.target_current_ma = current_ma;
    
    /* Reset PI controller when changing setpoint */
    pi_controller_reset(&g_pi_controller);
    
    return LED_DRIVER_OK;
}

/**
 * @brief Get the current LED current setting
 */
led_driver_status_t LED_Driver_GetCurrent(uint32_t *current_ma)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    if (current_ma == NULL) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    *current_ma = g_driver_state.target_current_ma;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Get the measured LED current
 */
led_driver_status_t LED_Driver_GetMeasuredCurrent(uint32_t *current_ma)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    if (current_ma == NULL) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    *current_ma = g_driver_state.measured_current_ma;
    
    return LED_DRIVER_OK;
}

/**
 * @brief Get the driver state
 */
led_driver_status_t LED_Driver_GetState(led_driver_state_t *state)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    if (state == NULL) {
        return LED_DRIVER_ERROR_CONFIG;
    }
    
    memcpy(state, &g_driver_state, sizeof(led_driver_state_t));
    
    return LED_DRIVER_OK;
}

/**
 * @brief Clear any fault conditions
 */
led_driver_status_t LED_Driver_ClearFault(void)
{
    if (!g_initialized) {
        return LED_DRIVER_NOT_INITIALIZED;
    }
    
    g_driver_state.fault_detected = false;
    g_driver_state.last_error = LED_DRIVER_OK;
    g_driver_state.fault_count = 0;
    
    /* Reset PI controller */
    pi_controller_reset(&g_pi_controller);
    
    return LED_DRIVER_OK;
}

/**
 * @brief Main control loop function - call periodically
 */
void LED_Driver_ControlLoop(void)
{
    static uint32_t soft_start_counter = 0;
    uint32_t target_current;
    
    if (!g_initialized || !g_driver_state.enabled) {
        return;
    }
    
    /* Check for new ADC reading */
    if (g_adc_conversion_complete) {
        g_adc_conversion_complete = false;
        
        /* Convert ADC reading to current */
        g_driver_state.measured_current_ma = adc_to_current_ma(g_adc_current_reading);
        
        /* Check fault conditions */
        check_fault_conditions();
        
        if (g_driver_state.fault_detected) {
            /* Shut down on fault */
            g_driver_state.pwm_duty_cycle = 0;
            update_pwm_duty_cycle(0);
            return;
        }
        
        /* Apply soft-start if enabled */
        if (g_driver_config.soft_start_enabled && (soft_start_counter < g_driver_config.soft_start_time_ms)) {
            /* Ramp up target current gradually */
            target_current = (g_driver_state.target_current_ma * soft_start_counter) / 
                             g_driver_config.soft_start_time_ms;
            soft_start_counter++;
        } else {
            target_current = g_driver_state.target_current_ma;
            soft_start_counter = g_driver_config.soft_start_time_ms;
        }
        
        /* Run PI controller to adjust PWM duty cycle */
        g_driver_state.pwm_duty_cycle = pi_controller_update(&g_pi_controller,
                                                              target_current,
                                                              g_driver_state.measured_current_ma);
        
        /* Update PWM output */
        update_pwm_duty_cycle(g_driver_state.pwm_duty_cycle);
    }
}

/**
 * @brief ADC conversion complete callback
 */
void LED_Driver_ADC_Callback(void)
{
    /* Read ADC result */
    g_adc_current_reading = ADC_getResult(ADC_BASE, ADC_RESULT_NUMBER_0);
    g_adc_conversion_complete = true;
}

/**
 * @brief Get string representation of error code
 */
const char* LED_Driver_GetErrorString(led_driver_status_t error)
{
    switch (error) {
        case LED_DRIVER_OK:
            return "No error";
        case LED_DRIVER_ERROR_INIT:
            return "Initialization error";
        case LED_DRIVER_ERROR_CONFIG:
            return "Configuration error";
        case LED_DRIVER_ERROR_OVERCURRENT:
            return "Overcurrent detected";
        case LED_DRIVER_ERROR_UNDERCURRENT:
            return "Undercurrent detected";
        case LED_DRIVER_ERROR_OPEN_LED:
            return "Open LED detected";
        case LED_DRIVER_ERROR_SHORT_CIRCUIT:
            return "Short circuit detected";
        case LED_DRIVER_ERROR_ADC:
            return "ADC error";
        case LED_DRIVER_ERROR_PWM:
            return "PWM error";
        case LED_DRIVER_NOT_INITIALIZED:
            return "Driver not initialized";
        default:
            return "Unknown error";
    }
}

/*==============================================================================
 * Private Function Implementations
 *============================================================================*/

/**
 * @brief Initialize PWM timer
 */
static led_driver_status_t init_pwm_timer(void)
{
    uint32_t timer_period;
    
    /* Enable PWM timer peripheral clock */
    GPTimer_enableModule(GPTIMER_A0_BASE);
    
    /* Calculate timer period based on system clock and desired PWM frequency */
    timer_period = (SYSTEM_CPU_FREQUENCY_HZ / LED_DRIVER_PWM_FREQ_HZ) - 1;
    
    /* Configure timer in PWM mode */
    GPTimer_configureClkDivFactor(GPTIMER_A0_BASE, GPTIMER_CLOCK_DIV1);
    GPTimer_setPrescalerValue(GPTIMER_A0_BASE, 0);
    GPTimer_setTimerLoadValue(GPTIMER_A0_BASE, GPTIMER_COUNT_UP, timer_period);
    
    /* Configure compare value for PWM (start at 0% duty cycle) */
    GPTimer_setTimerCompareValue(GPTIMER_A0_BASE, GPTIMER_COUNT_UP, 
                                  GPTIMER_CC_CHANNEL_0, 0);
    
    /* Configure timer output pin for PWM */
    GPTimer_setOutputMode(GPTIMER_A0_BASE, GPTIMER_OUTPUT_MODE_0);
    
    /* Enable PWM output on channel 0 */
    GPTimer_enableCompareAction(GPTIMER_A0_BASE, GPTIMER_COUNT_UP, 
                                 GPTIMER_CC_CHANNEL_0);
    
    /* Set PWM action: set high on compare, clear on reload */
    GPTimer_setCompareAction(GPTIMER_A0_BASE, GPTIMER_COUNT_UP, 
                              GPTIMER_CC_CHANNEL_0,
                              GPTIMER_COMP_ACTION_HIGH);
    
    return LED_DRIVER_OK;
}

/**
 * @brief Initialize ADC for current sensing
 */
static led_driver_status_t init_adc(void)
{
    /* Enable ADC peripheral clock */
    ADC_enableModule(ADC_BASE);
    
    /* Configure ADC reference voltage */
    ADC_setReferenceVoltage(ADC_BASE, ADC_VREF_3V0);
    
    /* Configure ADC resolution (14-bit) */
    ADC_setResolution(ADC_BASE, ADC_RESOLUTION_14_BIT);
    
    /* Configure sample and hold time */
    ADC_setSampleAndHoldTime(ADC_BASE, ADC_TRIGGER_0, ADC_SAMP_TIME_5_US);
    
    /* Configure ADC channel for current sense input */
    ADC_enableChannel(ADC_BASE, LED_DRIVER_ADC_CHANNEL);
    
    /* Configure ADC trigger source (software or timer-triggered) */
    ADC_setTriggerSource(ADC_BASE, ADC_TRIGGER_0, ADC_TRIG_SRC_SOFTWARE);
    
    /* Enable ADC interrupt */
    ADC_enableInterrupt(ADC_BASE, ADC_INT_SRC_END_OF_CONVERSION);
    ADC_clearInterruptStatus(ADC_BASE, ADC_INT_SRC_END_OF_CONVERSION);
    
    /* Configure result memory */
    ADC_setResultMemoryMapping(ADC_BASE, ADC_RESULT_MEMORY_0, 
                                LED_DRIVER_ADC_CHANNEL);
    
    return LED_DRIVER_OK;
}

/**
 * @brief Initialize GPIO pins
 */
static led_driver_status_t init_gpio(void)
{
    /* Enable GPIO peripheral clock */
    GPIO_enableModule(LED_DRIVER_PWM_PORT);
    GPIO_enableModule(LED_DRIVER_SENSE_PORT);
    
    /* Configure PWM pin as timer output */
    GPIO_setPinMux(LED_DRIVER_PWM_PORT, LED_DRIVER_PWM_PIN, 
                   GPIO_Px_y_GPTIMER_A0_CT0);
    GPIO_setOutputHighOnPin(LED_DRIVER_PWM_PORT, LED_DRIVER_PWM_PIN);
    
    /* Configure sense pin as analog input */
    GPIO_setPinMux(LED_DRIVER_SENSE_PORT, LED_DRIVER_SENSE_PIN, 
                   GPIO_Px_y_ANALOG_INPUT);
    GPIO_disablePullUp(LED_DRIVER_SENSE_PORT, LED_DRIVER_SENSE_PIN);
    
    return LED_DRIVER_OK;
}

/**
 * @brief Update PWM duty cycle
 */
static void update_pwm_duty_cycle(uint32_t duty_cycle)
{
    uint32_t compare_value;
    uint32_t timer_period;
    
    /* Limit duty cycle to valid range */
    if (duty_cycle > DUTY_CYCLE_SCALE) {
        duty_cycle = DUTY_CYCLE_SCALE;
    }
    
    /* Calculate timer period */
    timer_period = (SYSTEM_CPU_FREQUENCY_HZ / LED_DRIVER_PWM_FREQ_HZ) - 1;
    
    /* Convert duty cycle (0-10000) to timer compare value */
    compare_value = (timer_period * duty_cycle) / DUTY_CYCLE_SCALE;
    
    /* Update timer compare register */
    GPTimer_setTimerCompareValue(GPTIMER_A0_BASE, GPTIMER_COUNT_UP,
                                  GPTIMER_CC_CHANNEL_0, compare_value);
}

/**
 * @brief Convert ADC reading to current in mA
 */
static uint32_t adc_to_current_ma(uint32_t adc_value)
{
    uint32_t voltage_mv;
    uint32_t current_ma;
    
    /* Limit ADC value to maximum */
    if (adc_value > ADC_MAX_VALUE) {
        adc_value = ADC_MAX_VALUE;
    }
    
    /* Convert ADC value to voltage (mV) */
    voltage_mv = (adc_value * LED_DRIVER_ADC_REF_MV) / ADC_MAX_VALUE;
    
    /* Convert voltage to current using Ohm's law: I = V/R */
    /* R is in milliohms, so: I(mA) = V(mV) * 1000 / R(mohm) */
    current_ma = (voltage_mv * 1000u) / g_driver_config.sense_resistor_mohm;
    
    return current_ma;
}

/**
 * @brief Convert desired current to PWM duty cycle (open-loop estimate)
 */
static uint32_t current_ma_to_duty_cycle(uint32_t current_ma)
{
    /* This is a rough estimate - actual duty cycle depends on:
     * - LED forward voltage
     * - Supply voltage
     * - Inductor value (if using buck/boost topology)
     * For simplicity, we use a linear approximation
     */
    uint32_t duty_cycle;
    
    /* Assume roughly linear relationship between current and duty cycle */
    /* Scale based on max current and max duty cycle (e.g., 90%) */
    duty_cycle = (current_ma * (DUTY_CYCLE_SCALE * 9u / 10u)) / 
                 g_driver_config.max_current_ma;
    
    if (duty_cycle > DUTY_CYCLE_SCALE) {
        duty_cycle = DUTY_CYCLE_SCALE;
    }
    
    return duty_cycle;
}

/**
 * @brief Reset PI controller
 */
static void pi_controller_reset(pi_controller_t *controller)
{
    controller->error_sum = 0;
    controller->last_error = 0;
}

/**
 * @brief Update PI controller and return new duty cycle
 */
static uint32_t pi_controller_update(pi_controller_t *controller,
                                      int32_t target,
                                      int32_t measured)
{
    int32_t error;
    int32_t proportional_term;
    int32_t integral_term;
    int32_t duty_cycle;
    
    /* Calculate error */
    error = target - measured;
    
    /* Proportional term */
    proportional_term = (error * PI_CONTROLLER_KP) / 100;
    
    /* Integral term with anti-windup */
    controller->error_sum += error;
    
    /* Limit integral term */
    if (controller->error_sum > INTEGRAL_WINDUP_LIMIT) {
        controller->error_sum = INTEGRAL_WINDUP_LIMIT;
    } else if (controller->error_sum < -INTEGRAL_WINDUP_LIMIT) {
        controller->error_sum = -INTEGRAL_WINDUP_LIMIT;
    }
    
    integral_term = (controller->error_sum * PI_CONTROLLER_KI) / 1000;
    
    /* Calculate total duty cycle adjustment */
    duty_cycle = proportional_term + integral_term;
    
    /* Add base duty cycle estimate */
    duty_cycle += current_ma_to_duty_cycle(target);
    
    /* Limit duty cycle to valid range (0-10000) */
    if (duty_cycle < 0) {
        duty_cycle = 0;
    } else if (duty_cycle > (int32_t)DUTY_CYCLE_SCALE) {
        duty_cycle = DUTY_CYCLE_SCALE;
    }
    
    controller->last_error = error;
    
    return (uint32_t)duty_cycle;
}

/**
 * @brief Check for fault conditions
 */
static void check_fault_conditions(void)
{
    uint32_t current = g_driver_state.measured_current_ma;
    
    /* Check for overcurrent/short circuit */
    if (g_driver_config.short_circuit_detection &&
        (current > SHORT_CIRCUIT_THRESHOLD_MA)) {
        g_driver_state.fault_detected = true;
        g_driver_state.last_error = LED_DRIVER_ERROR_SHORT_CIRCUIT;
        g_driver_state.fault_count++;
        return;
    }
    
    /* Check for overcurrent */
    if (current > g_driver_config.max_current_ma) {
        g_driver_state.fault_detected = true;
        g_driver_state.last_error = LED_DRIVER_ERROR_OVERCURRENT;
        g_driver_state.fault_count++;
        return;
    }
    
    /* Check for open LED (undercurrent) */
    if (g_driver_config.open_led_detection &&
        (g_driver_state.enabled) &&
        (g_driver_state.pwm_duty_cycle > 1000) &&  /* Only if PWM is significantly on */
        (current < OPEN_LED_THRESHOLD_MA)) {
        g_driver_state.fault_detected = true;
        g_driver_state.last_error = LED_DRIVER_ERROR_OPEN_LED;
        g_driver_state.fault_count++;
        return;
    }
    
    /* Check for undercurrent */
    if ((g_driver_state.pwm_duty_cycle > 5000) &&  /* If duty cycle is high */
        (current < g_driver_config.min_current_ma)) {
        g_driver_state.fault_detected = true;
        g_driver_state.last_error = LED_DRIVER_ERROR_UNDERCURRENT;
        g_driver_state.fault_count++;
        return;
    }
    
    /* No fault detected */
    g_driver_state.fault_detected = false;
    g_driver_state.last_error = LED_DRIVER_OK;
}
