#!/bin/sh
# 配布物を dist/ に作る。  tools/release.sh [arch] [deb] [win]   (何も付けなければ全部)
# どれも podman の中で作る (arch: Arch Linux  deb・win: Debian 12)。win は SDL2 の開発用一式を libsdl-org の配布から取る
set -eu
cd "$(dirname "$0")/.."; R=$PWD; V=$(sed -n 's/^pkgver=//p' PKGBUILD); N=big-fat-fish-jobs; mkdir -p dist
SDLV=2.32.10; SDLSUM=83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2
image(){ podman build -q -t "bff-$1" -f "tools/Containerfile.$1" tools >/dev/null; }
# 作業は写しの上で行い、手元の木を汚さない
copy(){ rm -rf "$1"; mkdir -p "$1"; cp -r Makefile PKGBUILD LICENSE assets src src3 srcgl tools "$1"; }
arch(){ d=$(mktemp -d); copy "$d/a"; image arch
  podman run --rm -v "$d/a:/w" -w /w bff-arch sh -euc '
    useradd -m b; cp -r /w /home/b/w; chown -R b /home/b/w
    su b -c "cd ~/w && PACKAGER=\"gloomydog <250880056+gloomydog@users.noreply.github.com>\" makepkg -f --noconfirm"; cp /home/b/w/*.pkg.tar.zst /w/out.zst'
  cp "$d/a/out.zst" "dist/$N-$V-1-x86_64.pkg.tar.zst"; rm -rf "$d"; }
deb(){ d=$(mktemp -d); copy "$d/a"; image debian
  podman run --rm -v "$d/a:/w" -w /w bff-debian sh -euc '
    make -s -j"$(nproc)" shionari-gl; p=/w/pkg; make -s DESTDIR=$p PREFIX=/usr install; strip $p/usr/bin/shionari-gl; mv $p/usr/bin $p/usr/games
    D=$p/usr/share/doc/'$N'; mkdir -p $D $p/DEBIAN debian
    { echo "Upstream: https://github.com/gloomydog/'$N'"; echo; cat LICENSE; echo; echo "== PixelMplus12 (M+ BITMAP FONTS) =="; cat tools/FONT_LICENSE; echo; echo "== Fusion Pixel Font =="; cat tools/FONT_LICENSE_FUSION_PIXEL; } >$D/copyright
    echo "Source: '$N'" >debian/control; deps=$(dpkg-shlibdeps -O $p/usr/games/shionari-gl 2>/dev/null | sed "s/^shlibs:Depends=//")
    cat >$p/DEBIAN/control <<X
Package: '$N'
Version: '$V'-1
Architecture: amd64
Maintainer: gloomydog <250880056+gloomydog@users.noreply.github.com>
Installed-Size: $(du -sk $p/usr | cut -f1)
Depends: $deps
Section: games
Priority: optional
Homepage: https://github.com/gloomydog/'$N'
Description: parry-focused 3D sword-fighting game
 A whale maid armed with a rice paddle and a silver washtub duels four
 bosses. Written in C with SDL2 and OpenGL 3.3, without a game engine.
X
    find $p -type d -exec chmod 755 {} +; dpkg-deb --root-owner-group -b $p /w/out.deb'
  mv "$d/a/out.deb" "dist/${N}_$V-1_amd64.deb"; rm -rf "$d"; }
# Windows 版の署名。鍵と証明書はリポジトリの外に置く。SIGN_KEY・SIGN_CRT (PEM) で、認証局の証明書に替えられる。その時は SIGN_TS に時刻の証明の URL も渡す
# 何も無ければ自己署名の証明書を作る。自己署名では改変の有無は分かるが、Windows の警告 (SmartScreen) は消えない
KD=${XDG_CONFIG_HOME:-$HOME/.config}/$N; SIGN_KEY=${SIGN_KEY:-$KD/sign.key}; SIGN_CRT=${SIGN_CRT:-$KD/sign.crt}
sign(){
  if [ ! -f "$SIGN_KEY" ] && [ ! -f "$SIGN_CRT" ]; then mkdir -p "$KD"; (umask 077; openssl req -x509 -newkey rsa:3072 -sha256 -nodes -days 3650 -subj "/CN=gloomydog" -addext "keyUsage=critical,digitalSignature" -addext "extendedKeyUsage=codeSigning" -addext "basicConstraints=critical,CA:FALSE" -keyout "$SIGN_KEY" -out "$SIGN_CRT" 2>/dev/null); fi
  podman run --rm -v "$1:/w" -v "$SIGN_KEY:/k:ro" -v "$SIGN_CRT:/c:ro" bff-debian osslsigncode sign -h sha256 -certs /c -key /k -n "The Big Fat Fish's Odd Jobs" ${SIGN_TS:+-ts "$SIGN_TS"} -in /w/shionari-gl.exe -out /w/signed.exe
  mv -f "$1/signed.exe" "$1/shionari-gl.exe"; }
win(){ d=$(mktemp -d); copy "$d/a"; image debian; c=${XDG_CACHE_HOME:-$HOME/.cache}/$N; f=SDL2-devel-$SDLV-mingw.tar.gz; mkdir -p "$c"
  [ -f "$c/$f" ] || curl -fsSL -o "$c/$f" "https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/$f"
  echo "$SDLSUM  $c/$f" | sha256sum -c --quiet; mkdir "$d/sdl"; tar xf "$c/$f" -C "$d/sdl"
  podman run --rm -v "$d/a:/w" -v "$d/sdl/SDL2-$SDLV:/sdl:ro" -w /w bff-debian sh -c 'make -s -j"$(nproc)" win SDL2WIN=/sdl/x86_64-w64-mingw32'
  sign "$d/a"
  o="$d/$N-$V"; mkdir "$o"; cp "$d/a/shionari-gl.exe" "$d/sdl/SDL2-$SDLV/x86_64-w64-mingw32/bin/SDL2.dll" "$o"; cp "$d/sdl/SDL2-$SDLV/LICENSE.txt" "$o/LICENSE-SDL2.txt"; cp LICENSE "$o/LICENSE.txt"; cp tools/FONT_LICENSE "$o/LICENSE-PixelMplus.txt"; cp tools/FONT_LICENSE_FUSION_PIXEL "$o/LICENSE-FusionPixel.txt"
  z="$R/dist/$N-$V-windows-x64.zip"; rm -f "$z"; (cd "$d" && python3 -m zipfile -c "$z" "$N-$V"); rm -rf "$d"; }
[ $# -gt 0 ] || set -- arch deb win
for t in "$@"; do "$t"; done; ls -l dist
