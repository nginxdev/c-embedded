#include "stm32f4xx_hal.h"

#define PERIOD 5634 /* 16 MHz / 5634 = 2.84 kHz */

static TIM_HandleTypeDef htim4;

void SysTick_Handler(void)
{
    HAL_IncTick();
}

int main(void)
{
    static const unsigned long channels[] = {
        TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
    };
    static const unsigned long duty[] = { 72, 24, 18, 50 }; /* PD12..PD15, % */
    GPIO_InitTypeDef gpio;
    TIM_OC_InitTypeDef oc;
    int i;

    HAL_Init();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(GPIOD, &gpio);

    htim4.Instance = TIM4;
    htim4.Init.Prescaler = 0;
    htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim4.Init.Period = PERIOD - 1;
    htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim4);

    oc.OCMode = TIM_OCMODE_PWM1;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    oc.OCIdleState = TIM_OCIDLESTATE_RESET;
    oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;

    for (i = 0; i < 4; i++) {
        oc.Pulse = PERIOD * duty[i] / 100; /* percent */
        HAL_TIM_PWM_ConfigChannel(&htim4, &oc, channels[i]);
        HAL_TIM_PWM_Start(&htim4, channels[i]);
    }

    for (;;)
        ;
}
