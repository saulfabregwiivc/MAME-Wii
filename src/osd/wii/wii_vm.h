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

// where the pagefile lives
#define VM_BACKEND_NAND		0		// NAND (ISFS): the default and always available
#define VM_BACKEND_SD		1		// file on the SD card (needs -DWII_VM_SELECT)
#define VM_BACKEND_USB		2		// file on the USB drive (needs -DWII_VM_SELECT)

// VMSize: size of the virtual window; MEMSize: physical RAM used as the page pool.
// With the pagefile in the NAND the window is limited to VM_NAND_MAX_WINDOW (VM_Init
// lowers VMSize if the pagefile ends up in the NAND); SD/USB use the size requested.
#define VM_NAND_MAX_WINDOW	(48 * 1024 * 1024)
void* VM_Init(size_t VMSize, size_t MEMSize);
void VM_Deinit(void);

// clears entire VM range to zero, unlocks any locked pages
void VM_InvalidateAll(void);

// MAME Wii additions
void* VM_Alloc(size_t size);		// page-aligned block from the virtual window
int VM_Owns(const void* ptr);		// is ptr inside the virtual window?
int VM_IsActive(void);
size_t VM_GetWindowSize(void);		// size of the virtual window in use (0 if off)
int VM_GetBackend(void);			// backend of the pagefile in use (VM_BACKEND_*)
#ifdef WII_VM_VERIFY
void VM_GetVerify(u32* bad, u32* first_page);	// pages read back with a different checksum than written
#endif
#ifdef WII_VM_SELECT
void VM_SetBackend(int backend);		// choose the backend for the next VM_Init
#endif
void VM_GetStats(u32* pageins, u32* pageouts, u32* zerofills, u32* errors, u32* used_bytes);

#ifdef __cplusplus
}
#endif

#endif
