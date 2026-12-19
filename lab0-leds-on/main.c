#define  STACK_SIZE        0x00020000
#define  STACK_END_ADDR    0x20000000
#define  STACK_START_ADDR  (STACK_END_ADDR + STACK_SIZE)

#define  RCC_AHB1ENR  ((volatile unsigned long *)0x40023830)
#define  GPIOD_ODR    ((volatile unsigned long *)0x40020C14)
#define  GPIOD_MODER  ((volatile unsigned long *)0x40020C00)

typedef void (*handler)(void);

void base_handler(void);
void wait(unsigned long);

__attribute__((section(".vectors"), used))
static const handler vectors[2] = {
    (handler)STACK_START_ADDR,
    base_handler
};

void base_handler(void) {
    *RCC_AHB1ENR |= 1UL << 3;
    *GPIOD_MODER |= 1UL << 24  /* pd12 */
                 |  1UL << 26  /* pd13 */
                 |  1UL << 28  /* pd14 */
                 |  1UL << 30; /* pd15 */

    do {
        *GPIOD_ODR |= 1UL << 12;
        wait(1800000);
        *GPIOD_ODR |= 1UL << 13;
        wait(1800000);
        *GPIOD_ODR |= 1UL << 14;
        wait(1800000);
        *GPIOD_ODR |= 1UL << 15;
        wait(1800000);

        *GPIOD_ODR &= ~(1UL << 12);
        wait(1800000);
        *GPIOD_ODR &= ~(1UL << 13);
        wait(1800000);
        *GPIOD_ODR &= ~(1UL << 14);
        wait(1800000);
        *GPIOD_ODR &= ~(1UL << 15);
        wait(1800000);
   } while (1);
}

void wait(unsigned long ops) {
    volatile unsigned long i;
    for (i = 0; i < ops; i++)
        ;
}
