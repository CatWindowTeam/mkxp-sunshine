#!/bin/sh
# Based on external/SDL_image/external/download.sh
git submodule update --init --single-branch --depth 1 --remote

function download(){
	local root="$(ped)"
	local path="$1"
	cd $path
	cat .gitmodules | \
	while true; do
		read module || break
		read line; set -- $line
		path=$3
		read line; set -- $line
		url=$3
		read line; set -- $line
    		branch=$3
		git clone --filter=blob:none $url $path -b $branch --recursive --depth 1 --single-branch --no-tags
	done
	cd $root
}

for dir in "$(pwd)"/external/*; do
  [ -d "$dir" ] || continue
  download "$dir"
done
