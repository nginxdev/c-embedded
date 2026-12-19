#include "stm32f4xx_hal.h"

#define STEP_MS 1000
#define DEBOUNCE_MS 200 /* ignore press shorter than it */ 

volatile int mode = 0;
const unsigned short leds[] = {
    GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15
};

void led_algorithm1(void);
void led_algorithm2(void);
void led_algorithm3(void);
void led_algorithm4(void);

void (* const algorithms[])(void) = {
    led_algorithm1, led_algorithm2, led_algorithm3, led_algorithm4
};

void SysTick_Handler(void) {
    HAL_IncTick();
}

void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

void HAL_GPIO_EXTI_Callback(unsigned short pin) {
    static unsigned long last;
    unsigned long now = HAL_GetTick();

    if (pin == GPIO_PIN_0 && now - last >= DEBOUNCE_MS) {
        mode = (mode + 1) % 4;
        last = now;
    }
}

int pause(unsigned long ms, int m) {
    unsigned long start = HAL_GetTick();

    while (HAL_GetTick() - start < ms) {
        if (mode != m)
            return 0;
    }

    return 1;
}

void turnoff_leds(void) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 
        | GPIO_PIN_13 
        | GPIO_PIN_14 
        | GPIO_PIN_15, 
        GPIO_PIN_RESET);
}

int main(void) {
    GPIO_InitTypeDef gpio;

    HAL_Init();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOD, &gpio);

    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_IT_RISING;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);

    for (;;) {
        algorithms[mode]();
    }
}

void led_algorithm1(void) {
    int i, m = 0;

    turnoff_leds();

    for (i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_SET);
        if (!pause(STEP_MS, m))
            return;
    }

    for (i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_RESET);
        if (!pause(STEP_MS, m))
            return;
    }
}

void led_algorithm2(void) {
    int i, m = 1;

    turnoff_leds();

    for (i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_SET);
        if (!pause(STEP_MS, m))
            return;
    }

    for (i = 3; i >= 0; i--) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_RESET);
        if (!pause(STEP_MS, m))
            return;
    }
}

void led_algorithm3(void) {
    int i, m = 2;

    turnoff_leds();

    for (i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_SET);
        if (!pause(STEP_MS, m))
            return;

        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_RESET);
        if (!pause(STEP_MS, m))
            return;
    }
}

void led_algorithm4(void) {
    int i, m = 3;

    turnoff_leds();

    for (i = 0; i < 3; i++) {
        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOD, leds[i+1], GPIO_PIN_SET);
        if (!pause(STEP_MS, m))
            return;

        HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, leds[i+1], GPIO_PIN_RESET);
        if (!pause(STEP_MS, m))
            return;
    }
    
}
