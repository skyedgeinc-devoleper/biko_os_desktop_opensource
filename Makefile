# Biko OS Desktop 8 — сборка: make  ->  build/biko-os-desktop-8.iso
CC=gcc
CFLAGS=-m32 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -O2 -Wall -Wno-unused-function -Wno-misleading-indentation -mno-sse -mno-mmx -mno-sse2 -mfpmath=387 -fno-builtin -nostdlib -fno-asynchronous-unwind-tables \
 -Ilibs/libbk -Ilibs/libgfx -Ilibs/libgui -Ikernel -Isystem -Isdk
B=build
LIBBK=$(B)/libbk.a
LIBGFX=$(B)/libgfx.a
LIBGUI=$(B)/libgui.a
APPSRC=$(wildcard apps/*.c)
BKAPS=$(patsubst apps/%.c,$(B)/%.bkap,$(APPSRC))
KOBJ=$(B)/assets_data.o $(B)/entry.o $(B)/isr.o $(patsubst kernel/%.c,$(B)/k_%.o,$(wildcard kernel/*.c)) $(patsubst system/%.c,$(B)/s_%.o,$(wildcard system/*.c))
all: $(B)/biko-os-desktop-8.iso
$(B)/%.o: libs/libbk/%.c ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/k_%.o: kernel/%.c kernel/pk.h ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/s_%.o: system/%.c ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/entry.o: kernel/entry.asm ; nasm -f elf32 $< -o $@
$(B)/isr.o: kernel/isr.asm ; nasm -f elf32 $< -o $@
$(LIBBK): $(B)/string.o $(B)/printf.o ; ar rcs $@ $^
$(B)/g_gfx.o: libs/libgfx/gfx.c ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/g_font.o: libs/libgfx/font_data.c ; $(CC) $(CFLAGS) -c $< -o $@
$(LIBGFX): $(B)/g_gfx.o $(B)/g_font.o ; ar rcs $@ $^
$(B)/u_ui.o: libs/libgui/ui.c ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/u_wm.o: libs/libgui/wm.c ; $(CC) $(CFLAGS) -c $< -o $@
$(LIBGUI): $(B)/u_ui.o $(B)/u_wm.o ; ar rcs $@ $^
$(B)/a_%.o: apps/%.c sdk/bkap.h sdk/bkap_api.h ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/%.elf: $(B)/a_%.o $(LIBBK) sdk/bkap.ld ; ld -m elf_i386 -T sdk/bkap.ld -q -o $@ $< $(LIBBK)
$(B)/%.bkap: $(B)/%.elf apps/%.c tools/mkbkap.py ; python3 tools/mkbkap.py $< apps/$*.c $@
$(B)/assets_data.c: assets/bootanimation.zip assets/default_wallpaper.png tools/mkassets.py ; python3 tools/mkassets.py assets/bootanimation.zip assets/default_wallpaper.png $@
$(B)/assets_data.o: $(B)/assets_data.c kernel/assets.h ; $(CC) $(CFLAGS) -c $< -o $@
$(B)/pk.elf: $(KOBJ) $(LIBGUI) $(LIBGFX) $(LIBBK) kernel/linker.ld
	ld -m elf_i386 -T kernel/linker.ld -o $@ $(KOBJ) --start-group $(LIBGUI) $(LIBGFX) $(LIBBK) --end-group
$(B)/pk.bin: $(B)/pk.elf ; objcopy -O binary $< $@
$(B)/biko.img: $(B)/pk.bin boot/stage1.asm boot/stage2.asm
	@K=$$(stat -c%s $(B)/pk.bin); KS=$$(( (K+511)/512 )); TOTAL=$$(( 1 + 8 + KS )); \
	nasm -f bin -DTOTAL=$$TOTAL boot/stage1.asm -o $(B)/stage1.bin; \
	nasm -f bin -DTOTAL=$$TOTAL -DKBYTES=$$K boot/stage2.asm -o $(B)/stage2.bin; \
	cp $(B)/pk.bin $(B)/pk.pad; truncate -s $$((KS*512)) $(B)/pk.pad; \
	cat $(B)/stage1.bin $(B)/stage2.bin $(B)/pk.pad > $@; echo $$TOTAL > $(B)/total.txt; \
	echo "PK kernel: $$K bytes, image: $$TOTAL sectors"; test $$TOTAL -lt 2000
$(B)/biko-os-desktop-8.iso: $(B)/biko.img $(BKAPS)
	rm -rf $(B)/iso && mkdir -p $(B)/iso/boot $(B)/iso/APPS $(B)/iso/SDK $(B)/iso/DOCS
	cp $(B)/biko.img $(B)/iso/boot/biko.img && cp $(BKAPS) $(B)/iso/APPS/ && cp docs/README.TXT $(B)/iso/README.TXT && cp docs/BKAP.md $(B)/iso/DOCS/BKAP.md
	cp sdk/bkap.h sdk/bkap_api.h sdk/bkap.ld tools/mkbkap.py $(B)/iso/SDK/ && cp libs/libgui/libgui.h libs/libgfx/libgfx.h libs/libbk/libbk.h kernel/pk.h $(B)/iso/SDK/
	tar czf $(B)/iso/biko-os-desktop-8-src.tar.gz --exclude=build --exclude=.git -C .. biko
	xorriso -as mkisofs -quiet -iso-level 3 -R -V BIKO_OS_8 -o $@ -b boot/biko.img -no-emul-boot -boot-load-size $$(cat $(B)/total.txt) $(B)/iso
clean: ; rm -rf $(B)/*
