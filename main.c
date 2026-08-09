/**
 * @file main.c
 * @brief Example application demonstrating Constant Current LED Driver
 *        on LP-MSPM0H3216
 * 
 * This example shows how to use the LED driver module to control
 * an LED with constant current regulation.
 */

#include <stdint.h>
#include <stdbool.h>
#include "ti/driverlib/mcu/driverlib.h"
#include "ti/devices/mspm0h32xx/driverlib/driverlib.h"
#include "led_driver.h"

/*==============================================================================
 * System Configuration
 *============================================================================*/

/* System CPU Frequency (adjust based on your clock configuration) */
#define SYSTEM_CPU_FREQUENCY_HZ     80000000UL  /* 80 MHz */

/*==============================================================================
 * Private Variables
 *============================================================================*/

static volatile uint32_t g_sys_tick_ms = 0;

/*==============================================================================
 * Private Function Prototypes
 *============================================================================*/

static void system_init(void);
static void systick_init(void);
static void SysTick_Handler(void);
static void delay_ms(uint32_t ms);

/*==============================================================================
 * Main Application
 *============================================================================*/

int main(void)
{
    led_driver_status_t status;
    led_driver_config_t led_config;
    uint32_t measured_current;
    
    /* Initialize system */
    system_init();
    
    /* Configure LED driver */
    led_config.target_current_ma = LED_DRIVER_DEFAULT_CURRENT_MA;  /* 100 mA */
    led_config.max_current_ma = 500u;      /* Maximum 500 mA */
    led_config.min_current_ma = 1u;        /* Minimum 1 mA */
    led_config.sense_resistor_mohm = 100u; /* 0.1 ohm sense resistor */
    led_config.pwm_frequency_hz = 20000u;  /* 20 kHz PWM */
    led_config.control_loop_hz = 10000u;   /* 10 kHz control loop */
    led_config.soft_start_enabled = true;  /* Enable soft-start */
    led_config.soft_start_time_ms = 100u;  /* 100 ms soft-start duration */
    led_config.open_led_detection = true;  /* Enable open LED detection */
    led_config.short_circuit_detection = true; /* Enable short circuit detection */
    
    /* Initialize LED driver */
    status = LED_Driver_Init(&led_config);
    if (status != LED_DRIVER_OK) {
        /* Handle initialization error */
        while (1) {
            /* Error: LED driver failed to initialize */
            /* Could blink error LED or enter low-power mode */
        }
    }
    
    /* Enable LED driver output */
    status = LED_Driver_Enable();
    if (status != LED_DRIVER_OK) {
        /* Handle enable error */
        while (1) {
            /* Error: LED driver failed to enable */
        }
    }
    
    /* Main application loop */
    while (1) {
        /* Call LED driver control loop periodically */
        /* In a real application, this should be called from a timer interrupt */
        LED_Driver_ControlLoop();
        
        /* Example: Adjust LED current based on some condition */
        /* This is just an example - replace with your actual logic */
        
        /* Read measured current */
        status = LED_Driver_GetMeasuredCurrent(&measured_current);
        if (status == LED_DRIVER_OK) {
            /* Use measured_current for monitoring or logging */
            /* For example, you could send this via UART or store it */
        }
        
        /* Example: Gradually increase current every second */
        static uint32_t current_step = 0;
        static uint32_t last_update_time = 0;
        
        if ((g_sys_tick_ms - last_update_time) >= 1000u) {
            last_update_time = g_sys_tick_ms;
            
            /* Increment current in steps */
            current_step += 50u;  /* Increase by 50 mA */
            if (current_step > 400u) {
                current_step = 100u;  /* Reset to 100 mA */
            }
            
            /* Set new target current */
            status = LED_Driver_SetCurrent(current_step);
            if (status != LED_DRIVER_OK) {
                /* Handle error */
            }
        }
        
        /* Check for faults */
        led_driver_state_t driver_state;
        status = LED_Driver_GetState(&driver_state);
        if (status == LED_DRIVER_OK) {
            if (driver_state.fault_detected) {
                /* Handle fault condition */
                const char* error_msg = LED_Driver_GetErrorString(driver_state.last_error);
                
                /* Clear fault after some delay or user intervention */
                /* For now, we'll just clear it automatically */
                delay_ms(100);
                LED_Driver_ClearFault();
            }
        }
        
        /* Small delay to prevent busy-waiting */
        /* In a real application, consider using low-power modes */
        __asm("    WFI");  /* Wait for interrupt */
    }
}

/*==============================================================================
 * System Initialization Functions
 *============================================================================*/

/**
 * @brief Initialize system clocks and peripherals
 */
static void system_init(void)
{
    /* Enable FPU if not already enabled */
    #ifdef __ARM_ARCH_7M__
    SCB->CPACR |= ((3UL << 20U) | (3UL << 22U));
    #endif
    
    /* Initialize system clock (configure PLL, oscillators, etc.) */
    /* This is device-specific - refer to LP-MSPM0H3216 datasheet */
    
    /* Example: Configure DPLL0 for 80 MHz system clock */
    /* Note: Actual clock configuration depends on your hardware setup */
    
    /* Enable SysTick timer for millisecond timing */
    systick_init();
    
    /* Enable global interrupts */
    Interrupt_enableMaster();
}

/**
 * @brief Initialize SysTick timer for 1 ms interrupts
 */
static void systick_init(void)
{
    /* Configure SysTick to generate interrupt every 1 ms */
    SysTick_setClockReference(SYSTICK_CLOCK_REFERENCE_SYSCTL);
    SysTick_setPeriod((SYSTEM_CPU_FREQUENCY_HZ / 1000u) - 1);
    SysTick_enableInterrupt();
    SysTick_enableModule();
}

/**
 * @brief SysTick interrupt handler
 */
void SysTick_Handler(void)
{
    g_sys_tick_ms++;
}

/**
 * @brief Delay for specified milliseconds
 * @param ms Number of milliseconds to delay
 */
static void delay_ms(uint32_t ms)
{
    uint32_t start_time = g_sys_tick_ms;
    while ((g_sys_tick_ms - start_time) < ms) {
        __asm("    WFI");  /* Wait for interrupt to save power */
    }
}

/*==============================================================================
 * Interrupt Service Routines
 *============================================================================*/

/**
 * @brief ADC0 Interrupt Handler
 */
void ADC0_IRQHandler(void)
{
    uint32_t adc_int_status;
    
    /* Get ADC interrupt status */
    adc_int_status = ADC_getInterruptStatus(ADC_BASE, ADC_INT_SRC_END_OF_CONVERSION);
    
    /* Clear interrupt flag */
    ADC_clearInterruptStatus(ADC_BASE, ADC_INT_SRC_END_OF_CONVERSION);
    
    /* Check if this is our end-of-conversion interrupt */
    if (adc_int_status & ADC_INT_SRC_END_OF_CONVERSION) {
        /* Call LED driver ADC callback */
        LED_Driver_ADC_Callback();
    }
}
