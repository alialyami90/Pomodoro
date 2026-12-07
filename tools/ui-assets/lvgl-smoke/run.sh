#!/bin/sh
# Builds LVGL 9.2 + the generated assets with the host gcc and renders one frame.
# Needs: git, gcc, python3 with Pillow.  Usage: tools/ui-assets/lvgl-smoke/run.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
A="$ROOT/firmware/src/ui/assets"
WORK="${TMPDIR:-/tmp}/herb-lvgl-smoke"
mkdir -p "$WORK"
[ -d "$WORK/lvgl" ] || git clone -q --depth 1 -b release/v9.2 https://github.com/lvgl/lvgl.git "$WORK/lvgl"
SRCS=$(find "$WORK/lvgl/src" -name '*.c' | grep -v -E 'drivers|others/vg_lite|draw/(vg_lite|nxp|renesas|sdl|opengles|dma2d|nema)|thorvg')
gcc -O1 -w -I"$HERE" -I"$WORK/lvgl" -I"$A" -DLV_CONF_INCLUDE_SIMPLE "$HERE/main.c" $SRCS "$A"/img/*.c "$A"/fonts/*.c "$A/herb_species.c" -lm -o "$WORK/smoke"
(cd "$WORK" && ./smoke)
python3 -c "from PIL import Image; Image.open('$WORK/out.ppm').resize((640, 480), Image.NEAREST).save('$ROOT/docs/ui/reference/lvgl-smoke.png')"
echo "wrote docs/ui/reference/lvgl-smoke.png"
