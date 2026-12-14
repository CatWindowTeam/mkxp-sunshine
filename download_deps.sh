#!/bin/sh
# Based on external/SDL_image/external/download.sh
set -euo pipefail
git submodule update --init --single-branch --depth 1 --remote

function download(){
	local root="$(pwd)"
	local path_arg="$1"
	if [ -d "$path_arg" ]; then
		cd $path_arg

		if [ -f ".gitmodules" ]; then
			cat .gitmodules | \
			while true; do
				read module || break
				read line; set -- $line
				path=$3
				read line; set -- $line
				url=$3
				read line; set -- $line
    			branch=$3

				echo "Processing: $(pwd)/$path"

				if [ -d "$path" ]; then
					git -C "$path" pull
				else
		  			git clone --filter=blob:none $url $path -b $branch --recurse-submodules \
		  				--recursive --depth 1 --single-branch --no-tags --also-filter-submodules
				fi
			done
		fi
	fi
	cd $root
}

function download2(){
	if [ -d "$1" ]; then
		for dir in $1/*; do			
			download "$dir"
			echo $dir
		done
	fi
}

for dir in $(pwd)/external/*; do
  [ -d "$dir" ] || continue
  download "$dir"
  download2 "$dir/external"
done
