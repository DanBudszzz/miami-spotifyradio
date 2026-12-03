NAME_OBJECT = 0xE803100;
NAME_RETURN = 0x1F6B348;
SECTIONS { . = 0xE803000; .text : { *(.text) } /DISCARD/ : { *(.comment) *(.note*) } }
