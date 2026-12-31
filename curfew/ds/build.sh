#!/bin/sh
# Builds nightjar-curfew.nds with the BlocksDS toolkit in Docker. "tools/bake.cjs" remakes the art first when asked: BAKE=1 ./build.sh
cd "$(dirname "$0")" && { [ -z "$BAKE" ] || node tools/bake.cjs; } && exec docker run --rm -v "$PWD:/work" -w /work skylyrac/blocksds:slim-latest make "$@"
