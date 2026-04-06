/*#include "Button.h"
#include "stm32l476xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "hardware.h"

void vButtonTask(void *pvParameter) {
    (void)pvParameter;
    
    uint8_t receivedChar;
    uint16_t newFrequency;
    bool soundState;
    
    for(;;) {
        // Check if button is PRESSED (PC13 goes LOW on STM32L476 Nucleo) 
        // When NOT pressed: PC13 = HIGH (1)
        // When pressed: PC13 = LOW (0)
        if (!(GPIOC->IDR & GPIO_IDR_ID13)) {  // Button PRESSED (LOW)
            // Toggle sound
            SOUND_ACTIVE = !SOUND_ACTIVE;
            soundState = SOUND_ACTIVE;
            
            // Send to LED task
            xQueueSendToBack(xSoundControlQueue, &soundState, 0);
            
            // Wait for button release (goes back to HIGH)
            while (!(GPIOC->IDR & GPIO_IDR_ID13)) {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            
            // Extra delay for debounce
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        
        // Check for UART characters 
        if (xQueueReceive(xCharQueue, &receivedChar, 0) == pdPASS) {
            switch (receivedChar) {
                case 'a': newFrequency = 141; break;
                case 'b': newFrequency = 126; break;
                case 'c': newFrequency = 118; break;
                case 'd': newFrequency = 105; break;
                case 'e': newFrequency = 94;  break;
                case 'f': newFrequency = 88;  break;
                case 'g': newFrequency = 78;  break;
                case 'h': newFrequency = 70;  break;
                default:  newFrequency = current_arr_value; break;
            }
            
            if (receivedChar >= 'a' && receivedChar <= 'h') {
                xQueueSendToBack(xFrequencyQueue, &newFrequency, 0);
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}*/