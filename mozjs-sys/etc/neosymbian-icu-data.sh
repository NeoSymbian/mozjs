#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# NeoSymbian (browser WB8a): the ICU data file for SpiderMonkey's Intl on Symbian, cut to en, hy, ru (+ root).
# Builds ICU's own data tool on the host with Mozilla's filter (intl/icu/data_filter.json) plus a locale filter, so
# res_index and the parent chains stay consistent. On Symbian the data is not linked in: SpiderMonkey reads this file
# at JS_Init (mozglue/misc/SymbianOS.cpp, NeoSymbianLoadICUData); NEOWEBE ships it on Z: (browser std/webengine/data.txt).
#
#   etc/neosymbian-icu-data.sh WORKDIR OUT.dat
set -euo pipefail
work=$(mkdir -p "$1" && cd "$1" && pwd)
out=$2
here=$(cd "$(dirname "$0")/.." && pwd)
ver=$(sed -n 's/^#define U_ICU_VERSION "\(.*\)"/\1/p' "$here/mozjs/intl/icu/source/common/unicode/uvernum.h")
url=https://github.com/unicode-org/icu/releases/download/release-$ver

cd "$work"
if [ ! -d icu/source/data/locales ]; then
    curl -sSLf -O "$url/icu4c-$ver-sources.tgz"
    curl -sSLf -O "$url/icu4c-$ver-data.zip"
    rm -rf icu data && tar xzf "icu4c-$ver-sources.tgz" && unzip -q "icu4c-$ver-data.zip"
    rm -rf icu/source/data && mv data icu/source/data
fi

# Mozilla's filter with every locale tree cut to en, hy, ru and their children. A feature filter replaces the locale
# filter for its tree: rbnf_tree's goes, locales_tree's becomes the same cut, still without en_US_POSIX
jq '.localeFilter = {"filterType": "language", "includelist": ["en", "hy", "ru"]} | del(.featureFilters.rbnf_tree)
    | .featureFilters.locales_tree = {"filterType": "regex", "includelist": ["^(?!en_US_POSIX$)(root|en|hy|ru)(_.*)?$"]}' \
    "$here/mozjs/intl/icu/data_filter.json" > filter.json

mkdir -p build && cd build
ICU_DATA_FILTER_FILE="$work/filter.json" ../icu/source/configure --with-data-packaging=archive \
    --disable-tests --disable-samples --disable-extras --disable-icuio --disable-layoutex > configure.log
make -j"${JOBS:-8}" > make.log
cp "data/out/icudt${ver%%.*}l.dat" "$out"
ls -l "$out"
