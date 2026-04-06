/*#include "hardware.h"
#include "stm32l476xx.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "queue.h"

volatile bool SOUND_ACTIVE = true; 
volatile uint16_t current_arr_value = 141;
volatile uint8_t sine_index = 0;

QueueHandle_t xCharQueue;
QueueHandle_t xSoundControlQueue;
QueueHandle_t xFrequencyQueue;

const uint16_t SINE_WAVE[64] = {
    0x800, 0x8c8, 0x98f, 0xa52, 0xb0f, 0xbc5, 0xc71, 0xd12, 
    0xda7, 0xe2e, 0xea6, 0xf0d, 0xf63, 0xfa7, 0xfd8, 0xff5,
    0xfff, 0xff5, 0xfd8, 0xfa7, 0xf63, 0xf0d, 0xea6, 0xe2e, 
    0xda7, 0xd12, 0xc71, 0xbc5, 0xb0f, 0xa52, 0x98f, 0x8c8,
    0x800, 0x737, 0x670, 0x5ad, 0x4f0, 0x43a, 0x38e, 0x2ed, 
    0x258, 0x1d1, 0x159, 0xf2, 0x9c, 0x58, 0x27, 0xa,
    0x0, 0xa, 0x27, 0x58, 0x9c, 0xf2, 0x159, 0x1d1, 
    0x258, 0x2ed, 0x38e, 0x43a, 0x4f0, 0x5ad, 0x670, 0x737
};

void prvSetupHardware(void) {
    // Enable clocks
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;

    // PA5 = LED2 (Output)
    GPIOA->MODER &= ~GPIO_MODER_MODE5;
    GPIOA->MODER |= GPIO_MODER_MODE5_0;

    // PA4 = DAC (Analog)
    GPIOA->MODER |= GPIO_MODER_MODE4;

    // PC13 = Button (Input with pull-up since it's active-low)
    GPIOC->MODER &= ~GPIO_MODER_MODE13;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPD13_0;  // Pull-up

    // DAC setup
    RCC->APB1ENR1 |= RCC_APB1ENR1_DAC1EN;
    DAC->MCR &= ~DAC_MCR_MODE1;
    DAC->CR |= DAC_CR_EN1;
    
    // Timer 4 setup
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM4EN;
    TIM4->PSC = 0;
    TIM4->ARR = 141;
    TIM4->CNT = 0;
    TIM4->DIER |= TIM_DIER_UIE;
    TIM4->CR1 |= TIM_CR1_CEN;
    
    NVIC_SetPriority(TIM4_IRQn, 0);
    NVIC_EnableIRQ(TIM4_IRQn);
}

void prvSetupUart(void) {
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    // PA2/PA3 alternate function
    GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
    GPIOA->MODER |= (GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1);
    
    GPIOA->AFR[0] &= ~((0xF << 8) | (0xF << 12));
    GPIOA->AFR[0] |= ((7 << 8) | (7 << 12));

    USART2->BRR = 35;
    USART2->CR1 |= (USART_CR1_RE | USART_CR1_TE | USART_CR1_UE);
    USART2->CR1 |= USART_CR1_RXNEIE;

    NVIC_SetPriority(USART2_IRQn, 5);
    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uint8_t receivedChar;

    if ((USART2->ISR & USART_ISR_RXNE) != 0) {
        receivedChar = (uint8_t)(USART2->RDR & 0xFF);
        xQueueSendToBackFromISR(xCharQueue, &receivedChar, &xHigherPriorityTaskWoken);
    }
    
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void TIM4_IRQHandler(void) {
    if ((TIM4->SR & TIM_SR_UIF) != 0) {
        TIM4->SR &= ~TIM_SR_UIF;

        uint16_t newARR;
        if (xQueueReceiveFromISR(xFrequencyQueue, &newARR, NULL) == pdPASS) {
            TIM4->ARR = newARR;
            current_arr_value = newARR;
        }

        if (SOUND_ACTIVE) {
            DAC->DHR12R1 = SINE_WAVE[sine_index];
            sine_index++;
            if (sine_index >= 64) {
                sine_index = 0;
            }
        }
    }
}*/