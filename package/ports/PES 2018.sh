#!/bin/bash

cd "$(dirname "$0")/pes2018" || exit 1

exec >log.txt 2>&1

echo "================================"
echo "PES 2018 R35S - V0.5"
echo "================================"

export PORT_32BIT=Y

for pm in \
    /opt/system/Tools/PortMaster \
    /opt/tools/PortMaster \
    "$HOME/.local/share/PortMaster" \
    /roms/ports/PortMaster
do
    if [ -f "$pm/control.txt" ]; then
        controlfolder="$pm"

        source "$pm/control.txt"

        [ ! -f "$pm/device_info.txt" ] || \
            source "$pm/device_info.txt"

        [ ! -f "$pm/mod_${CFW_NAME}.txt" ] || \
            source "$pm/mod_${CFW_NAME}.txt"

        get_controls

        export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

        break
    fi
done

export LD_LIBRARY_PATH="$PWD/libs.armhf${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

for libdir in \
    /usr/lib/arm-linux-gnueabihf \
    /lib/arm-linux-gnueabihf \
    /roms/tools/libs32
do
    if [ -d "$libdir" ]; then
        export LD_LIBRARY_PATH="$LD_LIBRARY_PATH:$libdir"
        echo "ARMHF library path: $libdir"
    fi
done

export MINIGORE_DATA_DIR="$PWD/gamedata"
export PES_OBB_DIR="$PWD/obb/"

export MINIGORE_GL_TIMEOUT=120
export MINIGORE_FRAME_STALL=120
export MINIGORE_RENDER=native

mkdir -p gamedata obb

[ ! -f controls.env ] || source controls.env

chmod +x pes2018

echo "===== SYSTEM ====="

uname -a

echo "===== LIBRARY PATH ====="

echo "$LD_LIBRARY_PATH"

echo "===== GAME FILES ====="

ls -l pes2018 pes2018.apk obb

echo "===== GRAPHICS LIBRARIES ====="

for libdir in \
    "$PWD/libs.armhf" \
    /usr/lib/arm-linux-gnueabihf \
    /lib/arm-linux-gnueabihf \
    /roms/tools/libs32
do
    if [ -d "$libdir" ]; then
        find "$libdir" -maxdepth 1 \
            \( -name 'libGLES*' -o -name 'libEGL*' \) \
            -print
    fi
done

echo "===== STARTING PES 2018 ====="

./pes2018 "$PWD/pes2018.apk"

rc=$?

echo "===== GAME FINISHED ====="
echo "exit=$rc"

exit "$rc"
