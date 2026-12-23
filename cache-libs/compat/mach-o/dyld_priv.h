/*
 * The few declarations of dyld's private <mach-o/dyld_priv.h> that libxml2 uses.
 * The two version sets are the values Apple's libxml2 passes on macOS 26.7.2 (read
 * from __linkedOnOrAfter*_block_invoke): platform 0xffffffff is "the set of this year".
 * SPDX-License-Identifier: BSD-2-Clause
 */
#ifndef PEAR_DYLD_PRIV_H
#define PEAR_DYLD_PRIV_H

#include <stdbool.h>
#include <stdint.h>
#include <mach-o/dyld.h>

typedef struct {
	uint32_t platform;
	uint32_t version;
} dyld_build_version_t;

#define dyld_fall_2022_os_versions	((dyld_build_version_t){ 0xffffffff, 0x07e60901 })
#define dyld_fall_2023_os_versions	((dyld_build_version_t){ 0xffffffff, 0x07e70901 })
#define dyld_2024_SU_E_os_versions	((dyld_build_version_t){ 0xffffffff, 0x07e80400 })
#define DYLD_MACOSX_VERSION_10_9	0x000a0900

extern char *__progname;
extern bool dyld_program_sdk_at_least(dyld_build_version_t version);
extern bool dyld_program_minos_at_least(dyld_build_version_t version);
extern uint32_t dyld_get_program_sdk_version(void);

#endif
