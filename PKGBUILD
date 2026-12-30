# ソースツリー直下で: makepkg -si
pkgname=big-fat-fish-jobs
pkgver=1.2.0
pkgrel=1
pkgdesc="The Big Fat Fish's Odd Jobs - a parry-focused 3D sword-fighting game (大肥魚のお仕事)"
arch=('x86_64')
url="https://github.com/gloomydog/big-fat-fish-jobs"
license=('MIT' 'OFL-1.1' 'custom:M+')
depends=('sdl2' 'libglvnd' 'glibc')
makedepends=('gcc' 'make' 'pkgconf')
options=('!debug' '!lto')
build() {
  cd "$startdir"
  make clean
  make -j"$(nproc)" shionari-gl
}
package() {
  cd "$startdir"
  make DESTDIR="$pkgdir" PREFIX=/usr install
  install -Dm644 LICENSE "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
  install -Dm644 tools/FONT_LICENSE "$pkgdir/usr/share/licenses/$pkgname/FONT_LICENSE"
  install -Dm644 tools/FONT_LICENSE_FUSION_PIXEL "$pkgdir/usr/share/licenses/$pkgname/FONT_LICENSE_FUSION_PIXEL"
}
