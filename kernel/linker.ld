ENTRY(_start)

PHDRS
{
    text    PT_LOAD FLAGS(5);
    rodata  PT_LOAD FLAGS(4);
    data    PT_LOAD FLAGS(6);
    bss     PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = 0x40080000;

    .text : ALIGN(4096)
    {
        *(.text*)
    } :text

    .rodata : ALIGN(4096)
    {
        *(.rodata*)
    } :rodata

    .data : ALIGN(4096)
    {
        *(.data*)
    } :data

    .bss : ALIGN(4096)
    {
        *(.bss*)
        *(COMMON)
    } :bss
}