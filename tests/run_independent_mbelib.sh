#!/usr/bin/env bash
# Optional host-only test, requires an existing mbelib checkout and 8 kHz mono signed LE PCM.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ "$#" != 2 ]; then
 echo 'Usage: tests/run_independent_mbelib.sh /path/to/mbelib /path/to/speech.s16le'
 exit 2
fi
mbe="$(realpath "$1")";pcm="$(realpath "$2")";root="$PWD"
tmp="$(mktemp -d)";trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/native" "$tmp/external"
(cd "$tmp/native" && gcc -O2 -DNDEBUG -c "$root"/src/display/vocoder/ambe/*.c "$root"/src/display/vocoder/rf/mbe/*.c "$root"/src/display/vocoder/codec2/*.c)
# Bind libmbe references internally: some codebook names also exist in the native encoder.
# Avoid symbol interposition between the two implementations.
gcc -O2 -fPIC -shared -Wl,-Bsymbolic -I"$mbe" "$mbe"/{mbelib,ecc,ambe3600x2450,imbe7200x4400}.c -lm -o "$tmp/external/libmberef.so"
g++ -std=c++17 -O2 -I. -I"$mbe" tests/test_ysf_mbelib.cpp src/display/w4b_vocoder.cpp src/mmdvm/{w4b_ysf_origin,ysfp25_codec,p25_codec,ysf2dmr_codec,ysf_codec,dmr_encode,dmr_lc}.cpp "$tmp/native"/*.o -L"$tmp/external" -Wl,-rpath,"$tmp/external" -lmberef -lm -o "$tmp/test_ysf_mbelib"
"$tmp/test_ysf_mbelib" "$pcm"
