#!/bin/bash
set -eu
cd "$(dirname "$0")"
ENGINE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
if [[ ! -x "$ENGINE/Build/BatchFiles/Mac/Build.sh" ]]; then
    echo "Укажите путь к UE 5.8 в переменной UE_ROOT."
    exit 1
fi
"$ENGINE/Build/BatchFiles/Mac/Build.sh" AshenWardEditor Mac Development -Project="$PWD/AshenWard.uproject" -NoHotReloadFromIDE
exec "$ENGINE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/AshenWard.uproject" -game -windowed -ResX=1440 -ResY=810 -NoSplash "$@"
