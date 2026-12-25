#include "stm32f4xx_hal.h"
#include "MY_LIS3DSH.h"

#define TILT 300.0f /* mg, about 17 degrees */

#define GREEN GPIO_PIN_12
#define ORANGE GPIO_PIN_13
#define RED GPIO_PIN_14
#define BLUE GPIO_PIN_15
#define ALL_LEDS (GREEN | ORANGE | RED | BLUE)

SPI_HandleTypeDef hspi1;
volatile int drdy;

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

void HAL_GPIO_EXTI_Callback(unsigned short pin)
{
    if (pin == GPIO_PIN_0)
        drdy = 1;
}

int main(void)
{
    GPIO_InitTypeDef gpio;
    LIS3DSH_InitTypeDef acc;
    LIS3DSH_DataScaled data;
    unsigned short leds;

    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();

    gpio.Pin = ALL_LEDS;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOD, &gpio);

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
    gpio.Pin = GPIO_PIN_3;
    HAL_GPIO_Init(GPIOE, &gpio);

    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    HAL_GPIO_Init(GPIOE, &gpio);

    gpio.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &gpio);

    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
    hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7; /* reset value, CRC is off */
    HAL_SPI_Init(&hspi1);

    acc.dataRate = LIS3DSH_DATARATE_25;
    acc.fullScale = LIS3DSH_FULLSCALE_4;
    acc.antiAliasingBW = LIS3DSH_FILTER_BW_50;
    acc.enableAxes = LIS3DSH_XYZ_ENABLE;
    acc.interruptEnable = true;
    LIS3DSH_Init(&hspi1, &acc);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0); /* above SysTick */
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    drdy = 1;

    for (;;) {
        if (!drdy)
            continue;
        drdy = 0;
        data = LIS3DSH_GetDataScaled();

        leds = 0;
        if (data.x > TILT)
            leds |= RED;
        if (data.x < -TILT)
            leds |= GREEN;
        if (data.y < -TILT)
            leds |= BLUE;
        if (data.y > TILT)
            leds |= ORANGE;

        HAL_GPIO_WritePin(GPIOD, ALL_LEDS & ~leds, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, leds, GPIO_PIN_SET);
    }
}
