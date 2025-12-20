#!/bin/bash

set -e

if [ $# -lt 1 ]; then
    echo "Usage: $0 <env_directory>"
    exit 1
fi

dir="$1"

if [ ! -d "$dir" ]; then
    echo "Directory not found: $dir"
    exit 1
fi

missing=0

check_any() {
    local ktx2_file="$1"
    local ktx1_file="$2"
    if [ -f "$ktx2_file" ] || [ -f "$ktx1_file" ]; then
        return 0
    fi
    echo "Missing file: $ktx2_file or $ktx1_file"
    missing=1
    return 1
}

check_any "$dir/prefiltered.ktx2" "$dir/prefiltered.ktx"
check_any "$dir/irradiance.ktx2" "$dir/irradiance.ktx"
check_any "$dir/brdf_lut.ktx2" "$dir/brdf_lut.ktx"

if [ $missing -ne 0 ]; then
    exit 1
fi

echo "OK: IBL files found in $dir"
