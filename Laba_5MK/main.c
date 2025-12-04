#include <stdint.h>

// Базовые адреса периферии (для STM32F103C8)
#define PERIPH_BASE     0x40000000U
#define APB1PERIPH_BASE PERIPH_BASE
#define APB2PERIPH_BASE (PERIPH_BASE + 0x10000U)
#define AHBPERIPH_BASE  (PERIPH_BASE + 0x20000U)

// RCC (Reset and Clock Control)
#define RCC_BASE        (AHBPERIPH_BASE + 0x1000U)
#define RCC_APB2ENR     *(volatile uint32_t*)(RCC_BASE + 0x18U)
#define RCC_APB1ENR     *(volatile uint32_t*)(RCC_BASE + 0x1CU)

// GPIO C
#define GPIOC_BASE      (APB2PERIPH_BASE + 0x1000U)
#define GPIOC_CRH       *(volatile uint32_t*)(GPIOC_BASE + 0x04U)
#define GPIOC_ODR       *(volatile uint32_t*)(GPIOC_BASE + 0x0CU)
#define GPIOC_BSRR      *(volatile uint32_t*)(GPIOC_BASE + 0x10U)
#define GPIOC_BRR       *(volatile uint32_t*)(GPIOC_BASE + 0x14U)

// TIM2 (таймер 2)
#define TIM2_BASE       (APB1PERIPH_BASE + 0x0000U)
#define TIM2_CR1        *(volatile uint32_t*)(TIM2_BASE + 0x00U)
#define TIM2_PSC        *(volatile uint32_t*)(TIM2_BASE + 0x28U)
#define TIM2_ARR        *(volatile uint32_t*)(TIM2_BASE + 0x2CU)
#define TIM2_DIER       *(volatile uint32_t*)(TIM2_BASE + 0x0CU)
#define TIM2_SR         *(volatile uint32_t*)(TIM2_BASE + 0x10U)
#define TIM2_EGR        *(volatile uint32_t*)(TIM2_BASE + 0x14U)

// NVIC
#define NVIC_ISER0      *(volatile uint32_t*)0xE000E100U

// Битовые маски
#define RCC_APB2ENR_IOPCEN  (1 << 4)
#define RCC_APB1ENR_TIM2EN  (1 << 0)

#define GPIO_CRH_MODE13_0   (1 << 20)
#define GPIO_CRH_MODE13_1   (1 << 21)
#define GPIO_CRH_CNF13_0    (1 << 22)
#define GPIO_CRH_CNF13_1    (1 << 23)

#define TIM_CR1_CEN     (1 << 0)
#define TIM_DIER_UIE    (1 << 0)
#define TIM_SR_UIF      (1 << 0)

#define TIM2_IRQn       28
#define LED_PIN         13
#define BUTTON_PIN      0

// Прототипы функций
void SystemInit(void);
void GPIO_Init(void);
void TIM2_Init(void);
void TIM2_IRQHandler(void) __attribute__((interrupt));

// Флаг для кнопки
volatile uint8_t button_pressed = 0;
volatile uint32_t blink_speed = 1000; // начальная скорость мигания

int main(void) {
    SystemInit();
    GPIO_Init();
    TIM2_Init();
    
    while(1) {
        // Опрос кнопки (PA0) - здесь имитация для примера
        // В реальной программе нужно настроить PA0 как вход и опрашивать его
        if(button_pressed) {
            button_pressed = 0;
            
            // Изменение предделителя таймера по заданию
            TIM2_PSC = TIM2_PSC << 1;
            if(TIM2_PSC > 65535) {
                TIM2_PSC = 65535;
            }
            
            // Альтернативно можно использовать сдвиг вправо
            // TIM2_PSC = TIM2_PSC >> 1;
            // if(TIM2_PSC == 0) {
            //     TIM2_PSC = 1;
            // }
        }
    }
}

void SystemInit(void) {
    // Включение тактирования порта C и таймера 2
    RCC_APB2ENR |= RCC_APB2ENR_IOPCEN;
    RCC_APB1ENR |= RCC_APB1ENR_TIM2EN;
}

void GPIO_Init(void) {
    // Настройка PC13 как выход Push-Pull, скорость 2 MHz
    GPIOC_CRH &= ~(GPIO_CRH_CNF13_0 | GPIO_CRH_CNF13_1 | GPIO_CRH_MODE13_1);
    GPIOC_CRH |= GPIO_CRH_MODE13_0;
    
    // Изначально выключаем светодиод
    GPIOC_ODR |= (1 << LED_PIN);
}

void TIM2_Init(void) {
    // Сброс таймера (опционально)
    RCC_APB1ENR |= RCC_APB1ENR_TIM2EN;
    
    // Настройка предделителя и автосброса
    TIM2_PSC = 7999;  // При 8MHz частоте SYSCLK: 8MHz/(7999+1) = 1kHz
    TIM2_ARR = blink_speed - 1;  // Частота мигания: 1Hz (1000 мс)
    
    // Включение прерывания по переполнению
    TIM2_DIER |= TIM_DIER_UIE;
    
    // Включение прерывания в NVIC
    NVIC_ISER0 |= (1 << TIM2_IRQn);
    
    // Генерация события обновления для загрузки значений PSC и ARR
    TIM2_EGR |= (1 << 0);
    
    // Включение таймера
    TIM2_CR1 |= TIM_CR1_CEN;
}

// Обработчик прерывания таймера 2
void TIM2_IRQHandler(void) {
    if(TIM2_SR & TIM_SR_UIF) {
        // Переключение состояния светодиода на PC13
        if(GPIOC_ODR & (1 << LED_PIN)) {
            GPIOC_BRR = (1 << LED_PIN);  // Включить светодиод (активный низкий)
        } else {
            GPIOC_BSRR = (1 << LED_PIN); // Выключить светодиод
        }
        
        // Сброс флага прерывания
        TIM2_SR &= ~TIM_SR_UIF;
    }
}