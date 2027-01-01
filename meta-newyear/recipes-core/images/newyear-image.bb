require recipes-core/images/unkernel-image-tiny.bb

SUMMARY = "New Year card: unkernel-image-tiny plus the Taipei 101 fireworks"

IMAGE_INSTALL += "newyear"

# The console starts the card instead of a shell.
ROOTFS_POSTPROCESS_COMMAND += "start_card"
start_card() {
	sed -i 's#^hvc0::respawn:.*#hvc0::respawn:/usr/bin/welcome#' ${IMAGE_ROOTFS}${sysconfdir}/inittab
	grep -q '^hvc0::respawn:/usr/bin/welcome$' ${IMAGE_ROOTFS}${sysconfdir}/inittab || bbfatal "inittab has changed"
	echo taipei101 > ${IMAGE_ROOTFS}${sysconfdir}/hostname
}
