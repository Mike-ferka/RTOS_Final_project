/* #include "LED.h"
#include "stm32l476xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "hardware.h"

void vLEDTask(void *pvParameter) {
    (void)pvParameter;
    
    for(;;) {
        // Simply reflect SOUND_ACTIVE state on LED2 (PA5)
        if (SOUND_ACTIVE) {
            GPIOA->ODR |= GPIO_ODR_OD5;   // Turn ON LED2
        } else {
            GPIOA->ODR &= ~GPIO_ODR_OD5;  // Turn OFF LED2
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
} */