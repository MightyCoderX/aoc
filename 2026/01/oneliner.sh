#!/bin/sh

PART=$1
FILE=${2:-./input.txt}

case "$PART" in
1)
	sort -n "$FILE" |
		uniq -c |
		sort -rnk1,1 |
		awk 'BEGIN{ n=1 } NR < 4 { n*=$2 } END{ print n }'
	;;
2)
	sort -n "$FILE" |
		uniq -c |
		sort -nk1,1 |
		awk 'BEGIN{ n=1 } NR < 4 { n*=$2 } END{ print n }'
	;;
*)
	echo >&2 "usage: $0 <part> [file]"
	exit 1
	;;
esac
