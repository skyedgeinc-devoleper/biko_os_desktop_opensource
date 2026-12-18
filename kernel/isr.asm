[bits 32]
extern isr_dispatch
%macro ISR 1
isr%1:
    push dword 0
    push dword %1
    jmp  isr_common
%endmacro
%macro ISRE 1
isr%1:
    push dword %1
    jmp  isr_common
%endmacro
section .text
%assign i 0
%rep 48
  %if i==8 || (i>=10 && i<=14) || i==17
    ISRE i
  %else
    ISR i
  %endif
  %assign i i+1
%endrep
isr_common:
    pushad
    push ds
    push es
    push fs
    push gs
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    push esp
    call isr_dispatch
    add  esp, 4
    pop  gs
    pop  fs
    pop  es
    pop  ds
    popad
    add  esp, 8
    iretd
section .data
global isr_table
isr_table:
%assign i 0
%rep 48
    dd isr %+ i
  %assign i i+1
%endrep
