#!/usr/bin/env bash
# Checks packaging/make-packages.sh with a stub in place of docker: argument
# checks, package names, and the source tree that the containers get.
set -euo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/bin"
# "docker run" keeps a copy of the sources and delivers empty packages, or
# fails when FAIL names the target.
cat > "$tmp/bin/docker" <<'STUB'
#!/usr/bin/env bash
set -euo pipefail
case $1 in
    build)
        while [[ $# -gt 1 ]]; do
            case $1 in
                --iidfile) echo image > "$2" ;;
                -f) cp "$2" "$SEEN.dockerfile" ;;
            esac
            shift
        done
        cp "$1/Dockerfile.deb" "$SEEN.context"
        ;;
    run)
        args=("$@")
        for ((i = 0; i < $#; i++)); do
            case ${args[i]} in
                *:/src:ro) src=${args[i]%:/src:ro} ;;
                *:/out) out=${args[i]%:/out} ;;
                build) packages=("${args[@]:i+1}") ;;
            esac
        done
        [[ ${out##*/} != "${FAIL:-}" ]] || exit 1
        rm -rf "$SEEN"
        cp -R "$src" "$SEEN"
        (cd "$out" && touch build-info.txt "${packages[@]}")
        ;;
esac
STUB
chmod +x "$tmp/bin/docker"
export PATH="$tmp/bin:$PATH" SEEN="$tmp/seen"
make_packages() { "$root/packaging/make-packages.sh" -o "$tmp/out" "$@" > "$tmp/log" 2>&1; }
fail() { echo "FAILED: $*" >&2; cat "$tmp/log" >&2; exit 1; }
check() { [[ "$(cd "$tmp/out" && ls "$1")" == "$2" ]] || fail "$1 has: $(ls "$tmp/out/$1")"; }

for args in '' '-b 0' '-b 07' '-b x' '-b 1.2' '-b 1;id' '-b 1 el7' '-x'; do
    # shellcheck disable=SC2086
    if make_packages $args; then fail "accepted $args"; fi
done

release=$(git -C "$root" show HEAD:RELEASE_VERSION)
make_packages -b 12 el9 debian12 || fail "build"
check el9 "build-info.txt"$'\n'"s9s-tools-$release-12.el9.src.rpm"$'\n'"s9s-tools-$release-12.el9.x86_64.rpm"
check debian12 "build-info.txt"$'\n'"libs9s0_$release-12_amd64.deb"$'\n'"s9s-tools_$release-12_amd64.deb"
grep -qx "version: $release-12" "$tmp/out/el9/build-info.txt" || fail "no version in build-info.txt"
grep -q '^commit: [0-9a-f]\{40\}$' "$tmp/out/el9/build-info.txt" || fail "no commit in build-info.txt"
[[ $(head -n 1 "$SEEN/s9s-tools-master/debian/changelog") == "s9s-tools ($release-12) unstable; urgency=medium" ]] || fail changelog
grep -qx "Version: $release" "$SEEN/project.spec" || fail "version in project.spec"
grep -qx 'Release: 12%{?dist}' "$SEEN/project.spec" || fail "release in project.spec"
grep -qx '    GIT_VERSION="12"' "$SEEN/s9s-tools-master/configure.ac" || fail "build number in configure.ac"
[[ ! -e $SEEN/s9s-tools-master/debian/postinst ]] || fail "debian/postinst is still there"

if FAIL=debian12 make_packages -b 13 debian12; then fail "a failed build passed"; fi
check debian12 ''

# The build image comes from HEAD too, not from uncommitted changes.
git clone -q "$root" "$tmp/clone"
echo "# changed" >> "$tmp/clone/packaging/Dockerfile.deb"
"$tmp/clone/packaging/make-packages.sh" -b 1 -o "$tmp/out" debian12 > "$tmp/log" 2>&1 || fail "build with a changed Dockerfile"
for used in dockerfile context; do
    git -C "$tmp/clone" show HEAD:packaging/Dockerfile.deb | cmp -s - "$SEEN.$used" || fail "the $used is not the committed one"
done
git -C "$tmp/clone" checkout -q -- packaging

# The same copy with a bad RELEASE_VERSION.
for bad in 1.10 1.10.0-1 01.2.3 '1.10.0;id' 1.9.x ''; do
    echo "$bad" > "$tmp/clone/RELEASE_VERSION"
    git -C "$tmp/clone" -c user.name=t -c user.email=t@test.invalid -c commit.gpgsign=false commit -qam bad
    if "$tmp/clone/packaging/make-packages.sh" -b 1 -o "$tmp/out" el9 > "$tmp/log" 2>&1; then fail "accepted release '$bad'"; fi
    grep -q "Invalid RELEASE_VERSION" "$tmp/log" || fail "other message for '$bad'"
done
[[ -z $(git -C "$root" status --porcelain -- debian project.spec configure.ac) ]] || fail "the checkout was changed"
echo "make-packages tests passed"
