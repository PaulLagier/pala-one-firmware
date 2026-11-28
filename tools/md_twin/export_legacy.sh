#!/bin/sh
# Export the firmware sketch folder at REV into DIR so the twin can build
# it (-DFW_ROOT=DIR/Pala_One_2_1 -DMD_TWIN_LEGACY=ON). Adds the two
# String::concat methods the host shim gained after v2.
set -e
REV=${1:?usage: export_legacy.sh REV DIR}
DIR=${2:?usage: export_legacy.sh REV DIR}
mkdir -p "$DIR"
git -C "$(dirname "$0")/../.." archive "$REV" Pala_One_2_1 | tar -x -C "$DIR"
H="$DIR/Pala_One_2_1/src/pure/arduino_compat.h"
grep -q "bool concat(char c)" "$H" || perl -0pi -e 's/(  String& operator\+=\(unsigned long n\)[^\n]*\n)/$1  bool concat(char c) { s_ += c; return true; }\n  bool concat(const char* p, unsigned n) { if (p) s_.append(p, n); return true; }\n/' "$H"
echo "exported $REV to $DIR/Pala_One_2_1"
