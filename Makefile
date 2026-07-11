.PHONY: all boot kernel clean

all: boot kernel

boot:
	$(MAKE) -C BOOT

kernel:
	$(MAKE) -C kernel

clean:
	$(MAKE) -C BOOT clean
	$(MAKE) -C kernel clean