CC=aarch64-elf-gcc
LD=aarch64-elf-ld

CFLAGS=-ffreestanding -nostdlib -O2

all: kernel.elf

kernel.elf: start.o kernel.o
	$(LD) -T linker.ld start.o kernel.o -o kernel.elf

start.o: start.S
	$(CC) $(CFLAGS) -c start.S -o start.o

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c kernel.c -o kernel.o

clean:
	rm -f *.o *.elf