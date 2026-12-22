#!/bin/sh
# Builds nightjar.nds with the BlocksDS toolkit in Docker. No other set-up needed.
cd "$(dirname "$0")" && node tools/bake.js && node tools/samples.js && exec docker run --rm -v "$PWD:/work" -w /work skylyrac/blocksds:slim-latest make "$@"
