; ============================================================================
;  Biko OS Desktop 8 — BKBoot stage 1
;  Загружается BIOS'ом либо как El Torito (no-emulation, образ целиком), либо
;  как MBR установленного диска (тогда дочитывает остальной образ по INT 13h ext)
;  Сборка: nasm -f bin -DTOTAL=<секторов> stage1.asm
; ============================================================================
[bits 16]
[org 0x7C00]

BOOTINFO   equ 0x500
DAP        equ 0x560

start:
    cli
    xor  ax, ax
    mov  ds, ax
    mov  es, ax
    mov  ss, ax
    mov  sp, 0x7C00
    sti
    cld
    mov  [BOOTINFO+4], dl            ; загрузочный диск
    mov  al, [installed_flag]
    mov  [BOOTINFO+28], al           ; 1 = загрузились с установленного диска
    test al, al
    jz   .go                         ; CD/ISO: BIOS уже загрузил весь образ

    ; ---- HDD: читаем сектора 1..TOTAL-1 в 0x7E00 ----
    mov  byte [DAP], 16
    mov  byte [DAP+1], 0
    mov  word [DAP+4], 0x7E00
    mov  word [DAP+6], 0
    mov  dword [DAP+8], 1
    mov  dword [DAP+12], 0
    mov  cx, TOTAL-1
.rd:
    mov  ax, cx
    cmp  ax, 32
    jbe  .cnt
    mov  ax, 32
.cnt:
    mov  bx, ax
    mov  [DAP+2], ax
    mov  ah, 0x42
    mov  dl, [BOOTINFO+4]
    mov  si, DAP
    int  0x13
    jc   .fail
    movzx eax, bx
    add  [DAP+8], eax
    shl  bx, 5                        ; секторов*32 = параграфов
    add  [DAP+6], bx
    mov  ax, cx
    movzx bx, byte [DAP+2]
    sub  cx, [DAP+2]
    jnz  .rd
.go:
    jmp  0x0000:0x7E00
.fail:
    mov  si, msg
.p: lodsb
    test al, al
    jz   .h
    mov  ah, 0x0E
    xor  bx, bx
    int  0x10
    jmp  .p
.h: hlt
    jmp  .h
msg db "BKBoot: disk read error", 0

    times 436-($-$$) db 0
installed_flag: db 0                 ; смещение 436, патчится установщиком
    db 0,0,0
    times 440-($-$$) db 0
    dd 0x42494B4F                    ; сигнатура диска
    dw 0
    ; таблица разделов: один активный раздел типа 0xDA (данные Biko)
    db 0x80, 0x00,0x02,0x00, 0xDA, 0xFE,0xFF,0xFF
    dd 1, 0xFFFFF
    times 446+64-($-$$) db 0
    dw 0xAA55
