#!/bin/sh
# Assemble a standalone Windows package from a Linux cross-build.
#
#   cross-package.sh BUILDDIR SYSROOT OUTDIR
#
#   BUILDDIR  autotools build tree (top level of gpredict)
#   SYSROOT   tree produced by tools/msys2-sysroot.py (contains ucrt64/);
#             when running inside MSYS2 itself, pass `/` (there the ucrt64
#             tree lives at /ucrt64)
#   OUTDIR    staging directory that is created and filled
#
# Mirrors the layout that src/compat.c and packaging/win32/Makefile expect:
# exe + DLLs at the root, share/gpredict/{data,pixmaps}, Adwaita icons,
# gdk-pixbuf loaders.

set -e

BUILDDIR=$(CDPATH= cd -- "$1" && pwd)
SYSROOT=$(CDPATH= cd -- "${2%/}/ucrt64" && pwd)
if command -v realpath >/dev/null 2>&1; then
    OUT=$(realpath -m -- "$3")
else
    mkdir -p "$(dirname -- "$3")"
    OUT=$(CDPATH= cd -- "$(dirname -- "$3")" && pwd)/$(basename -- "$3")
fi

if [ -z "${OBJDUMP:-}" ]; then
    for cand in x86_64-w64-mingw32ucrt-objdump objdump; do
        if command -v "$cand" >/dev/null 2>&1; then OBJDUMP=$cand; break; fi
    done
fi
[ -n "$OBJDUMP" ] || { echo "no objdump found; set OBJDUMP" >&2; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT/lib/gdk-pixbuf-2.0/2.10.0" "$OUT/share"

# --- executables -------------------------------------------------------------
if [ -f "$BUILDDIR/src/.libs/gpredict.exe" ]; then
    exe="$BUILDDIR/src/.libs/gpredict.exe"
else
    exe="$BUILDDIR/src/gpredict.exe"
fi
cp -p "$exe" "$OUT/"

# --- gdk-pixbuf loaders -------------------------------------------------------
# Staged *before* the closure walk and seeded as closure roots: loader
# DLLs are dlopen'ed by gdk-pixbuf at runtime, so they never show up in
# the exe's import table — and the SVG loader drags in the whole
# librsvg chain (librsvg-2-2.dll & friends) that would otherwise be
# missing, making all SVG loading fail with "Couldn't recognize the
# image file format".
if [ -d "$SYSROOT/lib/gdk-pixbuf-2.0/2.10.0/loaders" ]; then
    mkdir -p "$OUT/lib/gdk-pixbuf-2.0/2.10.0/loaders"
    cp -p "$SYSROOT"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*pixbufloader*.dll \
          "$OUT/lib/gdk-pixbuf-2.0/2.10.0/loaders/"
    # gdk-pixbuf opens the *cache*, not the loader DLLs: without it every
    # SVG/png load fails with "Couldn't recognize the image file format"
    # (see the loaders.cache entries: loader paths are relative to the
    # cache file, so a copied cache works unchanged in the package).
    if [ -f "$SYSROOT/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache" ]; then
        cp -p "$SYSROOT/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache" \
              "$OUT/lib/gdk-pixbuf-2.0/2.10.0/"
    fi
fi

# --- DLL dependency closure ---------------------------------------------------
queue="$(basename "$exe")"
for l in "$OUT"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll; do
    [ -e "$l" ] || continue
    queue="$queue lib/gdk-pixbuf-2.0/2.10.0/loaders/$(basename "$l")"
done
copied=""
while [ -n "$queue" ]; do
    next=""
    for cur in $queue; do
        for m in $("$OBJDUMP" -p "$OUT/$cur" 2>/dev/null | awk '/DLL Name/ {print $3}'); do
            m_lc=$(printf '%s' "$m" | tr '[:upper:]' '[:lower:]')
            case "$m_lc" in
                windows.system32*|windows\system32*|ntdll.dll|kernel32.dll|kernelbase.dll|\
                msvcrt.dll|advapi32.dll|ole32.dll|oleaut32.dll|user32.dll|gdi32.dll|\
                shell32.dll|ws2_32.dll|wldap32.dll|crypt32.dll|rpcrt4.dll|sechost.dll|\
                bcrypt.dll|dbghelp.dll|version.dll|winmm.dll|dwmapi.dll|\
                setupapi.dll|cfgmgr32.dll|hid.dll|winspool.drv|comdlg32.dll|\
                comctl32.dll|imm32.dll|uuid.dll|powrprof.dll|iphlpapi.dll|\
                dnsapi.dll|userenv.dll|profapi.dll|kernel.appcore.dll|\
                bcryptprimitives.dll|ucrtbase.dll|api-ms-win-*|ext-ms-*) continue ;;
            esac
            if [ -f "$SYSROOT/bin/$m" ]; then
                cp -p "$SYSROOT/bin/$m" "$OUT/"
                case " $copied " in *" $m "*) ;; *)
                    copied="$copied $m"
                    next="$next $m" ;;
                esac
            fi
        done
    done
    queue=$next
done

# --- TLS trust anchors ---------------------------------------------------------
# Modern libcurl (>= 8.10) uses the Windows system store directly
# (CURLSSLOPT_NATIVE_CA, see src/tle-update.c). The bundle below is the
# fallback for older curl: mingw-w64 libcurl then finds its compiled-in
# trust store only at ../etc/ssl/certs/ca-bundle.crt relative to
# libcurl-*.dll, i.e. inside an MSYS2 tree; in a standalone package that
# path lies outside the package and every HTTPS fetch fails with curl 77.
# Ship the bundle where src/compat.c:get_ca_bundle() looks for it.
if [ -f "$SYSROOT/etc/ssl/certs/ca-bundle.crt" ]; then
    mkdir -p "$OUT/share/gpredict/certs"
    cp -p "$SYSROOT/etc/ssl/certs/ca-bundle.crt" "$OUT/share/gpredict/certs/"
fi

# --- data / pixmaps in the layout compat.c expects on Win32 -------------------
mkdir -p "$OUT/share/gpredict/data/satdata"
cp -p "$BUILDDIR/data/locations.dat" "$BUILDDIR/data/sample.qth" \
      "$BUILDDIR/data/Amateur.mod" "$OUT/share/gpredict/data/" 2>/dev/null || true
cp -p "$BUILDDIR"/data/satdata/*.cat "$BUILDDIR"/data/satdata/*.dat \
      "$OUT/share/gpredict/data/satdata/" 2>/dev/null || true
cp -rp "$BUILDDIR/pixmaps" "$OUT/share/gpredict/pixmaps"

# --- GTK theming / icons / schemas / helpers ----------------------------------
[ -d "$SYSROOT/etc" ] && cp -rp "$SYSROOT/etc" "$OUT/"
if [ -d "$SYSROOT/share/icons/Adwaita" ]; then
    mkdir -p "$OUT/share/icons/Adwaita"
    cp -rp "$SYSROOT/share/icons/Adwaita/scalable" "$OUT/share/icons/Adwaita/" 2>/dev/null || true
    cp -p "$SYSROOT/share/icons/Adwaita/index.theme" "$OUT/share/icons/Adwaita/" 2>/dev/null || true
fi
if [ -f "$SYSROOT/share/glib-2.0/schemas/gschemas.compiled" ]; then
    mkdir -p "$OUT/share/glib-2.0/schemas"
    cp -p "$SYSROOT/share/glib-2.0/schemas/gschemas.compiled" "$OUT/share/glib-2.0/schemas/"
fi
# NB: deliberately NOT shipping gspawn-win64-helper*.exe: GLib only
# spawns those for g_spawn*() calls, and Gpredict (and GTK3 on Windows)
# make none; a stripped package starts and runs identically without
# them.

echo "staged: $OUT"
