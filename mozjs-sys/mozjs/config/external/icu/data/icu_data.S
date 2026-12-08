/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#if defined(_WIN32) && defined(__i386__)
// Mark the object as SAFESEH-enabled.
.def @feat.00;
.scl 3;
.type 0;
.endef
.global @feat.00
.set @feat.00, 1
#endif

.global ICU_DATA_SYMBOL
#if defined(_WIN32)
.section .rodata, "dr"
#elif defined(__APPLE__)
.data
.const
#elif defined(__wasi__)
.section .rodata,"",@
#else
.section .rodata
#endif
.ascii ICU_DATA_HASH
.balign 16
ICU_DATA_SYMBOL:
#ifdef NEOSYMBIAN_ICU_DATA_STUB
// NeoSymbian: an empty "CmnD" package (ICU's stubdata). The data is a file cut
// to en, hy, ru that intl/components/src/ICU4CLibrary.cpp reads at JS_Init.
.short 32                  // MappedData: headerSize
.byte 0xda, 0x27           //   magic
.short 20, 0               // UDataInfo: size, reserved
.byte 0, 0, 2, 0           //   little endian, ASCII, sizeof(UChar), reserved
.ascii "CmnD"              //   dataFormat
.byte 1, 0, 0, 0           //   formatVersion
.byte 0, 0, 0, 0           //   dataVersion
.space 8                   // padding to headerSize
.long 0                    // TOC: no items
#else
.incbin ICU_DATA_FILE
#endif
#ifdef __wasi__
.size ICU_DATA_SYMBOL, . - ICU_DATA_SYMBOL
#endif
