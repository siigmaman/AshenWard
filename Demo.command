#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec /bin/bash ./Play.command -WardPlus -UseFixedTimeStep -FPS=60 -stdout
