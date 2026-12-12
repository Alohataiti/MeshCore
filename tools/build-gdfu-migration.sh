#!/usr/bin/env bash
# Собирает репитеры с GDFU: OTA-пакет (только приложение) и GDFU-пакет
# (приложение + GDFU-загрузчик, профиль 433.175 или 864.1 МГц).
# См. docs/changes/gdfu-repeater-builds.md
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT=$PWD

GDFU_REF=${GDFU_REF:-a52af25d68cca4ab569eb704ded8ed7eb69134ae}
GDFU_SRC=${GDFU_SRC:-$ROOT/.cache/gdfu-bootloader}
OUT=${OUT:-$ROOT/out/gdfu}
BOARDS=${BOARDS:-"t114 promicro"}
PROFILES=${PROFILES:-"1 2"}
VER=${VER:-$(git rev-parse --short HEAD)}
PIO=${PIO:-pio}

mkdir -p "$OUT"

# --- toolchain -------------------------------------------------------------
if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
  for d in "$HOME"/.platformio/packages/toolchain-gccarmnoneeabi*/bin; do
    [ -x "$d/arm-none-eabi-gcc" ] && export PATH="$d:$PATH" && break
  done
fi
command -v arm-none-eabi-gcc >/dev/null || { echo "arm-none-eabi-gcc not found" >&2; exit 1; }

# --- adafruit-nrfutil ------------------------------------------------------
NRFUTIL=$(command -v adafruit-nrfutil || true)
if [ -z "$NRFUTIL" ]; then
  PKG=$HOME/.platformio/packages/tool-adafruit-nrfutil
  [ -f "$PKG/adafruit-nrfutil.py" ] || { echo "adafruit-nrfutil not found" >&2; exit 1; }
  NRFUTIL=$OUT/adafruit-nrfutil.sh
  cat > "$NRFUTIL" <<EOS
#!/bin/bash
export PYTHONPATH=$PKG/site-packages
exec python3 $PKG/adafruit-nrfutil.py "\$@"
EOS
  chmod +x "$NRFUTIL"
fi

# --- bootloader source -----------------------------------------------------
if [ ! -d "$GDFU_SRC/src/boards" ]; then
  git clone --depth 1 --branch dev --recurse-submodules --shallow-submodules \
    https://github.com/jbrazio/gdfu-bootloader "$GDFU_SRC"
fi
if [ "$(git -C "$GDFU_SRC" rev-parse HEAD)" != "$GDFU_REF" ]; then
  git -C "$GDFU_SRC" fetch -q --depth 1 origin "$GDFU_REF"
  git -C "$GDFU_SRC" checkout -q FETCH_HEAD
fi
git -C "$GDFU_SRC" submodule update --init --recursive --depth 1 >/dev/null
cp -a "$ROOT/tools/gdfu-boards/." "$GDFU_SRC/src/boards/"

app_env() { case "$1" in t114) echo Heltec_t114_repeater;; promicro) echo ProMicro_repeater;; *) return 1;; esac; }
bl_board() { case "$1" in t114) echo heltec_t114;; promicro) echo promicro_meshcore;; *) return 1;; esac; }
bl_glob() { case "$1" in t114) echo heltec_t114_repeater-*;; promicro) echo promicro_meshcore_repeater-*;; esac; }

export TMPDIR=${GDFU_TMPDIR:-/tmp}
export PYTHONPATH="$ROOT/.cache/py:${PYTHONPATH:-}"
if ! python3 -c 'import intelhex' >/dev/null 2>&1; then
  python3 -m pip install --quiet --target "$ROOT/.cache/py" intelhex
fi

for board in $BOARDS; do
  env=$(app_env "$board")
  blb=$(bl_board "$board")
  echo "== $board: app $env"
  $PIO run -e "$env"

  ota="$OUT/${board}_repeater-ota-${VER}.zip"
  cp ".pio/build/$env/firmware.zip" "$ota"
  echo "   OTA: $ota"

  app_hex=".pio/build/$env/firmware.hex"
  for p in $PROFILES; do
    echo "== $board: GDFU bootloader profile $p"
    if ! make -C "$GDFU_SRC" BOARD="$blb" GFSK_DFU_REPEATER=1 GDFU_PROFILE="$p" all >"$OUT/build-$board-p$p.log" 2>&1; then
      echo "bootloader build failed, see $OUT/build-$board-p$p.log" >&2; exit 1
    fi
    bl=$(ls "$GDFU_SRC"/_build/build-${blb}-gfsk-profile${p}-*/$(bl_glob "$board")_nosd.hex 2>/dev/null | head -1)
    [ -n "$bl" ] || { echo "bootloader hex for $board p$p not found" >&2; exit 1; }
    out="$OUT/${board}_repeater-gdfu-p${p}-${VER}.zip"
    "$NRFUTIL" dfu genpkg --dev-type 0x0052 --dev-revision 0xADAF --sd-req 0xFFFE \
      --application "$app_hex" --bootloader "$bl" "$out" >/dev/null
    echo "   GDFU: $out"
  done
done

echo "Done: $OUT"
