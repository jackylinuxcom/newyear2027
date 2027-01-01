SUMMARY = "Taipei 101 fireworks with a greeting, for a terminal"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://newyear.c file://welcome"
S = "${UNPACKDIR}"

do_configure[noexec] = "1"

do_compile() {
	${CC} ${CFLAGS} ${LDFLAGS} -Wall -Wextra -o ${B}/newyear ${S}/newyear.c
}

do_install() {
	install -D -m 0755 ${B}/newyear ${D}${bindir}/newyear
	install -m 0755 ${S}/welcome ${D}${bindir}/welcome
}
