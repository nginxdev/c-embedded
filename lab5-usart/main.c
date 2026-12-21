#include <string.h>
#include "stm32f4xx_hal.h"

#define BOD 19200
#define ALL_LEDS (GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)
#define INFO_MSG "1 green, 2 orange, 3 red, 4 blue, 5 all on, 6 all off\r\n"

UART_HandleTypeDef huart2;
unsigned char rx; 
volatile int cmd = -1;

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void USART2_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    cmd = rx;
    HAL_UART_Receive_IT(huart, &rx, 1);
}

void send(const char *s)
{
    HAL_UART_Transmit(&huart2, (unsigned char *)s, strlen(s), HAL_MAX_DELAY);
}

void toggle(unsigned short pin, const char *name)
{
    HAL_GPIO_TogglePin(GPIOD, pin);
    send(name);
    send(HAL_GPIO_ReadPin(GPIOD, pin) ? " ON\r\n" : " OFF\r\n");
}

int main(void)
{
    GPIO_InitTypeDef gpio;
    int c;

    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    gpio.Pin = ALL_LEDS;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOD, &gpio);

    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3; /* PA2 TX, PA3 RX */
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart2.Instance = USART2;
    huart2.Init.BaudRate = BOD;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);

    HAL_NVIC_SetPriority(USART2_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);

    send(INFO_MSG);
    HAL_UART_Receive_IT(&huart2, &rx, 1);

    for (;;) {
        c = cmd;
        if (c < 0)
            continue;

        cmd = -1;

        switch (c) {
        case '1':
            toggle(GPIO_PIN_12, "GREEN");
            break;
        case '2':
            toggle(GPIO_PIN_13, "ORANGE");
            break;
        case '3':
            toggle(GPIO_PIN_14, "RED");
            break;
        case '4':
            toggle(GPIO_PIN_15, "BLUE");
            break;
        case '5':
            HAL_GPIO_WritePin(GPIOD, ALL_LEDS, GPIO_PIN_SET);
            send("ALL ON\r\n");
            break;
        case '6':
            HAL_GPIO_WritePin(GPIOD, ALL_LEDS, GPIO_PIN_RESET);
            send("ALL OFF\r\n");
            break;
        default:
            send(INFO_MSG);
        }
    }
}
