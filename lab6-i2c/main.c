#include "stm32f4xx_hal.h"

#define CODEC 0x94      /* CS43L22 I2C address, write */
#define BEEP_FREQ 0x1C
#define BEEP_VOL 0x1D
#define BEEP_CONF 0x1E
#define BEEP_ON 0xC0    /* continuous mode */
#define BEEP_OFF 0x00
#define QUARTER 500     /* ms */
#define GAP 40          /* ms of silence between notes */
#define REPEATS 3

enum note {
    C4,  /* 260.87 Hz */
    C5,  /* 521.74 Hz */
    D5,  /* 585.37 Hz */
    E5,  /* 666.67 Hz */
    F5,  /* 705.88 Hz */
    G5,  /* 774.19 Hz */
    A5,  /* 888.89 Hz */
    B5,  /* 1000.00 Hz */
    C6,  /* 1043.48 Hz */
    D6,  /* 1200.00 Hz */
    E6,  /* 1333.33 Hz */
    F6,  /* 1411.76 Hz */
    G6,  /* 1600.00 Hz */
    A6,  /* 1714.29 Hz */
    B6,  /* 2000.00 Hz */
    C7   /* 2181.82 Hz */
};

struct tone {
    enum note note;
    unsigned short ms;
};

/* Imperial March, J. Williams, A minor, G#5 replaced by G5 */
const struct tone melody[] = {
    {A5, QUARTER}, {A5, QUARTER}, {A5, QUARTER},
    {F5, QUARTER * 3 / 4}, {C6, QUARTER / 4},
    {A5, QUARTER}, {F5, QUARTER * 3 / 4}, {C6, QUARTER / 4}, {A5, QUARTER * 2},
    {E6, QUARTER}, {E6, QUARTER}, {E6, QUARTER},
    {F6, QUARTER * 3 / 4}, {C6, QUARTER / 4},
    {G5, QUARTER}, {F5, QUARTER * 3 / 4}, {C6, QUARTER / 4}, {A5, QUARTER * 2}
};

/* register, value: datasheet init sequence, then course example settings */
const unsigned char codec_init[][2] = {
    {0x02, 0x01}, /* power down */
    {0x00, 0x99}, /* required init sequence, datasheet 4.11 */
    {0x47, 0x80},
    {0x32, 0xFF},
    {0x32, 0x7F},
    {0x00, 0x00},
    {0x04, 0xAF}, /* headphones on, speaker off */
    {0x0D, 0x70}, /* headphone gain */
    {0x05, 0x81}, /* clock auto detect */
    {0x06, 0x07}, /* I2S slave, 16 bit */
    {0x0A, 0x00}, /* no soft ramp and zero cross */
    {0x27, 0x00}, /* limiter off */
    {0x1A, 0x0A}, /* PCM volume A, +5 dB */
    {0x1B, 0x0A}, /* PCM volume B, +5 dB */
    {0x1F, 0x0F}, /* tone control */
    {BEEP_VOL, 0x00}, /* beep -6 dB, off time unused */
    {0x02, 0x9E}  /* power up */
};

I2C_HandleTypeDef hi2c1;
I2S_HandleTypeDef hi2s3;
DMA_HandleTypeDef hdma;
unsigned short silence[100];

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void codec_write(unsigned char reg, unsigned char val)
{
    HAL_I2C_Mem_Write(&hi2c1, CODEC, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, 10);
}

int main(void)
{
    GPIO_InitTypeDef gpio;
    RCC_PeriphCLKInitTypeDef clk;
    unsigned int i, n;

    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_SPI3_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_4;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0;
    HAL_GPIO_Init(GPIOD, &gpio);

    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &gpio);

    gpio.Pin = GPIO_PIN_7 | GPIO_PIN_10 | GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF6_SPI3;
    HAL_GPIO_Init(GPIOC, &gpio);
    gpio.Pin = GPIO_PIN_4;
    HAL_GPIO_Init(GPIOA, &gpio);

    clk.PeriphClockSelection = RCC_PERIPHCLK_I2S;
    clk.PLLI2S.PLLI2SN = 258; /* 1 MHz * 258 / 3 = 86 MHz for 48 kHz */
    clk.PLLI2S.PLLI2SR = 3;
    HAL_RCCEx_PeriphCLKConfig(&clk);

    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);

    hdma.Instance = DMA1_Stream5;
    hdma.Init.Channel = DMA_CHANNEL_0;
    hdma.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma.Init.MemInc = DMA_MINC_ENABLE;
    hdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma.Init.Mode = DMA_CIRCULAR;
    hdma.Init.Priority = DMA_PRIORITY_LOW;
    hdma.Init.FIFOMode = DMA_FIFOMODE_ENABLE;
    hdma.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
    hdma.Init.MemBurst = DMA_MBURST_SINGLE;
    hdma.Init.PeriphBurst = DMA_PBURST_SINGLE;
    HAL_DMA_Init(&hdma);
    __HAL_LINKDMA(&hi2s3, hdmatx, hdma);

    hi2s3.Instance = SPI3;
    hi2s3.Init.Mode = I2S_MODE_MASTER_TX;
    hi2s3.Init.Standard = I2S_STANDARD_PHILIPS;
    hi2s3.Init.DataFormat = I2S_DATAFORMAT_16B;
    hi2s3.Init.MCLKOutput = I2S_MCLKOUTPUT_ENABLE;
    hi2s3.Init.AudioFreq = I2S_AUDIOFREQ_48K;
    hi2s3.Init.CPOL = I2S_CPOL_LOW;
    hi2s3.Init.ClockSource = I2S_CLOCK_PLL;
    hi2s3.Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;
    HAL_I2S_Init(&hi2s3);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_SET);
    for (i = 0; i < sizeof(codec_init) / sizeof(codec_init[0]); i++)
        codec_write(codec_init[i][0], codec_init[i][1]);

    HAL_I2S_Transmit_DMA(&hi2s3, silence, sizeof(silence) / sizeof(silence[0]));

    for (n = 0; n < REPEATS; n++) {
        for (i = 0; i < sizeof(melody) / sizeof(melody[0]); i++) {
            codec_write(BEEP_FREQ, melody[i].note << 4);
            codec_write(BEEP_CONF, BEEP_ON);
            HAL_Delay(melody[i].ms - GAP);
            codec_write(BEEP_CONF, BEEP_OFF);
            HAL_Delay(GAP);
        }
        HAL_Delay(QUARTER * 2);
    }

    for (;;)
        ;
}
