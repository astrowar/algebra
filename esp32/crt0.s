/* crt0 para ESP32-S3 bare-metal: seta a stack, zera .bss e chama main.
 * O boot ROM carrega .data (flash -> DRAM) antes de saltar para _start. */
    .section .text._start, "ax"
    .global _start
    .type _start, @function
_start:
    movi    sp, 0x3C07FFF0            /* topo da DRAM - 16 */
    movi    a2, _bss_start
    movi    a3, _bss_end
1:  bltu    a2, a3, 2f
    j       3f
2:  s32i    a0, a2, 0                  /* a0 = 0 (zero register) */
    addi    a2, a2, 4
    j       1b
3:  call8   main
4:  j       4b
    .size _start, .-_start
