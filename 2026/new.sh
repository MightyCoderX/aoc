#!/usr/bin/bash

DAY=$1

if (($# < 1)); then

	days=$(find . -type d -regextype egrep -regex '.*/[0-9]{2}' -printf '%f\n')
	last_day=$(echo "$days" | sort | tail -1)
	new_day=$(echo $((last_day + 1)) | xargs printf '%02d')
else
	last_day=$(($1 - 1))
	new_day=$DAY
fi
echo "Creating day $new_day from template"

cp -r ./00 "$new_day"

# --- 2. Download full input ---------------------------------------------------
. .env

echo "Downloading input"

echo
response=$(
	curl --cookie "$AOC_COOKIE" --fail --silent --show-error --fail-with-body \
		"https://adventofcode.com/2026/day/$((last_day + 1))/input"
) || {
	echo "$response" >&2
	echo
	echo "Failed to download input"
	exit 1
}
printf '%s' "$response" >"$new_day/input.txt"

echo "Downloaded input"

echo "Done"
