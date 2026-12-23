/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_LZMA_STRING_H
#define _LINUX_LZMA_STRING_H
/*
 * lib/lzma (CONFIG_LZMA_COMPRESS/CONFIG_LZMA_DECOMPRESS) is userspace-derived
 * code that still includes <string.h>.  The kernel keeps its string helpers
 * in <linux/string.h>; provide the expected header next to the other lzma
 * shims so the build does not fall back to the libc header.
 */
#include <linux/string.h>
#endif
