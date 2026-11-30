#!/bin/bash
set -euo pipefail
tmpdir=$(mktemp -d)
trap 'rm -rf -- "$tmpdir"' EXIT

mapfile -d '' -t scripts < <(find "$2" -type f -name '*.rb' -print0)

copied=()

for src in "${scripts[@]}"; do
  name=$(basename -- "$src")
  dest="$tmpdir/$name"

  if [[ -e "$dest" ]]; then
    while :; do
      suffix=$(od -An -N8 -tx1 /dev/urandom | tr -d ' \n')
      dest="$tmpdir/${name}_${suffix}"
      [[ ! -e "$dest" ]] && break
    done
  fi

  cp -- "$src" "$dest"
  copied+=("$dest")
done

mrbc -g -o "$1" "${copied[@]}"
