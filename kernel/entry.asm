[bits 32]
section .text.entry
global _start
extern kmain, __bss_start, __bss_end
_start:
    cli
    mov  esp, stack_top
    mov  edi, __bss_start
    mov  ecx, __bss_end
    sub  ecx, edi
    shr  ecx, 2
    xor  eax, eax
    rep  stosd
    fninit
    push ebx                     ; struct bootinfo*
    call kmain
.h: cli
    hlt
    jmp  .h
section .bss
align 16
stack_bottom: resb 65536
stack_top:
