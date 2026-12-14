#!/bin/bash
find . -name .git -prune -print0 |
while IFS= read -r -d '' gitdir; do
  repo=${gitdir%/.git}
  printf 'Processing: %s\n' "$repo"
  git -C "$repo" pull
done
