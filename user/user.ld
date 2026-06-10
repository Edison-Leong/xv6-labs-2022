OUTPUT_ARCH( "riscv" )
ENTRY( _main )

/* [NEW10.0.x] PHDRS for separate text (RX) and data (RWX) segments.
   This ensures text pages (including page 0) are not writable,
   which is required by the textwrite usertest. */
PHDRS
{
  text PT_LOAD FLAGS(5);   /* PF_R | PF_X */
  data PT_LOAD FLAGS(7);   /* PF_R | PF_W | PF_X */
}

SECTIONS
{
 . = 0x0;
  
  .text : {
    *(.text .text.*)
  } :text

  .rodata : {
    . = ALIGN(16);
    *(.srodata .srodata.*)
    . = ALIGN(16);
    *(.rodata .rodata.*)
  } :text

  /* [NEW10.0.x] align text segment end to page boundary */
  . = ALIGN(0x1000);

  .data : {
    . = ALIGN(16);
    *(.sdata .sdata.*)
    . = ALIGN(16);
    *(.data .data.*)
  } :data

  .bss : {
    . = ALIGN(16);
    *(.sbss .sbss.*)
    . = ALIGN(16);
    *(.bss .bss.*)
  } :data

  /* [NEW10.0.x] align data segment end to page boundary */
  . = ALIGN(0x1000);

  PROVIDE(end = .);
}
