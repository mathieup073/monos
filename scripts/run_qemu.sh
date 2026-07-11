#!/bin/zsh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$PROJECT_ROOT" || exit 1

QEMU_ARGS=(
  -machine virt
  -cpu cortex-a57
  -m 512
  -accel tcg
  -display cocoa
  -monitor none
  -serial mon:stdio
  -device ramfb
)

if [[ -f kernel/kernel.elf ]]; then
  exec qemu-system-aarch64 "${QEMU_ARGS[@]}" -kernel kernel/kernel.elf
fi

if [[ -f image/monos-utm.iso ]]; then
  exec qemu-system-aarch64 "${QEMU_ARGS[@]}" \
    -cdrom image/monos-utm.iso \
    -bios /opt/homebrew/share/qemu/edk2-aarch64-code.fd
fi

if [[ -f image/disk.img ]]; then
  exec qemu-system-aarch64 "${QEMU_ARGS[@]}" \
    -drive file=image/disk.img,format=raw,if=virtio \
    -bios /opt/homebrew/share/qemu/edk2-aarch64-code.fd
fi

echo "No bootable image found in image/ or kernel/" >&2
exit 1
