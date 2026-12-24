#!/usr/bin/env bash
# Tests debian/s9s-tools.postinst and .postrm in clean containers without
# gnupg and without network. Run from anywhere, needs docker:
#   tests/test_apt_release_key.sh [image...]
if [ "$1" != --inside ]; then
    cd "$(dirname "$0")/.." || exit 1
    [ $# -gt 0 ] || set -- debian:11 debian:12 ubuntu:20.04 ubuntu:22.04 ubuntu:24.04
    status=0
    # The extra privilege is for the case with a read-only file system.
    for image in "$@"; do
        docker run --rm --network none --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
            -v "$PWD/debian:/d:ro" -v "$PWD/tests/data:/k:ro" \
            -v "$PWD/tests/test_apt_release_key.sh:/t.sh:ro" "$image" bash /t.sh --inside || status=1
    done
    exit $status
fi

# Inside a container. /d is debian/ and /k is tests/data/.
. /etc/os-release; F=0; P=/d/s9s-tools.postinst; K=/usr/share/s9s-tools/severalnines-release.asc; SH=/etc/apt/trusted.gpg.d/severalnines-release.asc
mkdir -p /usr/share/s9s-tools; cp /d/severalnines-release.asc $K; U=https://repo.severalnines.com/s9s-tools/x/; R=/etc/apt/keyrings/s9s-tools.asc
command -v gpg >/dev/null && echo "NOTE gpg present"
dearm(){ awk '/^-----END/{exit} b&&!/^=/{print} /^$/{b=1}' $1 | base64 -d; }
new(){ rm -rf /etc/apt/sources.list.d /etc/apt/keyrings $SH* /etc/apt/shared; mkdir -p /etc/apt/sources.list.d /etc/apt/keyrings; : >/etc/apt/sources.list; cp /k/obs-release.key $R; chmod 640 $R; chown 1:2 $R; }
run(){ sh $P configure 1 >/tmp/o 2>&1; rc=$?; }
ok(){ local n=$1; shift; if "$@" && [ $rc = 0 ]; then echo "ok   $n"; else echo "FAIL $n rc=$rc $(tr '\n' ' ' </tmp/o)"; F=1; fi; }
sh1(){ sha256sum <"$1"; }; both(){ [ "$(grep -c BEGIN $1)" = 2 ] && [ "$(tail -n +1 $1 | sed -n '1,$p' | head -c $(wc -c </k/obs-release.key) | sha256sum)" = "$(sh1 /k/obs-release.key)" ]; }
L=/etc/apt/sources.list.d/s9s-tools.list
new; echo "deb [signed-by=$R] $U ./" >$L; run; ok "signed-by .asc: added once, OBS key kept" both $R; ok "  owner and mode kept" [ "$(stat -c %u:%g:%a $R)" = 1:2:640 ]; ok "  nothing in trusted.gpg.d" [ ! -e $SH ]
a=$(sh1 $R); run; ok "  second run changes nothing" [ "$a" = "$(sh1 $R)" ]; ok "  no files left over" [ "$(ls /etc/apt/keyrings | wc -l)" = 1 ]
new; dearm /k/obs-release.key >/etc/apt/keyrings/t.gpg; n=$(wc -c </etc/apt/keyrings/t.gpg); echo "deb [arch=amd64 signed-by=/etc/apt/keyrings/t.gpg] $U ./" >$L; run; ok "signed-by binary .gpg: appended" [ "$(tail -c +$((n+1)) /etc/apt/keyrings/t.gpg | sha256sum)" = "$(dearm $K | sha256sum)" ]; a=$(sh1 /etc/apt/keyrings/t.gpg); run; ok "  second run" [ "$a" = "$(sh1 /etc/apt/keyrings/t.gpg)" ]
new; echo "deb $U ./" >$L; run; ok "no signed-by: trusted.gpg.d" cmp -s $K $SH; ok "  mode 644" [ "$(stat -c %U:%a $SH)" = root:644 ]; ok "  other keyring untouched" cmp -s /k/obs-release.key $R; run; ok "  second run" cmp -s $K $SH
new; printf 'Types: deb\nURIs: %s\nSuites: ./\nSigned-By: %s\n\nTypes: deb\nURIs: https://other.example/x/\nSuites: ./\nSigned-By: /etc/apt/shared\n' $U $R >/etc/apt/sources.list.d/a.sources; echo x >/etc/apt/shared; run; ok "deb822: added" both $R; ok "  other entry untouched" [ "$(cat /etc/apt/shared)" = x ]
new; printf 'Types: deb\nURIs: %s\nSuites: ./\nSigned-By:\n -----BEGIN PGP PUBLIC KEY BLOCK-----\n .\n mQIN\n -----END PGP PUBLIC KEY BLOCK-----\n' $U >/etc/apt/sources.list.d/a.sources; a=$(sh1 /etc/apt/sources.list.d/a.sources); run; ok "deb822 with a key inside: left, warned" grep -q "without a keyring file" /tmp/o; ok "  no wider trust" [ ! -e $SH ]
new; printf 'Enabled: no\nTypes: deb\nURIs: %s\nSuites: ./\n' $U >/etc/apt/sources.list.d/a.sources; echo "# deb $U ./" >$L; echo "deb https://repo.severalnines.com/deb ubuntu main" >/etc/apt/sources.list; echo "deb https://repo.severalnines.com/s9s-tools-testing/x/ ./" >>$L; run; ok "disabled, commented, main and testing entries: nothing" [ ! -e $SH -a ! -s /tmp/o ]; ok "  keyring untouched" cmp -s /k/obs-release.key $R
new; echo "deb [trusted=yes] $U ./" >$L; run; ok "trusted=yes: nothing" [ ! -e $SH ]
new; echo "deb [signed-by=0123456789ABCDEF0123456789ABCDEF01234567] $U ./" >$L; run; ok "signed-by fingerprint: warned, no wider trust" [ ! -e $SH ]; ok "  warning" grep -q "without a keyring" /tmp/o
new; echo "deb [signed-by=/etc/apt/keyrings/none.asc] $U ./" >$L; run; ok "missing keyring: warned" grep -q "could not add" /tmp/o
new; : >$R; echo "deb [signed-by=$R] $U ./" >$L; run; ok "empty keyring: warned" grep -q "could not add" /tmp/o
new; printf 'garbage\n' >$R; echo "deb [signed-by=$R] $U ./" >$L; run; ok "damaged keyring: warned and unchanged" [ "$(cat $R)" = garbage ]; ok "  warning" grep -q "could not add" /tmp/o
new; printf '\0\0\0\040\001\001\0\002KBXf' >/etc/apt/keyrings/k.gpg; a=$(sh1 /etc/apt/keyrings/k.gpg); echo "deb [signed-by=/etc/apt/keyrings/k.gpg] $U ./" >$L; run; ok "keybox file: unchanged" [ "$a" = "$(sh1 /etc/apt/keyrings/k.gpg)" ]
new; mv $R /etc/apt/shared; ln -s /etc/apt/shared $R; echo "deb [signed-by=$R] $U ./" >$L; run; ok "symbolic link stays a link" [ -L $R ]; ok "  target has both" both /etc/apt/shared
new; printf %s "$(cat /k/obs-release.key)" >$R; echo "deb [signed-by=$R] http://proxy:3142/repo.severalnines.com/s9s-tools/x/ ./" >$L; run; ok "no newline at the end, through a proxy" [ "$(grep -c '^-----BEGIN' $R)" = 2 ]
new; echo "deb [signed-by=$R] $U ./" >$L; mount -t tmpfs t /etc/apt/keyrings 2>/dev/null && { cp /k/obs-release.key $R; mount -o remount,ro /etc/apt/keyrings; run; ok "read-only keyring directory: warned, unchanged" cmp -s /k/obs-release.key $R; ok "  warning" grep -q "could not add" /tmp/o; umount /etc/apt/keyrings; }
new; echo "deb $U ./" >$L; run; sh /d/s9s-tools.postrm remove; ok "remove keeps the key" [ -e $SH ]; sh /d/s9s-tools.postrm purge; ok "purge keeps it while an entry is left" [ -e $SH ]; rm $L; sh /d/s9s-tools.postrm purge; rc=$?; ok "purge removes it with no entry left" [ ! -e $SH ]
mv $K /tmp/k; new; echo "deb $U ./" >$L; run; ok "key file missing: warned" grep -q "is missing" /tmp/o; mv /tmp/k $K
new; echo "deb [signed-by=\"$R\"] $U ./" >$L; run; ok "quoted signed-by: added" both $R
for v in true 1 on; do new; echo "deb [trusted=$v] $U ./" >$L; run; ok "trusted=$v: nothing" [ ! -e $SH ]; done
new; printf 'Types: deb\nURIs: %s\nSuites: ./\nTrusted: true\n' $U >/etc/apt/sources.list.d/a.sources; run; ok "deb822 Trusted: true: nothing" [ ! -e $SH ]
new; echo "deb https://repo.severalnines.com/s9s-tools jammy/" >$L; run; ok "folder given as the suite: added" [ -e $SH ]
new; printf 'Types: deb\nURIs: https://repo.severalnines.com/s9s-tools\nSuites: jammy/\nSigned-By: %s\n' $R >/etc/apt/sources.list.d/a.sources; run; ok "deb822 with the folder as the suite: added" both $R
new; echo "deb https://repo.severalnines.com/s9s-tools-testing jammy/" >$L; run; ok "testing folder as the suite: nothing" [ ! -e $SH ]
new; echo "deb $U ./" >$L; run; echo "deb http://repo.severalnines.com/deb ubuntu main" >$L; sh /d/s9s-tools.postrm purge; ok "purge keeps it for our main repository" [ -e $SH ]
new; mkdir -p "/etc/apt/keyrings/repo.severalnines.com/s9s-tools"; X=/etc/apt/keyrings/repo.severalnines.com/s9s-tools/x.asc; cp $R $X; echo "deb [signed-by=$X] https://other.example/x/ ./" >$L; run; ok "our address only in the options: nothing" cmp -s /k/obs-release.key $X
new; echo "deb https://notrepo.severalnines.com/s9s-tools/x/ ./" >$L; printf 'Types: deb\nURIs: https://notrepo.severalnines.com/s9s-tools/x/\nSuites: ./\n' >/etc/apt/sources.list.d/a.sources; run; ok "another host that ends in our name: nothing" [ ! -e $SH ]
new; echo "deb https://repo.severalnines.com s9s-tools/jammy/" >$L; run; ok "whole path given as the suite: added" [ -e $SH ]; sh /d/s9s-tools.postrm purge; ok "  purge keeps it" [ -e $SH ]
new; printf 'Types: deb\nURIs: https://other.example/ https://repo.severalnines.com\nSuites: x/ s9s-tools/jammy/\n' >/etc/apt/sources.list.d/a.sources; run; ok "deb822 with several addresses and suites: added" [ -e $SH ]
new; echo "deb $U ./" >/etc/apt/shared; ln -s /etc/apt/shared $L; run; ok "entry in a linked file: added" [ -e $SH ]; sh /d/s9s-tools.postrm purge; ok "  purge keeps it" [ -e $SH ]
new; echo "deb [signed-by=$R,B51E1AF6D2E7C8A46C1B1931FAA7532F3C6934EF] $U ./" >$L; run; ok "keyring with another fingerprint: added" both $R; ok "  warning" grep -q "accepts only the fingerprints" /tmp/o
new; echo "deb [signed-by=$R,B51E1AF6D2E7C8A46C1B1931FAA7532F3C6934EF,6ecdba7b8989015b300a1a0d0a68edceaef699e8!] $U ./" >$L; run; ok "keyring with our fingerprint too: added" both $R; ok "  no warning" sh -c '! grep -q "accepts only" /tmp/o'
echo "$PRETTY_NAME RESULT fail=$F"
exit $F
