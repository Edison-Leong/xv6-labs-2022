OUTPUT_ARCH( "riscv" )
ENTRY( _main )


/* [NEW3.2] Define two program headers: text (RX) and data (RW) */
PHDRS
{
  text PT_LOAD FLAGS(5);  /* read + execute */
  data PT_LOAD FLAGS(6);  /* read + write */
}

SECTIONS
{
 . = 0x0;

  .text : {
    *(.text .text.*)
  } :text /* [NEW3.2] .text mapped with text segment (RX only) */

  .rodata : {
    . = ALIGN(16);
    *(.srodata .srodata.*)
    . = ALIGN(16);
    *(.rodata .rodata.*)
  } :text /* [NEW3.2] .rodata mapped with text segment (RX only) */

  .eh_frame : {
    *(.eh_frame .eh_frame.*)
  } :text /* [NEW3.2] .eh_frame mapped with text segment (RX only) */

  . = ALIGN(0x1000);

  .data : {
    . = ALIGN(16);
    *(.sdata .sdata.*)
    . = ALIGN(16);
    *(.data .data.*)
  } :data /* [NEW3.2] .data mapped with data segment (RW) */

  .bss : {
    . = ALIGN(16);
    *(.sbss .sbss.*)
    . = ALIGN(16);
    *(.bss .bss.*)
  } :data  /* [NEW3.2] .bss mapped with data segment (RW) */

  PROVIDE(end = .);
}
