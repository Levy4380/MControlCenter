#!/usr/bin/env bash
# Paso único: cambia la instalación suelta de MControlCenter (install.sh del autor,
# autostart con mcontrolcenter-once, config en /var/lib con ACL y enlaces por
# cuenta) por el paquete del fork. Lo viejo va a /var/backups/mcontrolcenter-<fecha>/.
# Uso: sudo packaging/migrar-desde-instalacion-suelta.sh dist/mcontrolcenter_*.deb
set -euo pipefail
[ "$(id -u)" = 0 ] || { echo "Ejecuta con sudo"; exit 1; }
DEB="$(readlink -f "${1:?falta la ruta al .deb}")"
BK="/var/backups/mcontrolcenter-$(date +%Y%m%d-%H%M%S)"; mkdir -p "$BK"

pkill -x mcontrolcenter && echo "==> ventanas de MControlCenter cerradas" || true

# 1) Config compartida a /etc antes de instalar (el postinst también lo haría).
install -d -o root -g sudo -m 2775 /etc/mcontrolcenter
if [ ! -e /etc/mcontrolcenter/MControlCenter.conf ] && [ -f /var/lib/mcontrolcenter/MControlCenter.conf ]; then
    install -o root -g sudo -m 664 /var/lib/mcontrolcenter/MControlCenter.conf /etc/mcontrolcenter/MControlCenter.conf
    echo "==> config copiada a /etc/mcontrolcenter/MControlCenter.conf"
fi

# 2) Lo suelto que no es del paquete.
for p in /usr/libexec/mcontrolcenter-once /etc/xdg/autostart/mcontrolcenter.desktop /var/lib/mcontrolcenter; do
    [ -e "$p" ] || continue
    mkdir -p "$BK$(dirname "$p")"; mv "$p" "$BK$p"; echo "==> guardado y quitado $p"
done

# 3) Restos en cada cuenta: enlace o copia de la config, autostart propio, lanzador viejo
#    y entrada de menú propia (tapa la del paquete y queda oculta sin el lanzador viejo).
for u in personal tonica; do
    h=$(getent passwd "$u" | cut -d: -f6)
    for rel in .config/MControlCenter.conf .config/autostart/mcontrolcenter.desktop .local/bin/mcontrolcenter-once \
               .local/share/applications/mcontrolcenter.desktop; do
        p="$h/$rel"; [ -e "$p" ] || [ -L "$p" ] || continue
        mkdir -p "$BK/$u/$(dirname "$rel")"; mv "$p" "$BK/$u/$rel"; echo "==> $u: guardado y quitado ~/$rel"
    done
done

# 4) El paquete reemplaza los binarios sueltos de /usr y activa los servicios.
apt-get install -y "$DEB"
systemctl status --no-pager -n 3 mcontrolcenter-apply.service || true
echo "==> copias viejas en $BK"
