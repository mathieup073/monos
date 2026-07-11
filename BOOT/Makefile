CC=clang
LD=lld-link

CFLAGS=\
-target aarch64-pc-win32-coff \
-Iinclude \
-ffreestanding \
-fno-stack-protector \
-fno-builtin \
-mno-red-zone

all: BOOTAA64.EFI


BOOTAA64.EFI: bootloader.o
	$(LD) \
	/subsystem:efi_application \
	/entry:efi_main \
	/machine:arm64 \
	/base:0x0000000080000000 \
	/out:BOOTAA64.EFI \
	bootloader.o


bootloader.o:
	$(CC) $(CFLAGS) -c bootloader.c


clean:
	rm -f *.o *.EFI