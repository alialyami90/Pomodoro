# PC simulator

Runs the real `app/`, `ui/` and `core/` code against LVGL on a PC with a fake
clock, taps through a scripted session and writes a 320x240 screenshot of each
step. Use it to check screens against `docs/ui/reference/` without a board.

```sh
git clone --depth 1 -b v9.2.2 https://github.com/lvgl/lvgl /tmp/lvgl
cmake -S sim -B build/sim -DLVGL_DIR=/tmp/lvgl
cmake --build build/sim -j
./build/sim/flora_sim /tmp/shots     # writes NN-name.ppm files
```
Convert to PNG with any image tool, e.g. `python3 -c "from PIL import Image; ..."`.
