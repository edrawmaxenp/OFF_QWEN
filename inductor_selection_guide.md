# LED Driver Inductor Selection Guide
## LP-MSPM0H3216 Constant Current LED Driver

This document provides the calculations and selection criteria for the output inductor in a buck-based constant current LED driver using the LP-MSPM0H3216.

---

## 1. System Parameters

Before calculating the inductor value, define your system requirements:

| Parameter | Symbol | Typical Value | Description |
|-----------|--------|---------------|-------------|
| Input Voltage | $V_{IN}$ | 12V - 24V | Supply voltage |
| LED Forward Voltage | $V_{LED}$ | 3V - 36V | Total string voltage |
| LED Current | $I_{LED}$ | 350mA | Target constant current |
| Switching Frequency | $f_{SW}$ | 20kHz - 100kHz | PWM frequency |
| Current Ripple Ratio | $r$ | 0.2 - 0.4 | $\Delta I_L / I_{LED}$ |

**Note:** The LP-MSPM0H3216 timer can support up to several hundred kHz, but 20-50kHz is optimal for efficiency vs. component size trade-off.

---

## 2. Duty Cycle Calculation

For a buck converter topology:

$$D = \frac{V_{LED}}{V_{IN}}$$

**Example:**
- $V_{IN} = 24V$
- $V_{LED} = 12V$ (3 LEDs × 4V each)
- $D = 12V / 24V = 0.5$ (50%)

**Design Constraint:** Ensure $V_{IN} > V_{LED} + V_{DROP}$ where $V_{DROP}$ includes MOSFET $R_{DS(on)}$, diode drop, and inductor DCR losses (typically 1-2V margin).

---

## 3. Inductance Calculation

The minimum inductance required to maintain continuous conduction mode (CCM) with desired ripple:

$$L_{MIN} = \frac{(V_{IN} - V_{LED}) \times D}{\Delta I_L \times f_{SW}}$$

Where:
- $\Delta I_L = r \times I_{LED}$ (peak-to-peak ripple current)
- $r$ = ripple ratio (typically 0.3 for LED drivers)

### Example Calculation:

Given:
- $V_{IN} = 24V$
- $V_{LED} = 12V$
- $I_{LED} = 350mA$
- $f_{SW} = 50kHz$
- $r = 0.3$ (30% ripple)

**Step 1:** Calculate ripple current
$$\Delta I_L = 0.3 \times 350mA = 105mA$$

**Step 2:** Calculate duty cycle
$$D = \frac{12V}{24V} = 0.5$$

**Step 3:** Calculate inductance
$$L_{MIN} = \frac{(24V - 12V) \times 0.5}{0.105A \times 50,000Hz}$$
$$L_{MIN} = \frac{6V}{5,250} = 1,143\mu H$$

**Recommended Standard Value:** **1.2mH** or **1.5mH**

---

## 4. Alternative Formula (Simplified)

For quick estimation with 30% ripple:

$$L (\mu H) \approx \frac{(V_{IN} - V_{LED}) \times V_{LED}}{0.3 \times I_{LED}(A) \times f_{SW}(kHz) \times V_{IN}}$$

Using our example:
$$L \approx \frac{(24-12) \times 12}{0.3 \times 0.35 \times 50 \times 24} = \frac{144}{126} = 1.14mH$$

---

## 5. Inductor Current Ratings

### 5.1 Average Current
$$I_{L(AVG)} = I_{LED} = 350mA$$

### 5.2 Peak Current
$$I_{L(PEAK)} = I_{LED} + \frac{\Delta I_L}{2}$$
$$I_{L(PEAK)} = 350mA + \frac{105mA}{2} = 402.5mA$$

### 5.3 RMS Current
$$I_{L(RMS)} = I_{LED} \times \sqrt{1 + \frac{r^2}{12}}$$
$$I_{L(RMS)} = 350mA \times \sqrt{1 + \frac{0.3^2}{12}} = 350mA \times 1.004 \approx 351mA$$

---

## 6. Inductor Selection Criteria

When selecting a commercial inductor, ensure:

| Parameter | Requirement | Example Value |
|-----------|-------------|---------------|
| **Inductance** | ≥ $L_{MIN}$ | 1.2mH - 2.2mH |
| **Saturation Current ($I_{SAT}$)** | ≥ $I_{L(PEAK)} \times 1.3$ | ≥ 525mA |
| **RMS Current Rating** | ≥ $I_{L(RMS)} \times 1.2$ | ≥ 420mA |
| **DC Resistance (DCR)** | As low as possible | < 0.5Ω |
| **Self-Resonant Frequency (SRF)** | > 10 × $f_{SW}$ | > 500kHz |

### Recommended Inductor Series:

| Manufacturer | Series | Inductance Range | Current Rating | DCR |
|--------------|--------|------------------|----------------|-----|
| **Coilcraft** | MSS1278 | 1.0mH - 10mH | 0.4A - 2.0A | 0.15Ω - 1.2Ω |
| **TDK** | SLF12575 | 1.0mH - 4.7mH | 0.5A - 1.5A | 0.12Ω - 0.8Ω |
| **Murata** | LQH32CN | 1.0mH - 3.3mH | 0.4A - 1.2A | 0.2Ω - 1.0Ω |
| **Bourns** | SRN1060 | 1.0mH - 10mH | 0.5A - 2.0A | 0.1Ω - 0.9Ω |

**Example Part:** Coilcraft MSS1278-152MLD
- Inductance: 1.5mH
- $I_{SAT}$: 0.65A
- $I_{RMS}$: 0.55A
- DCR: 0.28Ω
- Size: 12.5 × 12.5 × 7.8mm

---

## 7. Discontinuous Conduction Mode (DCM) Boundary

If operating at light loads, verify CCM boundary:

$$I_{LED(CCM\_MIN)} = \frac{\Delta I_L}{2} = \frac{r \times I_{LED}}{2}$$

For our example with $r = 0.3$:
$$I_{LED(CCM\_MIN)} = \frac{0.3 \times 350mA}{2} = 52.5mA$$

**Design Tip:** If your application requires dimming below 52.5mA, the converter will enter DCM. This is acceptable for LED drivers but may require control loop adjustments.

---

## 8. Core Material Selection

| Application | Recommended Core | Frequency Range |
|-------------|------------------|-----------------|
| Standard LED Driver | Ferrite (Mn-Zn) | 20kHz - 500kHz |
| High Efficiency | Powdered Iron | 20kHz - 100kHz |
| High Temperature | Ferrite (Ni-Zn) | 100kHz - 1MHz |

**For 20-50kHz designs:** Ferrite cores offer the best balance of low loss and cost.

---

## 9. Design Verification Checklist

- [ ] Inductance value calculated for worst-case $V_{IN}$ and $V_{LED}$
- [ ] Saturation current rating exceeds peak current by 30% margin
- [ ] RMS current rating exceeds average current by 20% margin
- [ ] DCR contributes < 5% to total power loss
- [ ] Physical size fits PCB layout constraints
- [ ] Self-resonant frequency > 10× switching frequency
- [ ] Operating temperature range matches application requirements

---

## 10. Power Loss Estimation

### Inductor Copper Loss:
$$P_{CU} = I_{L(RMS)}^2 \times DCR$$
$$P_{CU} = (0.351A)^2 \times 0.28Ω = 0.035W = 35mW$$

### Core Loss (estimated from datasheet):
For ferrite at 50kHz, 350mA: ~20-50mW

**Total Inductor Loss:** ~55-85mW (acceptable for most applications)

---

## 11. Quick Reference Table

| $V_{IN}$ | $V_{LED}$ | $I_{LED}$ | $f_{SW}$ | $L_{MIN}$ | Recommended Part |
|----------|-----------|-----------|----------|-----------|------------------|
| 12V | 6V | 350mA | 50kHz | 514μH | 680μH / 0.6A |
| 12V | 9V | 350mA | 50kHz | 257μH | 330μH / 0.6A |
| 24V | 12V | 350mA | 50kHz | 1,143μH | 1.5mH / 0.6A |
| 24V | 18V | 350mA | 50kHz | 1,714μH | 2.2mH / 0.6A |
| 24V | 12V | 700mA | 50kHz | 571μH | 680μH / 1.0A |
| 24V | 12V | 350mA | 100kHz | 571μH | 680μH / 0.6A |

---

## 12. Integration with LP-MSPM0H3216 Code

Update your `led_driver.h` configuration based on selected inductor:

```c
// led_driver.h configuration
#define LED_DRIVER_PWM_FREQUENCY_HZ     50000U    // 50kHz
#define LED_DRIVER_CURRENT_RIPPLE_RATIO 0.3f      // 30% ripple
#define LED_DRIVER_INDUCTANCE_UH        1500U     // 1.5mH selected
#define LED_DRIVER_MAX_PEAK_CURRENT_MA  525U      // Based on inductor Isat
```

The PI controller gains in `led_driver.c` should be tuned based on the actual inductor value:

```c
// Approximate plant gain: K = V_IN / (L * f_SW)
// For 24V input, 1.5mH, 50kHz: K ≈ 0.32 A/V per duty cycle step
```

---

## 13. Layout Considerations

1. **Minimize Loop Area:** Keep high-current path (VIN → MOSFET → L → LED → GND) as short as possible
2. **Current Sense Resistor:** Place close to inductor/LED return path
3. **Gate Drive:** Keep MOSFET gate trace short to reduce ringing
4. **Thermal:** Ensure adequate copper pour for inductor heat dissipation
5. **EMI:** Add small RC snubber across MOSFET if needed (e.g., 100Ω + 1nF)

---

## References

1. Texas Instruments: "Buck Converter Design for LED Drivers" (SLVA633)
2. Analog Devices: "LED Driver Design Considerations"
3. Coilcraft: "Inductor Selection for Switching Power Supplies"
4. LP-MSPM0H3216 Technical Reference Manual

---

**Document Revision:** 1.0  
**Date:** 2024  
**Target Device:** LP-MSPM0H3216
