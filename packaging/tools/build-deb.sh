#!/bin/sh
# Build a Debian package of gpredict for the distribution we are running on.
#
# Usage: packaging/tools/build-deb.sh [output-directory]
#
# Creates gpredict-<version>-<distribution>.deb, e.g. gpredict-2.8-debian13.deb
# See packaging/debian/README.source for details.
set -eu

srcdir=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "${1:-.}"
outdir=$(cd "${1:-.}" && pwd)

# debian13, ubuntu24.04, ubuntu26.04, ...
distro=$(. /etc/os-release && echo "$ID${VERSION_ID:-}")

cd "$srcdir"

# Same version as the one shown by the program
version=$(./git-version-gen .tarball-version)
case $version in
    [0-9]*) ;;
    *)  echo "$0: can not get the version from git (missing tags?)" >&2
        exit 1 ;;
esac

# Build in a clean copy of the files tracked by git, outside the checkout
workdir=$(mktemp -d)
trap 'rm -rf "$workdir"' EXIT
trap 'exit 1' HUP INT TERM
builddir=$workdir/gpredict-$version
mkdir "$builddir"
git ls-files -z > "$workdir/files"
tar -c --null -T "$workdir/files" -f "$workdir/source.tar"
tar -x -f "$workdir/source.tar" -C "$builddir"
echo "$version" > "$builddir/.tarball-version"
cp -R packaging/debian "$builddir/debian"

maintainer=$(sed -n 's/^Maintainer: //p' packaging/debian/control)
cat > "$builddir/debian/changelog" <<EOF
gpredict ($version-1~$distro) unstable; urgency=medium

  * Upstream build for $distro, see NEWS for the list of changes.

 -- $maintainer  $(git log -1 --format=%cD)
EOF

# Do not create a separate package with debug symbols
DEB_BUILD_OPTIONS="${DEB_BUILD_OPTIONS:+$DEB_BUILD_OPTIONS }noautodbgsym"
export DEB_BUILD_OPTIONS
(cd "$builddir" && dpkg-buildpackage -b -us -uc)

package=$outdir/gpredict-$version-$distro.deb
cp "$workdir"/gpredict_*.deb "$package"
echo "Created $package"
