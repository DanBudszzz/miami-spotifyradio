CAP_OBJ = 0xE805180;
CAP_HITS = 0xE805188;
NAME_RETURN = 0x1F6B348;
SECTIONS { . = 0xE803400; .text : { *(.text) } /DISCARD/ : { *(.comment) *(.note*) } }
