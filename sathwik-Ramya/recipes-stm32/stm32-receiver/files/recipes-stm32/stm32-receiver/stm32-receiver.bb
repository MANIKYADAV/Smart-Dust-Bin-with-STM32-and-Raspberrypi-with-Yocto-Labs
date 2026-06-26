SUMMARY = "STM32 Serial Reader"
LICENSE = "CLOSED"

SRC_URI = "file://stm32_receiver.py"

S = "${WORKDIR}"

inherit allarch

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${WORKDIR}/stm32_receiver.py ${D}${bindir}/stm32-receiver
}

RDEPENDS:${PN} = "python3 python3-pyserial"
