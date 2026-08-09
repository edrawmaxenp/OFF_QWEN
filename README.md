# Constant Current LED Driver for LP-MSPM0H3216

This project implements a closed-loop constant current LED driver for the Texas Instruments LP-MSPM0H3216 microcontroller.

## Features

- **Closed-loop current regulation** using PWM and ADC feedback
- **PI controller** for precise current control with anti-windup protection
- **Configurable current range** from 1 mA to 500 mA
- **Fault detection and protection**:
  - Overcurrent protection
  - Short circuit detection
  - Open LED detection
  - Undercurrent detection
- **Soft-start functionality** to prevent inrush current
- **Real-time current monitoring** via ADC
- **Modular design** for easy integration

## Hardware Requirements

### LP-MSPM0H3216 LaunchPad
- Texas Instruments LP-MSPM0H3216 evaluation board

### External Components (for LED driver circuit)
- **Power MOSFET** (e.g., CSD18540Q5B or similar)
- **Current sense resistor** (e.g., 0.1Ω, 1% tolerance, appropriate power rating)
- **LED load** (compatible with your supply voltage)
- **Optional**: Inductor for buck/boost topology
- **Optional**: Output capacitor for smoothing

### Pin Connections (Default Configuration)
| Signal | Pin | Description |
|--------|-----|-------------|
| PWM Output | PA4 | Timer A0 CT0 - drives MOSFET gate |
| Current Sense | PA1 | ADC0 Input 0 - reads sense resistor voltage |
| GND | - | Common ground |

## File Structure

```
├── led_driver.h          # Header file with API and configuration
├── led_driver.c          # Implementation of LED driver functions
├── main.c                # Example application demonstrating usage
└── README.md             # This file
```

## Configuration

### Key Parameters (in `led_driver.h`)

```c
#define LED_DRIVER_PWM_FREQ_HZ      20000u      /* PWM frequency */
#define LED_DRIVER_ADC_SAMPLE_RATE  100000u     /* ADC sample rate */
#define LED_DRIVER_CONTROL_LOOP_HZ  10000u      /* Control loop frequency */
#define LED_DRIVER_MIN_CURRENT_MA   1u          /* Minimum current */
#define LED_DRIVER_MAX_CURRENT_MA   500u        /* Maximum current */
#define LED_DRIVER_SENSE_RESISTOR_MOHM  100u    /* 0.1 ohm */
```

### PI Controller Tuning (in `led_driver.c`)

```c
#define PI_CONTROLLER_KP        50u         /* Proportional gain */
#define PI_CONTROLLER_KI        10u         /* Integral gain */
#define INTEGRAL_WINDUP_LIMIT   5000u       /* Anti-windup limit */
```

## Usage Example

```c
#include "led_driver.h"

int main(void)
{
    led_driver_config_t config;
    
    /* Configure LED driver */
    config.target_current_ma = 100u;      /* 100 mA target */
    config.max_current_ma = 500u;
    config.min_current_ma = 1u;
    config.sense_resistor_mohm = 100u;    /* 0.1 ohm */
    config.soft_start_enabled = true;
    config.soft_start_time_ms = 100u;
    
    /* Initialize and enable */
    LED_Driver_Init(&config);
    LED_Driver_Enable();
    
    /* Main loop */
    while (1) {
        LED_Driver_ControlLoop();
        
        /* Adjust current as needed */
        LED_Driver_SetCurrent(200u);  /* Change to 200 mA */
    }
}
```

## API Reference

### Initialization Functions

- `LED_Driver_Init()` - Initialize the LED driver
- `LED_Driver_DeInit()` - Deinitialize the LED driver

### Control Functions

- `LED_Driver_Enable()` - Enable LED driver output
- `LED_Driver_Disable()` - Disable LED driver output
- `LED_Driver_SetCurrent()` - Set target current
- `LED_Driver_GetCurrent()` - Get target current setting
- `LED_Driver_GetMeasuredCurrent()` - Get actual measured current
- `LED_Driver_ControlLoop()` - Main control loop (call periodically)

### Status Functions

- `LED_Driver_GetState()` - Get driver state information
- `LED_Driver_ClearFault()` - Clear fault conditions
- `LED_Driver_GetErrorString()` - Get error description

### Callback Functions

- `LED_Driver_ADC_Callback()` - ADC conversion complete callback

## Building the Project

### Using Code Composer Studio (CCS)

1. Create a new CCS project for LP-MSPM0H3216
2. Add the source files (`led_driver.c`, `main.c`)
3. Include the header file (`led_driver.h`)
4. Ensure TI DriverLib is properly configured
5. Build and flash to the target

### Using IAR Embedded Workbench

1. Create a new IAR project
2. Add source files to the project
3. Configure include paths
4. Set up linker script for MSPM0H3216
5. Build and download

### Compiler Requirements

- ARM GCC or IAR ARM compiler
- TI MSPM0 SDK / DriverLib
- C99 standard support

## Theory of Operation

### Current Regulation Loop

1. **PWM Generation**: The timer generates a PWM signal to drive the LED power switch
2. **Current Sensing**: Voltage across the sense resistor is measured by the ADC
3. **Feedback Control**: PI controller compares measured vs. target current
4. **Duty Cycle Adjustment**: PWM duty cycle is adjusted to maintain constant current

### Fault Protection

The driver continuously monitors for:
- **Overcurrent**: Current exceeds maximum threshold
- **Short Circuit**: Current exceeds safe operating limits
- **Open LED**: Current too low when PWM is active
- **Undercurrent**: Cannot achieve minimum current

When a fault is detected, the driver immediately shuts down PWM output.

## Troubleshooting

### LED Not Turning On
- Verify PWM pin connection (PA4)
- Check MOSFET gate drive voltage
- Ensure LED polarity is correct
- Verify power supply voltage

### Current Unstable
- Check sense resistor connections (Kelvin connection recommended)
- Verify ADC reference voltage stability
- Tune PI controller gains (KP, KI)
- Check for noise on sense lines

### Fault Detection Triggering
- Verify current sense resistor value
- Check for LED/short circuit conditions
- Adjust fault thresholds if needed
- Verify wiring integrity

## Safety Considerations

⚠️ **Warning**: This circuit involves power electronics. Always:
- Use appropriate component ratings
- Implement proper thermal management
- Include fuses or other overcurrent protection
- Follow electrical safety guidelines
- Test with current-limited power supply initially

## License

This code is provided as-is for educational and development purposes. Modify and distribute as needed for your projects.

## References

- [LP-MSPM0H3216 Datasheet](https://www.ti.com/product/MSPM0H3216)
- [TI MSPM0 SDK](https://www.ti.com/tool/MSPM0-SDK)
- [Code Composer Studio](https://www.ti.com/tool/CCSTUDIO-MSP)

## Support

For issues or questions:
1. Check TI E2E Forums
2. Review MSPM0 documentation
3. Consult hardware schematics
