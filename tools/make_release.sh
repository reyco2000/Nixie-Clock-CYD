#!/bin/bash
# Builds one complete .bin per display type, ready to write at address 0x0.
set -e
version=${1:?usage: tools/make_release.sh v1.0}
cd "$(dirname "$0")/.."
pio=$(command -v pio || echo ~/.platformio/penv/bin/pio)
mkdir -p dist
for env in cyd cyd2usb; do
  "$pio" run -e $env
  build=.pio/build/$env
  core=$(ls -d ~/.platformio/packages/framework-arduinoespressif32@3.20017* ~/.platformio/packages/framework-arduinoespressif32 2>/dev/null | head -1)
  "$pio" pkg exec -p tool-esptoolpy -- esptool.py --chip esp32 merge_bin -o dist/NixieClock-$version-$env.bin \
    --flash_mode dio --flash_freq 40m --flash_size 4MB \
    0x1000 $build/bootloader.bin 0x8000 $build/partitions.bin \
    0xe000 "$core/tools/partitions/boot_app0.bin" 0x10000 $build/firmware.bin
done
(cd dist && sha256sum NixieClock-$version-*.bin > SHA256SUMS.txt)
