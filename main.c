#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stm32l476xx.h"

/* ================== CONSTANTS ================== */
const uint16_t SINE_WAVE[64] = {
    0x800, 0x8c8, 0x98f, 0xa52, 0xb0f, 0xbc5, 0xc71, 0xd12, 0xda7, 0xe2e, 
    0xea6, 0xf0d, 0xf63, 0xfa7, 0xfd8, 0xff5, 0xfff, 0xff5, 0xfd8, 0xfa7,
    0xf63, 0xf0d, 0xea6, 0xe2e, 0xda7, 0xd12, 0xc71, 0xbc5, 0xb0f, 0xa52,
    0x98f, 0x8c8, 0x800, 0x737, 0x670, 0x5ad, 0x4f0, 0x43a, 0x38e, 0x2ed,
    0x258, 0x1d1, 0x159, 0xf2, 0x9c, 0x58, 0x27, 0xa, 0x0, 0xa, 0x27,
    0x58, 0x9c, 0xf2, 0x159, 0x1d1, 0x258, 0x2ed, 0x38e, 0x43a, 0x4f0,
    0x5ad, 0x670, 0x737
};

const float NOTE_FREQUENCIES[8] = {
    220.00, 246.94, 261.63, 293.66, 329.63, 349.23, 392.00, 440.00
};

/* ================== GLOBAL VARIABLES ================== */
volatile uint8_t sound_active = 1;
volatile uint8_t sine_index = 0;
volatile uint8_t current_freq_idx = 0;

/* UART2 (PC terminal) receive buffer */
volatile uint8_t uart2_rx_buffer = 0;
volatile uint8_t uart2_rx_ready = 0;

/* UART1 (US-100 sensor) receive buffer */
volatile uint8_t uart1_rx_buffer[2];  // Distance is 2 bytes
volatile uint8_t uart1_rx_index = 0;
volatile uint8_t uart1_rx_ready = 0;

/* ================== FUNCTION PROTOTYPES ================== */
void Setup_Timer(float freq);
void Button_Task(void *pvParameters);
void UART_Task(void *pvParameters);
void US100_Task(void *pvParameters);
void TIM4_IRQHandler(void);
void USART2_IRQHandler(void);
void USART1_IRQHandler(void);
void System_Init(void);
void Debug_LED_Blink(int count);
void UART2_Send_Char(uint8_t ch);
void UART2_Send_String(const char *str);
void UART1_Send_Char(uint8_t ch);
void US100_Request_Distance(void);
void US100_Request_Temperature(void);

/* ================== MAIN ================== */
int main(void) {
    System_Init();
    
    /* Create tasks */
    xTaskCreate(Button_Task, "Button", 256, NULL, 2, NULL);
    xTaskCreate(UART_Task, "UART", 256, NULL, 2, NULL);
    xTaskCreate(US100_Task, "US100", 256, NULL, 1, NULL);
    
    vTaskStartScheduler();
    
    while(1);
    return 0;
}

/* ================== SYSTEM INITIALIZATION ================== */
void System_Init(void) {
    /* Enable clocks */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOCEN | RCC_AHB2ENR_GPIOBEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;  // USART2 for PC
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;    // USART1 for US-100
    
    /* LED (PA5) */
    GPIOA->MODER &= ~GPIO_MODER_MODE5;
    GPIOA->MODER |= GPIO_MODER_MODE5_0;
    GPIOA->BSRR = GPIO_BSRR_BS5;
    
    /* DAC (PA4) */
    GPIOA->MODER |= GPIO_MODER_MODE4;
    RCC->APB1ENR1 |= RCC_APB1ENR1_DAC1EN;
    DAC->CR |= DAC_CR_EN1;
    
    /* Button (PC13) with pull-up */
    GPIOC->MODER &= ~GPIO_MODER_MODE13;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPD13_0;
    
    /* ========== USART2 Configuration (PC Terminal - 115200 baud) ========== */
    /* PA2 = TX, PA3 = RX */
    GPIOA->AFR[0] &= ~((0xF << (2 * 4)) | (0xF << (3 * 4)));
    GPIOA->AFR[0] |= (7 << (2 * 4)) | (7 << (3 * 4));  // AF7
    GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
    GPIOA->MODER |= (GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1);
    
    USART2->CR1 &= ~USART_CR1_UE;
    USART2->BRR = 35;  // 115200 baud @ 4MHz
    USART2->CR1 &= ~(USART_CR1_M | USART_CR1_PCE);
    USART2->CR2 &= ~USART_CR2_STOP;
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    USART2->CR1 |= USART_CR1_UE;
    
    /* ========== USART1 Configuration (US-100 Sensor - 9600 baud) ========== */
    /* PB6 = TX, PB7 = RX */
    GPIOB->AFR[0] &= ~((0xF << (6 * 4)) | (0xF << (7 * 4)));
    GPIOB->AFR[0] |= (7 << (6 * 4)) | (7 << (7 * 4));  // AF7
    GPIOB->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7);
    GPIOB->MODER |= (GPIO_MODER_MODE6_1 | GPIO_MODER_MODE7_1);
    
    USART1->CR1 &= ~USART_CR1_UE;
    USART1->BRR = 417;  // 9600 baud @ 4MHz (4000000 / 9600 = 416.67 ˜ 417)
    USART1->CR1 &= ~(USART_CR1_M | USART_CR1_PCE);
    USART1->CR2 &= ~USART_CR2_STOP;
    USART1->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    USART1->CR1 |= USART_CR1_UE;
    
    /* Timer Configuration */
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM4EN;
    Setup_Timer(NOTE_FREQUENCIES[0]);
    TIM4->DIER |= TIM_DIER_UIE;
    TIM4->CR1 |= TIM_CR1_CEN;
    
    /* NVIC Configuration */
    NVIC_SetPriority(TIM4_IRQn, 0);
    NVIC_SetPriority(USART2_IRQn, 6);
    NVIC_SetPriority(USART1_IRQn, 6);
    NVIC_EnableIRQ(TIM4_IRQn);
    NVIC_EnableIRQ(USART2_IRQn);
    NVIC_EnableIRQ(USART1_IRQn);
    
    Debug_LED_Blink(3);
    
    UART2_Send_String("\r\n=== Lab 4: Ultrasonic Sensor ===\r\n");
    UART2_Send_String("Commands:\r\n");
    UART2_Send_String("  a-h : Change audio frequency\r\n");
    UART2_Send_String("  p   : Get distance (inches)\r\n");
    UART2_Send_String("  t   : Get temperature (Fahrenheit)\r\n");
}

/* ================== DEBUG LED BLINK ================== */
void Debug_LED_Blink(int count) {
    for(int i = 0; i < count; i++) {
        GPIOA->BSRR = GPIO_BSRR_BS5;
        for(volatile int j = 0; j < 200000; j++);
        GPIOA->BSRR = GPIO_BSRR_BR5;
        for(volatile int j = 0; j < 200000; j++);
    }
    GPIOA->BSRR = GPIO_BSRR_BS5;
}

/* ================== UART2 HELPER FUNCTIONS (PC Terminal) ================== */
void UART2_Send_Char(uint8_t ch) {
    while(!(USART2->ISR & USART_ISR_TXE));
    USART2->TDR = ch;
    while(!(USART2->ISR & USART_ISR_TC));
}

void UART2_Send_String(const char *str) {
    while(*str) {
        UART2_Send_Char(*str++);
    }
}

/* ================== UART1 HELPER FUNCTIONS (US-100 Sensor) ================== */
void UART1_Send_Char(uint8_t ch) {
    while(!(USART1->ISR & USART_ISR_TXE));
    USART1->TDR = ch;
    while(!(USART1->ISR & USART_ISR_TC));
}

void US100_Request_Distance(void) {
    uart1_rx_index = 0;
    uart1_rx_ready = 0;
    UART1_Send_Char(0x55);  // Distance command
}

void US100_Request_Temperature(void) {
    uart1_rx_index = 0;
    uart1_rx_ready = 0;
    UART1_Send_Char(0x50);  // Temperature command
}

/* ================== TIMER SETUP ================== */
void Setup_Timer(float freq) {
    TIM4->CR1 &= ~TIM_CR1_CEN;
    uint32_t arr = (uint32_t)(4000000.0f / (freq * 64.0f)) - 1;
    if(arr < 2) arr = 2;
    if(arr > 65535) arr = 65535;
    TIM4->PSC = 0;
    TIM4->ARR = arr;
    TIM4->EGR |= TIM_EGR_UG;
    TIM4->SR = 0;
    TIM4->CR1 |= TIM_CR1_CEN;
}

/* ================== BUTTON TASK ================== */
void Button_Task(void *pvParameters) {
    uint8_t last_button_state = 1;
    
    for(;;) {
        uint8_t current_button_state = (GPIOC->IDR & GPIO_IDR_ID13) ? 1 : 0;
        
        if(current_button_state == 0 && last_button_state == 1) {
            vTaskDelay(pdMS_TO_TICKS(50));
            
            if((GPIOC->IDR & GPIO_IDR_ID13) == 0) {
                sound_active = !sound_active;
                
                if(sound_active) {
                    GPIOA->BSRR = GPIO_BSRR_BS5;
                    UART2_Send_String("Sound: ON\r\n");
                } else {
                    GPIOA->BSRR = GPIO_BSRR_BR5;
                    UART2_Send_String("Sound: OFF\r\n");
                }
                
                while((GPIOC->IDR & GPIO_IDR_ID13) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
            }
        }
        
        last_button_state = current_button_state;
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

/* ================== UART TASK (PC Terminal) ================== */
void UART_Task(void *pvParameters) {
    uint8_t received_char;
    
    UART2_Send_String("UART Task Started\r\n");
    
    for(;;) {
        if(uart2_rx_ready) {
            received_char = uart2_rx_buffer;
            uart2_rx_ready = 0;
            
            /* Process musical notes (a-h) */
            if(received_char >= 'a' && received_char <= 'h') {
                current_freq_idx = received_char - 'a';
                Setup_Timer(NOTE_FREQUENCIES[current_freq_idx]);
                
                UART2_Send_String("Note: ");
                UART2_Send_Char(received_char);
                UART2_Send_String("\r\n");
            }
            /* Process proximity sensor commands (p, t) */
            else if(received_char == 'p') {
                UART2_Send_String("Distance request...\r\n");
                US100_Request_Distance();
            }
            else if(received_char == 't') {
                UART2_Send_String("Temperature request...\r\n");
                US100_Request_Temperature();
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* ================== US-100 SENSOR TASK ================== */
void US100_Task(void *pvParameters) {
    uint16_t distance_mm;
    uint16_t distance_inches;
    int8_t temp_c;
    int temp_f;
    
    for(;;) {
        if(uart1_rx_ready) {
            uart1_rx_ready = 0;
            
            /* Check what type of response we got */
            if(uart1_rx_buffer[0] == 0xFF && uart1_rx_buffer[1] == 0xFF) {
                /* Error or out of range */
                UART2_Send_String("Sensor: Out of range\r\n");
            }
            else {
                /* Calculate distance (2 bytes = 16-bit value in mm) */
                distance_mm = (uart1_rx_buffer[0] << 8) | uart1_rx_buffer[1];
                
                /* Check if this is distance or temperature */
                if(distance_mm < 4500) {  // Valid distance range
                    /* Convert mm to inches (1 inch = 25.4 mm) */
                    distance_inches = (uint16_t)(distance_mm / 25.4f);
                    
                    UART2_Send_String("Distance: ");
                    UART2_Send_Char('0' + (distance_inches / 100) % 10);
                    UART2_Send_Char('0' + (distance_inches / 10) % 10);
                    UART2_Send_Char('0' + distance_inches % 10);
                    UART2_Send_String(" inches\r\n");
                }
                else {  // Temperature reading
                    /* Temperature is in Celsius (single byte, but sent as 2 bytes) */
                    temp_c = (int8_t)uart1_rx_buffer[1];
                    
                    /* Convert to Fahrenheit */
                    temp_f = (int)((temp_c * 9.0f / 5.0f) + 32);
                    
                    UART2_Send_String("Temperature: ");
                    if(temp_f < 0) {
                        UART2_Send_Char('-');
                        temp_f = -temp_f;
                    }
                    UART2_Send_Char('0' + (temp_f / 10) % 10);
                    UART2_Send_Char('0' + temp_f % 10);
                    UART2_Send_String(" deg F\r\n");
                }
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(50));  // Small delay
    }
}

/* ================== TIMER INTERRUPT ================== */
void TIM4_IRQHandler(void) {
    if(TIM4->SR & TIM_SR_UIF) {
        TIM4->SR &= ~TIM_SR_UIF;
        
        if(sound_active) {
            DAC->DHR12R1 = SINE_WAVE[sine_index];
            sine_index = (sine_index + 1) & 0x3F;
        } else {
            DAC->DHR12R1 = 0x800;
        }
    }
}

/* ================== USART2 INTERRUPT (PC Terminal) ================== */
void USART2_IRQHandler(void) {
    if(USART2->ISR & USART_ISR_RXNE) {
        uint8_t ch = USART2->RDR;
        uart2_rx_buffer = ch;
        uart2_rx_ready = 1;
    }
}

/* ================== USART1 INTERRUPT (US-100 Sensor) ================== */
void USART1_IRQHandler(void) {
    if(USART1->ISR & USART_ISR_RXNE) {
        uart1_rx_buffer[uart1_rx_index++] = USART1->RDR;
        
        /* US-100 sends 2 bytes for both distance and temperature */
        if(uart1_rx_index >= 2) {
            uart1_rx_index = 0;
            uart1_rx_ready = 1;
        }
    }
}
