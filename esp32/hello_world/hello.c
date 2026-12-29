/* hello_world — teste minimo do pipeline bare-metal ESP32-S3:
 * crt0 (stack + .bss) + linker script (flash/DRAM) + esptool elf2image.
 * Escreve na UART0 (0x60000000) via registradores crus; o boot ROM ja
 * roteou os pinos TX/RX da UART0. Se isto imprimir, a build esta ok. */
#include <stdint.h>

#define UART0_BASE 0x60000000u
#define UART_FIFO  (*(volatile uint32_t *)(UART0_BASE + 0x00))
#define UART_CLK_DIV (*(volatile uint32_t *)(UART0_BASE + 0x14))
#define UART_STATUS (*(volatile uint32_t *)(UART0_BASE + 0x1C))
#define UART_CONF0 (*(volatile uint32_t *)(UART0_BASE + 0x20))

#define UART_TXFIFO_RST (1u << 18)
#define UART_TXFIFO_CNT_MASK 0x3FFu

static void uart_putc(char c)
{
    while ((UART_STATUS & (UART_TXFIFO_CNT_MASK << 16)) >= 128u) {
        /* espera o FIFO esvaziar */
    }
    UART_FIFO = (uint32_t)(uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s++);
    }
}

int main(void)
{
    /* 115200 baud: APB 80 MHz / (694 + 7/16) = 115192 */
    UART_CLK_DIV = 694u | (7u << 20);
    UART_CONF0 |= UART_TXFIFO_RST;
    UART_CONF0 &= ~UART_TXFIFO_RST;

    uart_puts("Hello, ESP32-S3! bare-metal build OK.\r\n");
    uart_puts("Looping: ");
    for (int i = 1;; i++) {
        uart_putc((char)('0' + (i % 10)));
        uart_putc(' ');
        for (volatile int k = 0; k < 200000; k++) { /* delay */ }
    }
    return 0;
}
