/*#ifndef HARDWARE_H
#define HARDWARE_H

#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"    // MUST come before queue.h
#include "queue.h"

// Function prototypes
void prvSetupHardware(void);
void prvSetupUart(void);

// Global variables (extern means they're defined in hardware.c)
extern volatile bool SOUND_ACTIVE;
extern volatile uint16_t current_arr_value;

// Three queues as required by lab
extern QueueHandle_t xCharQueue;          // Queue 1: UART ? Button Task
extern QueueHandle_t xSoundControlQueue;  // Queue 2: Button ? LED Task
extern QueueHandle_t xFrequencyQueue;     // Queue 3: Button ? Timer ISR

#endif*/