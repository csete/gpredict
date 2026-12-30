# Building Gpredict for Windows

There are two maintained ways to build the Windows 64-bit `gpredict.exe`
(GTK-3, Win32 backend):

1. **Cross-build on Linux** — distro MinGW-w64 toolchain plus a
   dependency sysroot assembled from MSYS2 repository packages,
   section 5. This is the path CI uses: the `windows-cross` job in
   `.github/workflows/ci.yml` uploads the standalone zip as the
   `gpredict-windows-x86_64-cross` artifact.
2. **Native build on Windows with MSYS2/MinGW-w64**, sections 1-3.
   Convenient for day-to-day development on a Windows machine. CI does
   not run it: a Linux runner cross-compiling to Windows removes the
   need for a Windows build server, so there is no Windows CI job.

Both flows use the MSYS2 **UCRT64** environment. The older MINGW64
(MSVCRT) environment is
[deprecated](https://www.msys2.org/news/) and no longer provides GTK 3.

The older recipe in `packaging/win32/README` (cross-build against the
gtk+-bundle 3.10 zip from win32builder.gnome.org) still exists via
`packaging/win32/Makefile`, but it targets 2013-era GTK bundles. The two autotools
builds — native (sections 1-3) and Linux cross (section 5) — are the
maintained paths.

## 1. Prerequisites

1. Install [MSYS2](https://www.msys2.org/) (default location `C:\msys64`).
2. Open an **MSYS2 UCRT64** shell (Start menu shortcut, or
   `C:\msys64\msys2_shell.cmd -ucrt64`) and install the toolchain and
   dependencies:

   ```sh
   pacman -Syu                 # update core, restart shell if asked
   pacman -S --needed \
     base-devel \
     git \
     gettext-devel \
     mingw-w64-ucrt-x86_64-toolchain \
     mingw-w64-ucrt-x86_64-pkgconf \
     mingw-w64-ucrt-x86_64-glib2 \
     mingw-w64-ucrt-x86_64-gtk3 \
     mingw-w64-ucrt-x86_64-curl \
     mingw-w64-ucrt-x86_64-gettext-runtime \
     mingw-w64-ucrt-x86_64-gpsd      # optional: GPS support via libgps
   ```

   Notes:
   - `base-devel` provides the MSYS-side autotools
     (autoconf/automake/libtool/gettext); `gettext-devel` adds
     `autopoint`.
   - `zip` (MSYS package) is only needed by `packaging/win32/Makefile`'s `dist`
     target; any zip tool works as a stand-in (e.g. `tar -a -cf`).
   - The MinGW packages (prefixed `mingw-w64-ucrt-x86_64-`) provide the
     *target* libraries the binary links against. Never link against
     MSYS (`/usr/bin`) DLLs — the resulting exe would require the MSYS
     runtime and would not be portable.

## 2. Configure and build

```sh
cd gpredict
./autogen.sh --prefix=/ucrt64
make -j4
```

The binary is `src/gpredict.exe`.

## 3. Install and run

Install into the MinGW tree so the executable sits next to its
`share/gpredict` data (maps, TLE sources, sample QTH/modules), which is
how the Win32 build locates its data files
(`g_win32_get_package_installation_directory_of_module`):

```sh
make install              # installs under C:\msys64\ucrt64
gpredict.exe              # from an MSYS2 UCRT64 shell
```

The first run creates `satdata/`, `modules/`, `hwconf/`, `trsp/` under
`%APPDATA%`-based config dirs and populates them from the shipped
defaults; logs land under the user data dir.

**Gotcha:** depending on the libtool version, `make` leaves the *real*
binary at `src/.libs/gpredict.exe` while `src/gpredict.exe` is a
libtool exec-wrapper stub that may fail silently (exits instantly with
code 0 and no output) when run outside an environment matching the
stub's assumptions. If running `src/gpredict.exe` "does nothing", run
`src/.libs/gpredict.exe` instead — or just `make install` and use
`/ucrt64/bin/gpredict.exe`.

## 4. Known Windows quirks handled by the build

These are fixed in-tree; listed here as documentation of why the code
looks the way it does:

| Issue | Fix |
|---|---|
| `#ifdef WIN32` guards never trigger under `-std=c11`: GCC for MinGW only predefines `WIN32` in GNU dialects, never in strict ISO mode | Socket/OS guards changed to `_WIN32` (always predefined by the compiler) in `main.c`, `gtk-rig-ctrl.c`, `gtk-rot-ctrl.c`, `sat-info.c`, `sgpsdp/sgp_time.c` |
| MinGW's `curl/curl.h` itself defines `WIN32` after inclusion, silently switching later `#ifdef WIN32` blocks to the `win32_fetch` backend even when libcurl is linked | TLE/TRSP download code now selects its backend with the build-system macro `HAVE_WIN32_FETCH` (`tle-update.c`, `trsp-update.c`); `packaging/win32/Makefile` passes `-DHAVE_WIN32_FETCH` |
| `strcasestr()` is a glibc extension, absent from the Windows CRT | Call sites in `gtk-rig-ctrl.c`/`gtk-rot-ctrl.c` use the existing portable `gpredict_strcasestr()` helper |
| `timegm()` is not declared on Windows unless included as `_mkgmtime` | `sat-info.c` `#define timegm _mkgmtime` guard now triggers on `_WIN32` |
| Winsock2 functions need `ws2_32` on Windows but not on Unix | `configure.ac` uses `AC_SEARCH_LIBS([htons],[ws2_32])` |
| Double-clicking `gpredict.exe` popped up a console window and showed no file icon | On a MinGW host the autotools build links with `-mwindows` and compiles the pre-existing `packaging/win32/gpredict.rc` (icon + version info) with `windres` into the exe (`src/Makefile.am`) |

`gmtime_r()` (`sgpsdp/sgp_time.c`) is shimmed on Windows via the same
`_WIN32` guard; the UCRT also provides it, so the shim is harmless.

Pixmaps install under `share/pixmaps/gpredict` (FHS) but the Win32 data
lookup in `compat.c` reads `share/gpredict/pixmaps`; see section 7.

## 5. Cross-building on Linux (MSYS2 sysroot)

Gpredict can be cross-compiled for Windows from any Linux box using the
system MinGW-w64 UCRT toolchain plus a Windows dependency sysroot assembled
on the fly from MSYS2 repository packages (they are plain `.pkg.tar.zst`
archives, no MSYS2 runtime involved):

```sh
sudo apt-get install gcc-mingw-w64-ucrt64 autoconf automake libtool \
    autopoint gettext pkg-config python3 zstd zip

python3 packaging/tools/msys2-sysroot.py ../sysroot  # gtk3 + libcurl + gettext deps
./autogen.sh
./configure --host=x86_64-w64-mingw32ucrt --prefix=/ucrt64 \
    PKG_CONFIG_LIBDIR=../sysroot/ucrt64/lib/pkgconfig
make -j$(nproc)

sh packaging/tools/cross-package.sh . ../sysroot stage/gpredict-x86_64-w64-mingw32ucrt
(cd stage && zip -qr ../gpredict-win64.zip gpredict-x86_64-w64-mingw32ucrt)
```

`packaging/tools/msys2-sysroot.py` resolves the transitive dependency set from the
repo's pacman DB and rewrites the `/ucrt64` prefixes in the `.pc` files;
`packaging/tools/cross-package.sh` collects the exe, the DLL closure (via
`x86_64-w64-mingw32ucrt-objdump`, walking from the exe *and* from the
staged gdk-pixbuf loader DLLs so the SVG/librsvg chain ships),
pixmaps/data in the `compat.c` layout, gdk-pixbuf loaders *and their
`loaders.cache`* (the cache is what gdk-pixbuf opens; loaders without
it leave SVG loading broken; the MSYS2 packages do not contain it, so
the script writes one when the sysroot has none), the TLS trust-anchor bundle
(`share/gpredict/certs/ca-bundle.crt`) and themes, but not the glib
`gspawn-win64-helper*.exe` shims (only `g_spawn*()` runs them and
Gpredict makes no such calls). HTTPS fetches use the Windows system
certificate store (`CURLSSLOPT_NATIVE_CA`, libcurl >= 8.10); the
staged bundle covers curl builds older than that. Pin package
names/versions
as script arguments in CI for reproducibility. This is what the
`windows-cross` job in `.github/workflows/ci.yml` does; the workflow
uploads the staged directory as the `gpredict-<version>-windows-x86_64-cross`
build artifact, which GitHub serves as a zip file.

The compiler must target the UCRT, like the sysroot libraries do. The
plain `x86_64-w64-mingw32-gcc` from Debian/Ubuntu targets the older
`msvcrt.dll`; mixing the two puts two C runtimes in one process, and
e.g. a `FILE *` opened by GLib's `g_fopen()` must not be passed to the
other runtime's `fclose()`. `gcc-mingw-w64-ucrt64` is available in
Debian 13 and Ubuntu 26.10, but not in Ubuntu 24.04 or 26.04; there, use
a `debian:trixie` container as CI does.

The alternative historical path, `packaging/win32/Makefile` pointed at an existing
MSYS2 (`MINGW_ROOT=/ucrt64` or `../../../msys64/ucrt64`), also works
inside an MSYS2 shell and additionally exercises the WinHTTP-based
`win32_fetch` downloader instead of libcurl.

## 6. Optional: cross-build variant (packaging/win32/Makefile, Windows host)

`packaging/win32/Makefile` remains for the historical cross/packaging build
(`make` / `make dist` from inside `packaging/win32/`, pointed at a GTK bundle or
at `MINGW_ROOT=/ucrt64`, the default, in an MSYS2 UCRT64 shell;
`make dist` yields the standalone `gpredict-<version>.zip`). It compiles the extra `packaging/win32/win32-fetch.c`
(WinHTTP-based downloader) and defines `HAVE_WIN32_FETCH` so the
TLE/TRSP fetchers use it instead of libcurl.

## 7. Packaging a standalone zip

The fastest path is `packaging/tools/cross-package.sh`; it automates everything
described below: the exe (taken from `src/.libs/`, avoiding the libtool
stub), the full DLL closure *including* the dlopen'ed gdk-pixbuf
loaders and their librsvg/SVG chain, the data in the `compat.c`
layout, icons, locales, gtk schemas, and the `loaders.cache` that
gdk-pixbuf needs to find its loaders (the paths in it are relative to
the package root, so the package can be moved freely):

```sh
sh packaging/tools/cross-package.sh . / stage/gpredict-x86_64-w64-mingw32ucrt
```

The second argument is `/`: inside an MSYS2 shell the dependency tree
already lives at `/ucrt64`. (On Linux, pass the sysroot produced by
`packaging/tools/msys2-sysroot.py` instead — section 5.)

Then zip the stage directory — install `zip` (`pacman -S zip`) or use
PowerShell:

```sh
PSDIR=$(cygpath -w "$PWD/stage")
powershell.exe -NoProfile -Command \
  "Compress-Archive -Path '$PSDIR\\gpredict-x86_64-w64-mingw32ucrt' -DestinationPath '$(cygpath -w "$PWD")\\gpredict-x86_64-w64-mingw32ucrt.zip'"
```

The result (~30 MB, GUI-subsystem exe with embedded icon) runs from
any folder on a stock Windows install, no installer or runtime
needed.

Background — what must end up where: the autotools install follows
the Linux FHS layout (`share/pixmaps/gpredict/maps`), but the Win32
code in `compat.c` (and the `packaging/win32/Makefile` packaging) expects the
pixmaps tree under `share/gpredict/pixmaps`. When staging from the
autotools install manually, place it accordingly, e.g.:

```sh
cp -rp /ucrt64/share/pixmaps/gpredict /ucrt64/share/gpredict/pixmaps
```

Then ship `bin/gpredict.exe` together with the required MinGW DLLs
(`ldd /ucrt64/bin/gpredict.exe` lists them) plus `share/gpredict`
(data, pixmaps, TLE templates), `doc` (AUTHORS, COPYING, NEWS and README,
shown by the Help menu), `share/icons/Adwaita`, `share/locale`,
the gdk-pixbuf loaders under `lib/gdk-pixbuf-2.0` (with a regenerated
`loaders.cache`) and `gspawn-win*-helper.exe` next to the exe for
hyperlinks. `packaging/win32/Makefile`'s `dist` target automates exactly this
collection; mirror it if you script your own packaging.
