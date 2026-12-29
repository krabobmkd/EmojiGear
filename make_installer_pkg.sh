#!/bin/sh
# make_installer_pkg.sh
#
# Assembles the EmojiGear installer package directory from the built
# binaries and project sources.  Run this on Linux after a successful
# cmake --build buildAmiga.
#
# Usage:
#   ./make_installer_pkg.sh [output_dir]
#
# Default output: ./EmojiGear_pkg  (deleted and recreated each run)
#
# The resulting directory can be archived as an LHA for distribution:
#   cd EmojiGear_pkg && lha a ../EmojiGear7.1.lha *
#

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PKG="${1:-$SCRIPT_DIR/EmojiGear_pkg}"

BUILD="$SCRIPT_DIR/buildAmiga"
SRC="$SCRIPT_DIR/EmojiGear"
FONTS_SRC="$SCRIPT_DIR/Fonts"
EXAMPLES_SRC="$SCRIPT_DIR/examples_text"
INSTALLER_SRC="$SCRIPT_DIR/Installer"
SDK_SRC="$SCRIPT_DIR/sdk"

# ---------------------------------------------------------------------------
# Sanity checks
# ---------------------------------------------------------------------------
check_file() {
    if [ ! -f "$1" ]; then
        echo "ERROR: required file not found: $1" >&2
        echo "       Run 'cmake --build buildAmiga' first." >&2
        exit 1
    fi
}

check_file "$BUILD/libutf8rastport/utf8rastport.library"
check_file "$BUILD/UniButtonGadget/unibutton.gadget"
check_file "$BUILD/UniTextEditorGadget/unitexteditor.gadget"
check_file "$BUILD/KClickTabGadget/kclicktab.gadget"
check_file "$BUILD/KeymapCodes/keymapcodes.library"
check_file "$BUILD/EmojiGear"
check_file "$BUILD/examples/testMUIUniTextEditor"
check_file "$BUILD/examples/TestUtf8DrawText"
check_file "$BUILD/examples/testunibutton"
check_file "$BUILD/examples/testkclicktab"
check_file "$BUILD/examples/testkclicktabpages"
check_file "$SRC/EmojiGearL.info"
check_file "$SRC/EmojiGearH.info"
check_file "$SCRIPT_DIR/LICENSE"
check_file "$SCRIPT_DIR/EmojiGear.guide"
check_file "$SCRIPT_DIR/EmojiNames/index/en.emojidx"
check_file "$SCRIPT_DIR/EmojiNames/LICENSE-UNICODE.txt"
check_file "$INSTALLER_SRC/Install"
check_file "$INSTALLER_SRC/Install.info"
check_file "$INSTALLER_SRC/EmojiGear.guide.info"
check_file "$INSTALLER_SRC/EmojiGear.readme.info"

# The version in emojigear.h must be the one of the texts of the package
VERSION=$(sed -n 's/^#define EMOJIGEAR_VERSION "\(.*\)".*/\1/p' "$SRC/emojigear.h")
check_version() {
    if ! grep -q "$2" "$1"; then
        echo "ERROR: version $VERSION (emojigear.h) not found in $1" >&2
        exit 1
    fi
}
check_version "$INSTALLER_SRC/Install"       "#app-version \"v$VERSION\""
check_version "$SCRIPT_DIR/EmojiGear.guide"  "VER: EmojiGear.guide $VERSION "
check_version "$SCRIPT_DIR/EmojiGear.guide"  "EmojiGear v$VERSION@"
check_version "$SCRIPT_DIR/EmojiGear.readme" "^Version: *$VERSION\$"

# Languages: drawer in catalogs/, and its emoji names. Same as in
# Installer/Install, English has no catalog.
LANGUAGES="danish:da dutch:nl french:fr german:de greek:el italian:it norwegian:no
           polish:pl portuguese:pt russian:ru spanish:es swedish:sv turkish:tr"
for l in $LANGUAGES; do
    check_file "$SCRIPT_DIR/EmojiNames/index/${l#*:}.emojidx"
    check_file "$SCRIPT_DIR/catalogs/${l%:*}/EmojiGear.ct"
    grep -q "\"${l%:*}\"" "$INSTALLER_SRC/Install" && grep -q "\"${l#*:}.emojidx\"" "$INSTALLER_SRC/Install" || {
        echo "ERROR: language $l is not in $INSTALLER_SRC/Install" >&2
        exit 1
    }
done

# Up to date catalogs. Stops here if a translation has an error.
echo "Building catalogs..."
python3 "$SCRIPT_DIR/catalogs/mkcatalogs.py" >/dev/null || {
    python3 "$SCRIPT_DIR/catalogs/mkcatalogs.py" | grep -v "same as English" >&2
    exit 1
}

# ---------------------------------------------------------------------------
# (Re)create package directory tree
# ---------------------------------------------------------------------------
echo "Creating package directory: $PKG"
rm -rf "$PKG"
mkdir -p "$PKG/bin"
mkdir -p "$PKG/Fonts"
mkdir -p "$PKG/examples_text"

# ---------------------------------------------------------------------------
# Installer script and icon
# ---------------------------------------------------------------------------
echo "Copying installer..."
# UTF-8 here, but the Amiga needs the accents of LOCALE:Catalogs/ in 8-bit
iconv -f UTF-8 -t ISO-8859-1 "$INSTALLER_SRC/Install" > "$PKG/Install"
cp "$INSTALLER_SRC/Install.info" "$PKG/Install.info"

# ---------------------------------------------------------------------------
# Shared libraries and gadgets (go into bin/ inside the package;
# the Installer script copies them to their Amiga system locations)
# ---------------------------------------------------------------------------
echo "Copying shared components..."
cp "$BUILD/libutf8rastport/utf8rastport.library"    "$PKG/bin/utf8rastport.library"
cp "$BUILD/UniButtonGadget/unibutton.gadget"        "$PKG/bin/unibutton.gadget"
cp "$BUILD/UniTextEditorGadget/unitexteditor.gadget" "$PKG/bin/unitexteditor.gadget"
cp "$BUILD/KClickTabGadget/kclicktab.gadget"        "$PKG/bin/kclicktab.gadget"
cp "$BUILD/KeymapCodes/keymapcodes.library"         "$PKG/bin/keymapcodes.library"

# ---------------------------------------------------------------------------
# Application binaries and icons
# ---------------------------------------------------------------------------
echo "Copying EmojiGear binary and icons..."
cp "$BUILD/EmojiGear"     "$PKG/bin/EmojiGear"
cp "$SRC/EmojiGearL.info" "$PKG/bin/EmojiGearL.info"
cp "$SRC/EmojiGearH.info" "$PKG/bin/EmojiGearH.info"

# ---------------------------------------------------------------------------
# Documentation
# ---------------------------------------------------------------------------
echo "Copying documentation..."
cp "$SCRIPT_DIR/LICENSE"                   "$PKG/LICENSE"
cp "$SCRIPT_DIR/EmojiGear.guide"           "$PKG/EmojiGear.guide"
cp "$INSTALLER_SRC/EmojiGear.guide.info"  "$PKG/EmojiGear.guide.info"
cp "$SCRIPT_DIR/EmojiGear.readme"         "$PKG/EmojiGear.readme"
cp "$INSTALLER_SRC/EmojiGear.readme.info" "$PKG/EmojiGear.readme.info"

# ---------------------------------------------------------------------------
# TrueType / OpenType fonts
# ---------------------------------------------------------------------------
echo "Copying fonts..."
for ttf in "$FONTS_SRC"/*.ttf "$FONTS_SRC"/*.otf; do
    [ -f "$ttf" ] && cp "$ttf" "$PKG/Fonts/"
done

# ---------------------------------------------------------------------------
# Languages. The installer copies the chosen ones: catalogs to
# LOCALE:Catalogs/<native name>, emoji names to LOCALE:EmojiNames. The drawers
# have English names here: accents don't survive in an LHA made on Linux.
# ---------------------------------------------------------------------------
echo "Copying catalogs and emoji name indexes..."
mkdir -p "$PKG/locale/EmojiNames"
cp "$SCRIPT_DIR/EmojiNames/index/en.emojidx"     "$PKG/locale/EmojiNames/"
cp "$SCRIPT_DIR/EmojiNames/LICENSE-UNICODE.txt" "$PKG/locale/EmojiNames/"
for l in $LANGUAGES; do
    mkdir -p "$PKG/catalogs/${l%:*}"
    cp "$SCRIPT_DIR/catalogs/${l%:*}/EmojiGear.catalog"   "$PKG/catalogs/${l%:*}/"
    cp "$SCRIPT_DIR/EmojiNames/index/${l#*:}.emojidx" "$PKG/locale/EmojiNames/"
done

# ---------------------------------------------------------------------------
# Example text files (skip Amiga-FS metadata *.uaem sidecar files)
# ---------------------------------------------------------------------------
echo "Copying example text files..."
for f in "$EXAMPLES_SRC"/*; do
    case "$f" in
        *.uaem) ;;          # skip UAE metadata sidecars
        *)  [ -f "$f" ] && cp "$f" "$PKG/examples_text/" ;;
    esac
done

# ---------------------------------------------------------------------------
# SDK: copy tree into sdk/ inside the package (skip .uaem sidecar files).
# The Amiga Installer copies it to a user-chosen location.
# ---------------------------------------------------------------------------
echo "Copying SDK..."
(cd "$SDK_SRC" && find . -not -name "*.uaem") | while IFS= read -r f; do
    src="$SDK_SRC/$f"
    dst="$PKG/sdk/$f"
    if [ -d "$src" ]; then
        mkdir -p "$dst"
    else
        mkdir -p "$(dirname "$dst")"
        cp "$src" "$dst"
    fi
done

# ---------------------------------------------------------------------------
# SDK example binaries: copy compiled Amiga executables next to their sources
# so the sdk/examples/ directory ships both code and ready-to-run binaries.
# ---------------------------------------------------------------------------
echo "Copying SDK example binaries..."
mkdir -p "$PKG/sdk/examples"
cp "$BUILD/examples/testMUIUniTextEditor" "$PKG/sdk/examples/testMUIUniTextEditor"
cp "$BUILD/examples/TestUtf8DrawText"     "$PKG/sdk/examples/TestUtf8DrawText"
cp "$BUILD/examples/testunibutton"        "$PKG/sdk/examples/testunibutton"
cp "$BUILD/examples/testkclicktab"        "$PKG/sdk/examples/testkclicktab"
cp "$BUILD/examples/testkclicktabpages"   "$PKG/sdk/examples/testkclicktabpages"
# Only built when the ogles2.library SDK is found (see sdk/examples/CMakeLists.txt).
if [ -f "$BUILD/examples/testogles2christmas" ]; then
    cp "$BUILD/examples/testogles2christmas" "$PKG/sdk/examples/testogles2christmas"
fi

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------
echo ""
echo "Package ready in: $PKG"
echo ""
echo "Contents:"
find "$PKG" -not -type d | sort | sed "s|$PKG/||"
echo ""
echo "To create an LHA archive:"
echo "  cd \"$PKG\" && lha a ../EmojiGear$VERSION.lha *"
