; ============================================================================
;  Biko OS Desktop 8 — BKBoot stage 2  (грузится по адресу 0x7E00, 4 КБ)
;  Задачи: E820, VBE (LFB 32bpp), A20, защищённый режим, копирование ядра PK
;  на 1 МБ, передача управления.  Параметры: -DTOTAL=<секторов образа>
;  -DKBYTES=<размер ядра в байтах>
; ============================================================================
[bits 16]
[org 0x7E00]

BOOTINFO   equ 0x500
E820BUF    equ 0x600
VBEINFO    equ 0x3000
VBEMODE    equ 0x3400
KSRC       equ 0x7C00 + 512 + 4096      ; ядро идёт сразу за stage2
KDST       equ 0x100000

s2:
    mov  dword [BOOTINFO], 0x4F4B4942   ; 'BIKO'
    mov  dword [BOOTINFO+8], TOTAL
    mov  dword [BOOTINFO+32], 0x7C00    ; адрес образа в памяти (для установщика)
    mov  dword [BOOTINFO+36], 0         ; флаги загрузки (BF_*), задаются меню
    call bootmenu

    ; ---------- E820 ----------
    xor  ebx, ebx
    mov  di, E820BUF
    xor  bp, bp
.e820:
    mov  eax, 0xE820
    mov  edx, 0x534D4150
    mov  ecx, 24
    int  0x15
    jc   .e820done
    cmp  eax, 0x534D4150
    jne  .e820done
    inc  bp
    add  di, 24
    cmp  bp, 32
    jae  .e820done
    test ebx, ebx
    jnz  .e820
.e820done:
    mov  [BOOTINFO+24], bp

    ; ---------- VBE ----------
    mov  di, VBEINFO
    mov  dword [di], 'VBE2'
    mov  ax, 0x4F00
    int  0x10
    cmp  ax, 0x004F
    jne  novbe

    mov  si, wanted
    test byte [BOOTINFO+36], 2          ; BF_LOWRES
    jz   .w
    mov  si, wanted_low
.w:
.nextres:
    mov  ax, [si]                      ; ширина (0 = конец)
    test ax, ax
    jz   novbe
    mov  [want_w], ax
    mov  ax, [si+2]
    mov  [want_h], ax
    add  si, 4
    push si
    ; указатель на список режимов
    mov  bx, [VBEINFO+14]
    mov  ax, [VBEINFO+16]
    mov  fs, ax
.scan:
    mov  cx, [fs:bx]
    add  bx, 2
    cmp  cx, 0xFFFF
    je   .res_done
    push bx
    push fs
    push cx
    mov  ax, 0x4F01
    mov  di, VBEMODE
    int  0x10
    pop  cx
    pop  fs
    pop  bx
    cmp  ax, 0x004F
    jne  .scan
    mov  ax, [VBEMODE]                 ; атрибуты: бит0 поддерживается, бит7 LFB
    and  ax, 0x81
    cmp  ax, 0x81
    jne  .scan
    mov  ax, [VBEMODE+0x12]
    cmp  ax, [want_w]
    jne  .scan
    mov  ax, [VBEMODE+0x14]
    cmp  ax, [want_h]
    jne  .scan
    cmp  byte [VBEMODE+0x19], 32
    jne  .scan
    cmp  byte [VBEMODE+0x1B], 6        ; direct colour
    jne  .scan
    ; нашли
    pop  si
    mov  bx, cx
    or   bx, 0x4000
    mov  ax, 0x4F02
    int  0x10
    cmp  ax, 0x004F
    jne  novbe
    mov  eax, [VBEMODE+0x28]
    mov  [BOOTINFO+12], eax
    mov  ax, [VBEMODE+0x12]
    mov  [BOOTINFO+16], ax
    mov  ax, [VBEMODE+0x14]
    mov  [BOOTINFO+18], ax
    mov  ax, [VBEMODE+0x10]
    mov  [BOOTINFO+20], ax
    mov  byte [BOOTINFO+22], 32
    jmp  vbe_ok
.res_done:
    pop  si
    jmp  .nextres

novbe:
    mov  si, msg_novbe
.pm: lodsb
    test al, al
    jz   .hlt
    mov  ah, 0x0E
    xor  bx, bx
    int  0x10
    jmp  .pm
.hlt: hlt
    jmp  .hlt

vbe_ok:
    ; ---------- A20 ----------
    mov  ax, 0x2401
    int  0x15
    in   al, 0x92
    or   al, 2
    and  al, 0xFE
    out  0x92, al

    ; ---------- в защищённый режим ----------
    cli
    lgdt [gdtr]
    mov  eax, cr0
    or   eax, 1
    mov  cr0, eax
    jmp  0x08:pm32

[bits 32]
pm32:
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  esp, 0x90000
    mov  esi, KSRC
    mov  edi, KDST
    mov  ecx, (KBYTES + 3) / 4
    rep  movsd
    mov  eax, 0x4F4B4942
    mov  ebx, BOOTINFO
    jmp  0x08:KDST


[bits 16]
; ---------------- BKBoot: подсказка «Shift ×2» и меню загрузки (текстовый режим) ----------------
%macro STR 2
%%s: db %1
    times %2-($-%%s) db ' '
    db 0
%endmacro
print_at:                              ; DH=строка DL=столбец BL=атрибут SI=строка
    pusha
    push es
    mov  ax, 0xB800
    mov  es, ax
    movzx ax, dh
    imul ax, 80
    movzx cx, dl
    add  ax, cx
    shl  ax, 1
    mov  di, ax
    mov  ah, bl
.l: lodsb
    test al, al
    jz   .d
    stosw
    jmp  .l
.d: pop  es
    popa
    ret
clear_attr:                            ; BL=атрибут: залить экран пробелами
    push es
    mov  ax, 0xB800
    mov  es, ax
    mov  ah, bl
    mov  al, ' '
    xor  di, di
    mov  cx, 2000
    rep  stosw
    pop  es
    ret
bootmenu:
    mov  ax, 0x0003
    int  0x10
    mov  bl, 0x07
    mov  dh, 12
    mov  dl, 12
    mov  si, msg_hint
    call print_at
    mov  ax, 0x40
    mov  fs, ax
    mov  eax, [fs:0x6C]
    add  eax, 54                       ; ~3 с на двойное нажатие Shift
    mov  [deadline], eax
    xor  bx, bx                        ; BL = предыдущее состояние Shift
    xor  cx, cx                        ; CX = число нажатий
.poll:
    mov  ah, 0x02
    int  0x16
    xor  dl, dl
    test al, 3
    jz   .ns
    mov  dl, 1
.ns:
    cmp  dl, bl
    je   .same
    mov  bl, dl
    test dl, dl
    jz   .same
    inc  cx
    cmp  cx, 2
    jae  .menu
.same:
    mov  eax, [fs:0x6C]
    cmp  eax, [deadline]
    jb   .poll
    mov  ax, 0x0003                    ; обычная загрузка: очистить экран
    int  0x10
    ret
.menu:
    xor  ah, ah                        ; вытащить буфер клавиатуры
.fl: mov ah, 1
    int  0x16
    jz   .go
    xor  ah, ah
    int  0x16
    jmp  .fl
.go:
    mov  byte [sel], 0
.draw:
    mov  bl, 0x1F
    call clear_attr
    mov  dh, 1
    mov  dl, 14
    mov  si, msg_title
    call print_at
    mov  dh, 2
    mov  dl, 14
    mov  si, msg_line
    call print_at
    xor  bx, bx
.items:
    mov  dh, bl
    shl  dh, 1
    add  dh, 5
    mov  dl, 10
    push bx
    movzx si, bl
    shl  si, 1
    mov  si, [items+si]
    mov  al, 0x1F
    cmp  bl, [sel]
    jne  .na
    mov  al, 0x70
.na: mov bl, al
    call print_at
    pop  bx
    inc  bl
    cmp  bl, 6
    jb   .items
    movzx si, byte [sel]
    shl  si, 1
    mov  si, [descs+si]
    mov  bl, 0x1B
    mov  dh, 18
    mov  dl, 5
    call print_at
    mov  bl, 0x17
    mov  dh, 23
    mov  dl, 5
    mov  si, msg_foot
    call print_at
.key:
    xor  ah, ah
    int  0x16
    cmp  ah, 0x48
    je   .up
    cmp  ah, 0x50
    je   .down
    cmp  ah, 0x1C
    je   .enter
    cmp  ah, 0x01
    je   .esc
    cmp  al, '1'
    jb   .key
    cmp  al, '6'
    ja   .key
    sub  al, '1'
    mov  [sel], al
    jmp  .enter
.up:
    cmp  byte [sel], 0
    je   .draw
    dec  byte [sel]
    jmp  .draw
.down:
    cmp  byte [sel], 5
    je   .draw
    inc  byte [sel]
    jmp  .draw
.esc:
    mov  ax, 0x0003
    int  0x10
    ret
.enter:
    cmp  byte [sel], 5
    je   .restart
    movzx bx, byte [sel]
    movzx eax, byte [iflags+bx]
    mov  [BOOTINFO+36], eax
    mov  ax, 0x0003
    int  0x10
    ret
.restart:
    mov  al, 0xFE
    out  0x64, al
    int  0x19
    jmp  $
msg_hint:  db "Biko OS Desktop 8 - starting...   (press Shift twice for boot options)", 0
msg_title: db "Biko OS Desktop 8  -  BKBoot Boot Manager", 0
msg_line:  db "=========================================", 0
msg_foot:  db "Up/Down: choose    Enter or 1-6: boot    Esc: normal start", 0
it0: STR "1. Start Biko OS Desktop 8 (normal)", 60
it1: STR "2. Safe mode (default theme, no startup animation)", 60
it2: STR "3. Low resolution mode (640x480)", 60
it3: STR "4. Install Biko OS to a disk", 60
it4: STR "5. Start without the boot animation", 60
it5: STR "6. Restart the computer", 60
items: dw it0, it1, it2, it3, it4, it5
iflags: db 0, 5, 2, 8, 4, 0
d0: STR "Normal startup with your saved settings and programs.", 70
d1: STR "Ignores saved settings, no animation. Use if the desktop misbehaves.", 70
d2: STR "Starts the desktop in 640x480 for old or unusual displays.", 70
d3: STR "Starts the desktop and opens the installer right away.", 70
d4: STR "Skips the Biko OS logo animation to boot a little faster.", 70
d5: STR "Restarts the computer.", 70
descs: dw d0, d1, d2, d3, d4, d5
deadline: dd 0
sel: db 0
; ---------- данные ----------
align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF              ; 0x08 код 4 ГБ
    dq 0x00CF92000000FFFF              ; 0x10 данные 4 ГБ
gdtr:
    dw gdtr - gdt - 1
    dd gdt
wanted:   dw 1024,768, 800,600, 640,480, 0
wanted_low: dw 640,480, 800,600, 0
want_w:   dw 0
want_h:   dw 0
msg_novbe db "BKBoot: no 32bpp VBE linear framebuffer mode", 0

    times 4096-($-$$) db 0
