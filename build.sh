#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# ./build.sh            app/build/porxo.fwsc (JieLi toolchain and AC79 SDK: base/tools/setup_toolchain.sh)
# ./build.sh --host     the simulator    ./build.sh --web    the browser emulator    ./build.sh --release X.Y
set -e
cd "$(dirname "$0")"
exec python3 base/tools/build.py app "$@"
