/* ESP32-S3 linker script (bare-metal, sem ESP-IDF/Arduino).
 * Flash XIP em 0x42000000 (codigo + rodata + .data em LMA), DRAM interna
 * em 0x3C000000 (.data VMA, .bss, stack). O boot ROM carrega cada segmento
 * para o seu endereco de VMA; o crt0 (esp32/crt0.s) zera .bss e seta a stack. */
ENTRY(_start)
__stack = 0x3C080000;

MEMORY
{
  flash_seg (RX) : ORIGIN = 0x42000000, LENGTH = 0x200000
  dram_seg  (RW) : ORIGIN = 0x3C000000, LENGTH = 0x80000
}

SECTIONS
{
  /* TODO O FLASH numa UNICA secao de saida: se separadas (.init, .text,
   * .rodata, ...), o gap de alinhamento entre secoes faz o esptool emitir
   * DOIS+ segmentos IROM, e o boot ROM mapeia so o ultimo (o _start cai
   * em flash nao mapeada -> IllegalInstruction). Dentro de uma secao o
   * padding vira dado do segmento, nao um split. */
  .text :
  {
    KEEP(*(.init))
    KEEP(*(.preinit_array))
    *(.text .text.* .literal .literal.* .gnu.linkonce.t.* .gnu.linkonce.l.*)
    KEEP(*(.text.startup))
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    /* .gcc_except_table* espalhadas em secoes de 4-12 B: o esptool recusa
     * secoes separadas no mesmo bloco de 64 KB de flash; mesclar aqui. */
    *(.gcc_except_table .gcc_except_table.*)
    KEEP(*(.eh_frame))
    __init_array_start = .;
    KEEP(*(.init_array))
    __init_array_end = .;
    KEEP(*(.fini_array))
    KEEP(*(.ctors))
    KEEP(*(.dtors))
    /* Preenche o segmento IROM ate a proxima fronteira de 64 KB: o
     * bootloader mapeia o flash por paginas de 64 KB (mmu_hal_map_region
     * exige endereco/tamanho alinhados) e aborta em imagens cujo IROM
     * nao preenche uma pagina inteira. Padding real (PROGBITS) vira
     * dado do segmento, nao um split. */
    . = ALIGN(0x10000);
  } > flash_seg

  /* Gap de 64 KB: o esptool recusa segmentos de flash no mesmo bloco de
   * 64 KB (o boot ROM carrega por bloco de mapeamento). _data_load ancora
   * o LMA de .data na proxima fronteira de 64 KB apos o codigo. */
  _data_load = ALIGN(0x10000);

  .data : AT(_data_load)
  {
    _data_start = .;
    *(.data .data.* .gnu.linkonce.d.*)
    *(.data1)
    *(.sdata .sdata.*)
    _data_end = .;
  } > dram_seg

  .bss (NOLOAD) :
  {
    _bss_start = .;
    *(.bss .bss.* .gnu.linkonce.b.*)
    *(COMMON)
    _bss_end = .;
  } > dram_seg

  .stack (NOLOAD) :
  {
    . = ALIGN(16);
    _stack_top = .;
  } > dram_seg

  end = _bss_end;

  /DISCARD/ :
  {
    *(.comment)
    *(.note*)
    *(.eh_frame_hdr)
    /* Seções .xt.lit e .xt.prop: metadados Xtensa (debug); sem descarte
     * o linker as coloca como orfas em 0x00000000 e o esptool as emite
     * como segmentos PADDING em endereco 0 - o boot ROM tentaria carregar. */
    *(.xt.lit.*)
    *(.xt.prop.*)
    *(.xtensa.info)
  }
}
