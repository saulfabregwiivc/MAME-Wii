/* Copyright 2013 tueidj All Rights Reserved
 * This code may not be used in any project
 * without explicit permission from the author.
 *
 * Used in MAME Wii with the permission of the author.
 */

#ifndef _WII_VM_H_
#define _WII_VM_H_

#include <stddef.h>
#include <gctypes.h>

#ifdef __cplusplus
extern "C" {
#endif

// VMSize: size of the virtual window; MEMSize: physical RAM used as the page pool
void* VM_Init(size_t VMSize, size_t MEMSize);
void VM_Deinit(void);

// clears entire VM range to zero, unlocks any locked pages
void VM_InvalidateAll(void);

// MAME Wii additions
void* VM_Alloc(size_t size);		// page-aligned block from the virtual window
int VM_Owns(const void* ptr);		// is ptr inside the virtual window?
int VM_IsActive(void);
void VM_GetStats(u32* pageins, u32* pageouts, u32* zerofills, u32* errors, u32* used_bytes);

#ifdef __cplusplus
}
#endif

#endif
