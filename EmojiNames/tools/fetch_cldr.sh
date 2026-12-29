#!/bin/sh
# Download the Unicode CLDR annotations used by mkemojinames.py.
# usage: fetch_cldr.sh <destdir> en fr de ...      (CLDR_REF=<git tag> to change)
# European Portuguese needs both pt and pt-PT.
set -e
DEST=$1; shift
REF=${CLDR_REF:-49.0.0}
BASE=https://raw.githubusercontent.com/unicode-org/cldr-json/$REF/cldr-json
mkdir -p "$DEST"
curl -sfL -o "$DEST/emoji-test.txt" https://unicode.org/Public/emoji/latest/emoji-test.txt
for L in "$@"; do
    curl -sfL -o "$DEST/ann_$L.json" "$BASE/cldr-annotations-full/annotations/$L/annotations.json"
    # names of sequences: flags, keycaps, families...
    curl -sfL -o "$DEST/ann_derived_$L.json" "$BASE/cldr-annotations-derived-full/annotationsDerived/$L/annotations.json"
done
# names of the countries, for the languages without all the flags above
for L in "$@"; do
    case $L in da|pt-PT)
        curl -sfL -o "$DEST/territories_$L.json" "$BASE/cldr-localenames-full/main/$L/territories.json" ;;
    esac
done
