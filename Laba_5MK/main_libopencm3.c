#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/cm3/nvic.h>

// Константы
#define LED_PORT        GPIOC
#define LED_PIN         GPIO13
#define BUTTON_PORT     GPIOA
#define BUTTON_PIN      GPIO0

#define PRESCALER_MIN   100
#define PRESCALER_MAX   64000
#define AUTO_RELOAD     1000

// Глобальные переменные
static volatile uint32_t timer_prescaler = 7999;
static volatile uint8_t button_was_pressed = 0;

// Инициализация GPIO
static void gpio_setup(void) {
    // Включение тактирования портов A и C
    rcc_periph_clock_enable(RCC_GPIOC);
    rcc_periph_clock_enable(RCC_GPIOA);
    
    // Настройка PC13 (LED) как выход Push-Pull
    gpio_set_mode(LED_PORT, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, LED_PIN);
    
    // Настройка PA0 (Button) как вход с подтяжкой к питанию
    gpio_set_mode(BUTTON_PORT, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PULL_UPDOWN, BUTTON_PIN);
    gpio_set(BUTTON_PORT, BUTTON_PIN); // Включение подтяжки к VCC
    
    // Изначально выключаем светодиод (активный низкий)
    gpio_set(LED_PORT, LED_PIN);
}

// Инициализация таймера 2
static void timer_setup(void) {
    // Включение тактирования TIM2
    rcc_periph_clock_enable(RCC_TIM2);
    
    // Сброс таймера в состояние по умолчанию
    timer_reset(TIM2);
    
    // Настройка таймера
    timer_set_prescaler(TIM2, timer_prescaler);
    timer_set_period(TIM2, AUTO_RELOAD);
    
    // Настройка направления счета (вверх)
    timer_set_counter(TIM2, 0);
    timer_set_clock_division(TIM2, 0);
    
    // Включение прерывания по обновлению
    timer_enable_irq(TIM2, TIM_DIER_UIE);
    
    // Включение прерывания в NVIC
    nvic_enable_irq(NVIC_TIM2_IRQ);
    
    // Генерация события обновления для загрузки значений
    timer_generate_event(TIM2, TIM_EGR_UG);
    
    // Включение таймера
    timer_enable_counter(TIM2);
}

// Обработчик прерывания таймера 2
void tim2_isr(void) {
    if (timer_get_flag(TIM2, TIM_SR_UIF)) {
        // Очистка флага прерывания
        timer_clear_flag(TIM2, TIM_SR_UIF);
        
        // Переключение светодиода
        if (gpio_get(LED_PORT, LED_PIN)) {
            gpio_clear(LED_PORT, LED_PIN); // Включить
        } else {
            gpio_set(LED_PORT, LED_PIN);   // Выключить
        }
    }
}

// Функция опроса кнопки
static void check_button(void) {
    static uint32_t last_debounce_time = 0;
    static uint8_t last_button_state = 1;
    static uint8_t button_state = 1;
    
    uint8_t reading = gpio_get(BUTTON_PORT, BUTTON_PIN);
    
    // Простая защита от дребезга
    if (reading != last_button_state) {
        last_debounce_time = timer_get_counter(TIM2);
    }
    
    if ((timer_get_counter(TIM2) - last_debounce_time) > 50) {
        if (reading != button_state) {
            button_state = reading;
            
            // Если кнопка нажата (активный низкий)
            if (button_state == 0) {
                button_was_pressed = 1;
            }
        }
    }
    
    last_button_state = reading;
}

int main(void) {
    // Настройка системного тактирования
    rcc_clock_setup_in_hse_8mhz_out_72mhz();
    
    // Инициализация периферии
    gpio_setup();
    timer_setup();
    
    while (1) {
        // Опрос кнопки
        check_button();
        
        // Обработка нажатия кнопки
        if (button_was_pressed) {
            button_was_pressed = 0;
            
            // Изменение предделителя таймера по заданию
            // Вариант 1: сдвиг влево (увеличение)
            timer_prescaler = timer_prescaler << 1;
            if (timer_prescaler > PRESCALER_MAX) {
                timer_prescaler = PRESCALER_MAX;
            }
            
            // Применение нового предделителя
            timer_set_prescaler(TIM2, timer_prescaler);
            timer_generate_event(TIM2, TIM_EGR_UG);
            
            // Вариант 2: сдвиг вправо (уменьшение) - закомментирован
            /*
            timer_prescaler = timer_prescaler >> 1;
            if (timer_prescaler < PRESCALER_MIN) {
                timer_prescaler = PRESCALER_MIN;
            }
            timer_set_prescaler(TIM2, timer_prescaler);
            timer_generate_event(TIM2, TIM_EGR_UG);
            */
        }
    }
    
    return 0;
}