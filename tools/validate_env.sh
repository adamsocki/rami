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

ext=""
for candidate in hdr png jpg; do
    if [ -f "$dir/prefilter_mip0_face0.$candidate" ]; then
        ext="$candidate"
        break
    fi
done

if [ -z "$ext" ]; then
    echo "No prefilter_mip0_face0.(hdr|png|jpg) found in $dir"
    exit 1
fi

mip=0
while [ -f "$dir/prefilter_mip${mip}_face0.$ext" ]; do
    for face in 0 1 2 3 4 5; do
        file="$dir/prefilter_mip${mip}_face${face}.$ext"
        if [ ! -f "$file" ]; then
            echo "Missing face: $file"
            exit 1
        fi
    done
    mip=$((mip + 1))
done

if [ $mip -eq 0 ]; then
    echo "No mip levels found in $dir"
    exit 1
fi

echo "OK: $mip mip levels detected using .$ext"
