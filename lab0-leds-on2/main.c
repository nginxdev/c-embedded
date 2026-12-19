#include "stm32f4xx_hal.h"

#define STEP_MS 1000

void SysTick_Handler(void) {
    HAL_IncTick();
}

int main(void) {
    static const unsigned short leds[] = {
        GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15
    };
    GPIO_InitTypeDef gpio;
    int i;

    HAL_Init();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOD, &gpio);

    for (;;) {
        for (i = 0; i < 4; i++) {
            HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_SET);
            HAL_Delay(STEP_MS);
        }

        for (i = 0; i < 4; i++) {
            HAL_GPIO_WritePin(GPIOD, leds[i], GPIO_PIN_RESET);
            HAL_Delay(STEP_MS);
        }
    }
}
