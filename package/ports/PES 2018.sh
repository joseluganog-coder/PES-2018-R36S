#!/bin/bash
cd "$(dirname "$0")/pes2018" || exit 1
exec >log.txt 2>&1
for pm in /opt/system/Tools/PortMaster /opt/tools/PortMaster "$HOME/.local/share/PortMaster" /roms/ports/PortMaster; do
 if [ -f "$pm/control.txt" ]; then
  controlfolder="$pm"; source "$pm/control.txt"; export PORT_32BIT=Y
  [ ! -f "$pm/device_info.txt" ] || source "$pm/device_info.txt"
  [ ! -f "$pm/mod_${CFW_NAME}.txt" ] || source "$pm/mod_${CFW_NAME}.txt"
  get_controls; export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; break
 fi
done
export LD_LIBRARY_PATH="$PWD/libs.armhf:${LD_LIBRARY_PATH:-}"
export MINIGORE_DATA_DIR="$PWD/gamedata" PES_OBB_DIR="$PWD/obb/"
export MINIGORE_GL_TIMEOUT=120 MINIGORE_FRAME_STALL=120 MINIGORE_RENDER=native
mkdir -p gamedata obb
[ ! -f controls.env ] || source controls.env
chmod +x pes2018
ls -l pes2018 pes2018.apk obb
./pes2018 "$PWD/pes2018.apk"
rc=$?; echo "exit=$rc"; exit "$rc"
