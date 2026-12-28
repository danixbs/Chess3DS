/* OpenDSP v1.3.1, BSD-2-Clause. See assets/opendsp/LICENSE. */
.section .rodata.opendsp,"a",%progbits
.balign 16
.global opendsp_image
.global opendsp_image_end
opendsp_image:
.incbin "assets/opendsp/opendsp.cdc"
opendsp_image_end:
.section .note.GNU-stack,"",%progbits
