#!/usr/bin/env bash
# Builds the s9s-tools packages in containers from the committed HEAD, one build
# per distribution, against that distribution's own libraries. This follows the
# OBS builds: same project.spec and debian/, and the same base distributions
# where they are still available.
# It signs, tags and publishes nothing.
#
# The packages are named <release>-<build number>. The release comes from the
# file RELEASE_VERSION. version-bump.sh and the OBS builds do not use that file.
#
# Usage: packaging/make-packages.sh -b BUILD_NUMBER [-o OUTPUT_DIR] [TARGET...]
#   BUILD_NUMBER  has to grow with every build of the same release
#   OUTPUT_DIR    default build/packages, with one subdirectory per target
#   TARGET        default all of: el8 el9 el10 debian12 ubuntu22.04 ubuntu24.04
#                 ubuntu26.04
# Environment: JOBS (default 4), NAME_PREFIX for image and container names, and
# DOCKER_BUILD_ARGS / DOCKER_RUN_ARGS for extra docker options.
#
# The packages that an earlier run left for the same targets are deleted first,
# so after a failed build there are none. Next to the packages, build-info.txt
# says what they were built from. The user needs access to docker, not root.
set -euo pipefail

# Pinned, so that a build does not change when a tag moves. To update one, take
# the digest from "docker pull <image>" and rerun the install tests.
base_image() {
    case $1 in
        el8) echo rockylinux:8@sha256:9794037624aaa6212aeada1d28861ef5e0a935adaf93e4ef79837119f2a2d04c ;;
        el9) echo quay.io/centos/centos:stream9@sha256:b33c02027732769fe042ef2c4b9ae7ba3f60bd9c04cc4bc0bae4ab99b25c9da9 ;;
        el10) echo rockylinux/rockylinux:10@sha256:827d37bc128288ccf160ee318bb3cb92d591164cb217e92f8bc61e3982ae1834 ;;
        debian12) echo debian:12@sha256:b67460dbc208490b4a9bc304fbf64bdbba683ac535343686e2fe5639eeffd9e6 ;;
        ubuntu22.04) echo ubuntu:22.04@sha256:104ae83764a5119017b8e8d6218fa0832b09df65aae7d5a6de29a85d813da2fb ;;
        ubuntu24.04) echo ubuntu:24.04@sha256:6015f66923d7afbc53558d7ccffd325d43b4e249f41a6e93eef074c9505d2233 ;;
        ubuntu26.04) echo ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd ;;
        *) echo "Unknown target: $1" >&2; return 1 ;;
    esac
}

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
out="$root/build/packages"
build_number=
while getopts 'b:o:' opt; do
    case $opt in
        b) build_number=$OPTARG ;;
        o) out=$OPTARG ;;
        *) exit 2 ;;
    esac
done
shift $((OPTIND - 1))
targets=("$@")
[[ ${#targets[@]} -gt 0 ]] || targets=(el8 el9 el10 debian12 ubuntu22.04 ubuntu24.04 ubuntu26.04)
for target in "${targets[@]}"; do base_image "$target" > /dev/null; done
[[ $build_number =~ ^[1-9][0-9]*$ ]] || { echo "Invalid or missing build number: '$build_number'" >&2; exit 2; }
# The packages come from HEAD, whatever the checkout holds.
commit=$(git -C "$root" rev-parse HEAD)
version=$(git -C "$root" show "$commit:RELEASE_VERSION")
[[ $version =~ ^(0|[1-9][0-9]*)(\.(0|[1-9][0-9]*)){2}$ ]] || { echo "Invalid RELEASE_VERSION: '$version'" >&2; exit 2; }
jobs=${JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || { echo "Invalid JOBS: $jobs" >&2; exit 2; }
prefix=${NAME_PREFIX:-s9s-tools-build}
read -ra build_args <<< "${DOCKER_BUILD_ARGS:-}"
read -ra run_args <<< "${DOCKER_RUN_ARGS:-}"

mkdir -p "$out"
out=$(cd "$out" && pwd)
for target in "${targets[@]}"; do
    rm -f "$out/$target"/*.rpm "$out/$target"/*.deb "$out/$target/build-info.txt"
done

container=
work=$(mktemp -d)
# Stopping the docker client does not always stop its container.
cleanup() {
    [[ -z $container ]] || docker rm -f "$container" > /dev/null 2>&1 || true
    rm -rf "$work"
}
trap cleanup EXIT

# The directory name is the one that project.spec expects in master.zip.
mkdir "$work/src"
git -C "$root" archive --prefix=s9s-tools-master/ "$commit" | tar -x -C "$work/src"
# The build images come from the same commit.
recipes=$work/src/s9s-tools-master/packaging

# All changes below are made in this copy only. configure.ac takes the version
# that "s9s --version" shows from the first changelog entry, so the RPMs need
# this entry too.
{
    printf 's9s-tools (%s-%s) unstable; urgency=medium\n\n' "$version" "$build_number"
    printf '  [ Severalnines ]\n  * Release %s, build %s.\n\n' "$version" "$build_number"
    printf ' -- Severalnines <support@severalnines.com>  %s\n\n' "$(LC_ALL=C date -u '+%a, %d %b %Y %H:%M:%S +0000')"
    git -C "$root" show "$commit:debian/changelog"
} > "$work/src/s9s-tools-master/debian/changelog"

# This maintainer script only adds the OBS signing key to apt, which these
# packages do not use, and it fails where gnupg is not installed.
rm -f "$work/src/s9s-tools-master/debian/postinst"

# Without a Git checkout, configure.ac puts the word "release" after the version
# on the BUILD line. The build number is more useful there.
sed -i.orig "s/^    GIT_VERSION=\"release\"$/    GIT_VERSION=\"$build_number\"/" "$work/src/s9s-tools-master/configure.ac"
rm "$work/src/s9s-tools-master/configure.ac.orig"
grep -q "^    GIT_VERSION=\"$build_number\"$" "$work/src/s9s-tools-master/configure.ac" \
    || { echo "Could not set the build number in configure.ac" >&2; exit 1; }

sed -e "s/^Version: .*/Version: $version/" -e "s/^Release: .*/Release: $build_number%{?dist}/" \
    "$work/src/s9s-tools-master/project.spec" > "$work/src/project.spec"
[[ $(grep -c -F -x -e "Version: $version" -e "Release: $build_number%{?dist}" "$work/src/project.spec") -eq 2 ]] \
    || { echo "Could not set the version in project.spec" >&2; exit 1; }

# These run in the containers, with the package names as arguments.
# shellcheck disable=SC2016
build_rpm='
tools=$(rpm -q gcc-c++ openssl-devel)
mkdir -p /tmp/rpm/SOURCES
cd /src
zip -qr /tmp/rpm/SOURCES/master.zip s9s-tools-master
# As on OBS: no debug packages, and the binaries keep their symbol table.
RPM_BUILD_NCPUS=$JOBS rpmbuild -ba --define "_topdir /tmp/rpm" --define "debug_package %{nil}" project.spec
cd /tmp/rpm
mv RPMS/*/*.rpm SRPMS/*.rpm /tmp/'
# shellcheck disable=SC2016
build_deb='
tools=$(dpkg-query -W g++ libssl-dev)
cp -a /src/s9s-tools-master /tmp/
cd /tmp/s9s-tools-master
# Newer dpkg versions otherwise run debian/rules without the root rights it needs.
DEB_BUILD_OPTIONS=parallel=$JOBS dpkg-buildpackage --rules-requires-root -b -us -uc'
# Copying by name fails when a package is missing or has another version.
# shellcheck disable=SC2016
deliver='
cd /tmp
{ echo "$tools"; sha256sum "$@"; } > info
install -m 644 -o "$OWNER" -g "$GROUP" "$@" /out/
install -m 644 -o "$OWNER" -g "$GROUP" info /out/build-info.txt'

for target in "${targets[@]}"; do
    base=$(base_image "$target")
    case $target in
        el*)
            kind=rpm
            build=$build_rpm
            packages=("s9s-tools-$version-$build_number.$target.x86_64.rpm" "s9s-tools-$version-$build_number.$target.src.rpm")
            ;;
        *)
            kind=deb
            build=$build_deb
            packages=("s9s-tools_$version-${build_number}_amd64.deb" "libs9s0_$version-${build_number}_amd64.deb")
            ;;
    esac
    echo "*** Building $version-$build_number for $target"
    mkdir -p "$out/$target" "$work/$target"
    # The image is used by its ID, as another build can move the tag meanwhile.
    docker build ${build_args[@]+"${build_args[@]}"} --build-arg "BASE=$base" --iidfile "$work/$target.iid" \
        -t "$prefix-$target" -f "$recipes/Dockerfile.$kind" "$recipes"
    container="$prefix-$target-${work##*.}"
    docker run --rm --name "$container" ${run_args[@]+"${run_args[@]}"} \
        -e "JOBS=$jobs" -e "OWNER=$(id -u)" -e "GROUP=$(id -g)" \
        -v "$work/src:/src:ro" -v "$work/$target:/out" \
        "$(< "$work/$target.iid")" bash -euo pipefail -c "$build$deliver" build "${packages[@]}"
    container=
    { printf 'version: %s-%s\ncommit: %s\nbase: %s\n' "$version" "$build_number" "$commit" "$base"; cat "$work/$target/build-info.txt"; } \
        > "$work/info"
    mv "$work/info" "$work/$target/build-info.txt"
    mv "$work/$target"/* "$out/$target/"
    ls -l "$out/$target"
done
