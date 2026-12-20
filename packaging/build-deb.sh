#!/usr/bin/env bash
# Compila MControlCenter en un Debian igual al del equipo (Docker) y arma el .deb.
# Uso: packaging/build-deb.sh   → deja dist/mcontrolcenter_<versión>_amd64.deb
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CODENAME="$(. /etc/os-release && echo "$VERSION_CODENAME")"
# Número de commits primero: así cada build nuevo es una versión mayor para apt.
REV="r$(git -C "$REPO" rev-list --count HEAD).$(git -C "$REPO" rev-parse --short HEAD)"
[ -z "$(git -C "$REPO" status --porcelain -- src packaging CMakeLists.txt)" ] || REV="$REV.cambios"
mkdir -p "$REPO/dist"
docker run --rm -v "$REPO:/src:ro" -v "$REPO/dist:/out" -e HOST_UID="$(id -u)" -e HOST_GID="$(id -g)" -e REV="$REV" \
    "debian:$CODENAME" bash -euo pipefail -c '
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
    build-essential cmake qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools dpkg-dev file >/dev/null
cp -r /src /build && cd /build && rm -rf build dist
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build --parallel >/dev/null
VERSION=$(grep -oP "(?<=MControlCenter VERSION )[0-9.]*" CMakeLists.txt)+sistema.$REV
P=/pkg
install -Dm755 build/mcontrolcenter                  $P/usr/bin/mcontrolcenter
install -Dm755 build/helper/mcontrolcenter-helper    $P/usr/libexec/mcontrolcenter-helper
install -Dm644 resources/mcontrolcenter.desktop      $P/usr/share/applications/mcontrolcenter.desktop
install -Dm644 resources/mcontrolcenter.svg          $P/usr/share/icons/hicolor/scalable/apps/mcontrolcenter.svg
install -Dm644 src/helper/mcontrolcenter-helper.conf $P/usr/share/dbus-1/system.d/mcontrolcenter-helper.conf
install -Dm644 src/helper/mcontrolcenter.helper.service $P/usr/share/dbus-1/system-services/mcontrolcenter.helper.service
install -Dm644 packaging/systemd/mcontrolcenter-apply.service        $P/usr/lib/systemd/system/mcontrolcenter-apply.service
install -Dm644 packaging/systemd/mcontrolcenter-apply-resume.service $P/usr/lib/systemd/system/mcontrolcenter-apply-resume.service
strip --strip-unneeded $P/usr/bin/mcontrolcenter $P/usr/libexec/mcontrolcenter-helper
mkdir -p $P/DEBIAN debian
cp packaging/debian/postinst packaging/debian/prerm packaging/debian/postrm $P/DEBIAN/
# Dependencias reales a partir de las bibliotecas enlazadas.
printf "Source: mcontrolcenter\n\nPackage: mcontrolcenter\nArchitecture: amd64\n" > debian/control
DEPS=$(dpkg-shlibdeps -O $P/usr/bin/mcontrolcenter $P/usr/libexec/mcontrolcenter-helper 2>/dev/null | sed "s/^shlibs:Depends=//")
sed -e "s/@VERSION@/$VERSION/" -e "s/@DEPENDS@/$DEPS, dbus, systemd/" packaging/debian/control.in > $P/DEBIAN/control
dpkg-deb --root-owner-group --build $P /out/mcontrolcenter_${VERSION}_amd64.deb
chown "$HOST_UID:$HOST_GID" /out/*.deb
'
ls -la "$REPO/dist"
