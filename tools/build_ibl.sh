#!/bin/bash

set -e

if [ $# -lt 2 ]; then
    echo "Usage: $0 <source_hdr> <output_env_dir>"
    exit 1
fi

hdr_path="$1"
out_dir="$2"
cmgen_bin="${CMGEN:-cmgen}"
ibl_size="${IBL_SIZE:-256}"
extra_args="${CMGEN_ARGS:-}"

if [ ! -f "$hdr_path" ]; then
    echo "HDR source not found: $hdr_path"
    exit 1
fi

if ! command -v "$cmgen_bin" >/dev/null 2>&1; then
    echo "cmgen not found (set CMGEN to the cmgen binary path)"
    exit 1
fi

mkdir -p "$out_dir"

base_name="$(basename "$out_dir")"
ibl_file="$out_dir/${base_name}_ibl.ktx"
brdf_file="$out_dir/brdf_lut.ktx"

"$cmgen_bin" --format=ktx --size="$ibl_size" $extra_args \
    --deploy="$out_dir" \
    --ibl-dfg="$brdf_file" \
    "$hdr_path"

if [ ! -f "$ibl_file" ]; then
    echo "cmgen output missing expected IBL file: $ibl_file"
    exit 1
fi

if [ ! -f "$brdf_file" ]; then
    echo "cmgen output missing expected BRDF LUT: $brdf_file"
    exit 1
fi

cp -f "$ibl_file" "$out_dir/prefiltered.ktx"
cp -f "$ibl_file" "$out_dir/irradiance.ktx"

echo "IBL KTX assets generated in $out_dir"
