# UTM / QEMU launch on Apple Silicon

This project can be launched on macOS ARM using QEMU, which is the most practical route for a bare-metal ARM64 OS.

## Prerequisites

- QEMU installed on the Mac
- UTM optional, only if you want a graphical VM wrapper
- Firmware available at:
  `/opt/homebrew/share/qemu/edk2-aarch64-code.fd`

## One-click QEMU command

From the workspace root:

```sh
qemu-system-aarch64 \
  -machine virt \
  -cpu cortex-a57 \
  -m 512 \
  -display cocoa \
  -monitor none \
  -serial mon:stdio \
  -device ramfb \
  -drive file=image/disk.img,format=raw,if=virtio \
  -bios /opt/homebrew/share/qemu/edk2-aarch64-code.fd
```

A reusable launcher already exists in:

- `scripts/run_qemu.sh`

## UTM usage

If you prefer a graphical VM flow:

1. Open UTM.
2. Create a new ARM64 VM.
3. Use the existing QEMU command as the basis for the VM definition.
4. Point the disk to `image/disk.img`.
5. Use the same firmware path (`edk2-aarch64-code.fd`).

## Expected visible result

When the boot is successful, the serial console prints:

```text
MonOS ARM64
```
