require recipes-core/images/unkernel-image-tiny.bb

SUMMARY = "New Year card: unkernel-image-tiny plus the Taipei 101 fireworks"

IMAGE_INSTALL += "newyear"

# The console starts the card instead of a shell.
ROOTFS_POSTPROCESS_COMMAND += "start_card limit_memory"
start_card() {
	sed -i 's#^hvc0::respawn:.*#hvc0::respawn:/usr/bin/welcome#' ${IMAGE_ROOTFS}${sysconfdir}/inittab
	grep -q '^hvc0::respawn:/usr/bin/welcome$' ${IMAGE_ROOTFS}${sysconfdir}/inittab || bbfatal "inittab has changed"
	echo taipei101 > ${IMAGE_ROOTFS}${sysconfdir}/hostname
}

# In MiB, for each program. A phone's browser does not start one that may use 4 GiB.
PROGRAM_MAX_MEMORY ?= "16"
WASM_MAX_MEMORY_PY := "${THISDIR}/../../files/wasm-max-memory.py"
do_rootfs[file-checksums] += "${WASM_MAX_MEMORY_PY}:True"
limit_memory() {
	python3 ${WASM_MAX_MEMORY_PY} ${PROGRAM_MAX_MEMORY} ${IMAGE_ROOTFS}${base_bindir}/busybox ${IMAGE_ROOTFS}${bindir}/newyear
}
