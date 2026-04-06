---
title: "Lab 2: Audio Sine Wave Generation"
author: 
- Weston Fausett A02276419
- Michael Ferka A02482724
date: January 23, 2026
geometry: right=2cm, left=2cm, top=2cm, bottom=2cm
output: pdf_document
---

# 1. Introduction

The objective of this lab was to generate a continuous analog audio signal using the STM32L476 Nucleo-64 board and the FreeRTOS real-time operating system. Specifically, the lab required generating a 440 Hz sine wave via the Digital-to-Analog Converter (DAC) and amplifying it using an LM386 audio amplifier circuit. The system utilized a hardware timer interrupt (TIM4) to feed values from a software lookup table to the DAC at a precise frequency. Additionally, a FreeRTOS task was implemented to toggle the audio output on and off using the user push-button, demonstrating the integration of real-time tasks with hardware interrupts.



# 2. Procedure

## 2.1 Hardware Design and Setup

The circuit was built around the LM386 Low Voltage Audio Power Amplifier. The STM32L476 DAC output (PA4) was connected to the amplifier input. A lookup table (LUT) of 64 points representing a single sine wave cycle was generated using an online calculator and imported into the C project as a header file.

**Circuit Connections:**

For our circuit connections we had the following. STM32 Pin PA4 connected to LM386 Pin 3 via a 10k potentiometer for volume control. LM386 Pin 6 ($V_s$) to +5V; Pin 4 (GND) to ground. LM386 Pin 5 ($V_{out}$) connected to the speaker through a 250µF coupling capacitor to remove DC offset. A circuit (0.05µF capacitor + $10\Omega$ resistor) was placed between Pin 5 and ground to prevent high-frequency oscillation.



![Complete wiring setup showing the STM32 Nucleo board](../images/wiring.jpg)

*Figure 1: Complete wiring setup showing the STM32 Nucleo board, LM386 amplifier circuit, and speaker.*

## 2.2 Software Implementation

The software was structured into modular files (`hardware.c`, `LED.c`, `Button.c`, `main.c`) running on FreeRTOS. Timer 4 (TIM4) was configured to trigger an interrupt at approximately 28.16 kHz ($440 Hz \times 64$ sample). The Auto-Reload Register (`ARR`) was calculated based on the system clock. With a system clock of 4 MHz (MSI range 6), the ARR was set to 141 $\frac{4,000,000}{(440\times64)}-1 = 141$. Inside the `TIM4_IRQHandler`, a global index variable was incremented to iterate through the 64-point sine lookup table. The corresponding value was written to `DAC->DHR12R1`. Two FreeRTOS tasks were reused from the previous lab. `vButtonTask` polled the user button (PC13) with debounce logic to toggle a global boolean flag `SOUND_ACTIVE`. `vLEDTask` monitored `SOUND_ACTIVE` to toggle the onboard LED (PA5), providing visual feedback when the sound was playing.



## 2.3 Challenges and Debugging

During the development process, when attempting to flash the board we got the error: "No ULINK2/ME Device found." This happened because the Keil IDE defaulted back to the ULINK debugger. The issue was resolved by opening the "Options for Target," navigating to the "Debug" tab, and selecting "ST-Link Debugger."

A notable physical behavior was observed regarding the amplifier's grounding. When the wire connecting the op-amp's negative input (Pin 2) to ground was momentarily removed, the speaker began playing audio from the station "106.9 FM | 1390 AM The Fan." This likely occurred because the input, when not grounded, acted as an antenna. Reconnecting the ground wire eliminated this interference.



# 3. Results
The system successfully generated a clear audible tone when the LED was active. Pressing the user button toggled the sound and LED on and off as required.

**Measurement Data:**

| Parameter | Required Value | Measured Value |
| --- | --- | --- |
| Frequency | 440 Hz | 442.3 Hz |
| Waveform Shape | Sine Wave | sine-wave (not clipped) |

![Oscilloscope capture of the output sine wave. The frequency measurement indicates 442.3 Hz.](../images/oscilliscope.jpg)


The measured frequency was close to the target 440 Hz. Small deviations are expected due to accuracy of the STM32L476 compared to an oscilloscope. The waveform showed a non-clipped sine wave, verifying that the DAC and amplifier were setup correctly.


# 4. Conclusion

In this lab, we successfully interfaced a digital microcontroller with analog audio hardware using FreeRTOS. We learned how to utilize hardware timers to trigger high-frequency interrupts for Digital-to-Signal synthesis, which is a fundamental concept in embedded audio processing. We also gained practical experience in debugging IDE configuration issues and diagnosing analog circuit behaviors, such as the radio interference caused by floating inputs. This lab reinforced the importance of precise timer configuration and stable circuit grounding in mixed-signal embedded systems.
