/* Copyright 2013 tueidj All Rights Reserved
 * This code may not be used in any project
 * without explicit permission from the author.
 *
 * Used in MAME Wii with the permission of the author.
 * Adapted for MAME Wii: no progress bar/video init, physical pool taken from
 * the MAME heaps, lazily grown pagefile, a small bump allocator for the
 * virtual window (VM_Alloc), safer init/deinit so it can be repeated for
 * every machine, paging statistics, and (with -DWII_VM_SELECT) a choice of
 * pagefile device: NAND (default), SD or USB. On SD/USB the pagefile is
 * extended and fsync'ed when a block is allocated, not while paging.
 */

#ifdef WII_VM

#include <gccore.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <errno.h>
#include <ogc/machine/processor.h>

#include <string.h>
#ifdef WII_VM_SELECT
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

#include "wii_vm.h"
#include "wiimisc.h"

// maximum virtual memory size
#define MAX_VM_SIZE      (256*1024*1024)
// maximum physical memory size (virt_map stores the physical page index in 12 bits)
#define MAX_MEM_SIZE     (  15*1024*1024)
// minimum physical memory size
#define MIN_MEM_SIZE     (256*1024)
// page size as defined by hardware
#define PAGE_SIZE        4096
#define PAGE_MASK        (~(PAGE_SIZE-1))

#define VM_VSID          0
#define VM_SEGMENT       0x70000000

// use 64KB for PTEs
#define HTABMASK         0
#define PTE_SIZE         ((HTABMASK+1)*65536)
#define PTE_COUNT        (PTE_SIZE>>3)

#define VM_FILENAME      "/tmp/pagefile.sys"
#ifdef WII_VM_SELECT
// pagefile on a FAT device (the mame folder is created by MAME Wii on startup)
#define VM_FILENAME_SD   "sd:/" WII_MAME_DIR "/pagefile.sys"
#define VM_FILENAME_USB  "usb:/" WII_MAME_DIR "/pagefile.sys"
#endif

// keeps a record of each currently mapped page
typedef union
{
	u32 data;
	struct
	{
		// is this a valid physical page?
		u32 valid      :  1;
		// can this page be flushed?
		u32 locked     :  1;
		// does this page contain changes?
		u32 dirty      :  1;
		// PTE for this physical page
		u32 pte_index  : 13;
		// virtual page index for this physical page
		u32 page_index : 16;
	};
} p_map;

// maps VM addresses to mapped pages
typedef struct
{
	// data must be fetched when paging in?
	u16 committed  :  1;
	// physical page index for this virtual page
	u16 p_map_index: 12;
} vm_map;

typedef union
{
	u32 data[2];
	struct
	{
		u32 valid  :  1;
		u32 VSID   : 24;
		u32 hash   :  1;
		u32 API    :  6;

		u32 RPN    : 20;
		u32 pad0   :  3;
		u32 R      :  1;
		u32 C      :  1;
		u32 WIMG   :  4;
		u32 pad1   :  1;
		u32 PP     :  2;
	};
} PTE;
typedef PTE* PTEG;

typedef u8 vm_page[PAGE_SIZE];

static p_map phys_map[4096];
static vm_map virt_map[65536];
static u16 pmap_max, pmap_head;

static PTE* HTABORG;
static vm_page* VM_Base;
static vm_page* MEM_Base = NULL;
static void* mem_raw = NULL;

static int pagefile_fd = -1;
static u32 pagefile_len = 0;
static int pf_backend = VM_BACKEND_NAND;			// backend of the open pagefile
#ifdef WII_VM_SELECT
static int pf_choice = VM_BACKEND_NAND;				// backend requested with VM_SetBackend
static const char* pf_path = NULL;					// path of the pagefile when it is a FAT file
#endif
static mutex_t vm_mutex = LWP_MUTEX_NULL;
static u32 vm_initialized = 0;
static int vm_atexit_done = 0;

// bump allocator inside the virtual window
static u32 vm_next = 0, vm_end = 0;

#ifdef WII_VM_VERIFY
// Debug aid (-DWII_VM_VERIFY): a checksum of every page written to the pagefile, checked
// when the page is read back. A mismatch means the paging itself corrupted the data.
static u32* page_sum = NULL;
static u32 st_verify_bad = 0, st_verify_first = 0xFFFFFFFF;

static u32 page_checksum(const void* page)
{
	const u32* w = (const u32*)page;
	u32 s = 0x9E3779B9;
	int i;

	for (i = 0; i < PAGE_SIZE/4; i++)
		s = ((s << 5) | (s >> 27)) ^ w[i];
	return s | 1;		// never 0: 0 means "no checksum yet"
}
#endif

// statistics (read with VM_GetStats)
static u32 st_pageins = 0, st_pageouts = 0, st_zerofills = 0, st_errors = 0;

// zeroes used to grow the pagefile
static u8 zero_buf[16384] __attribute__((aligned(32)));

static __inline__ void tlbie(void* p)
{
	asm volatile("tlbie %0" :: "r"(p));
}

static u16 locate_oldest(void)
{
	u16 head = pmap_head;

	for(;;++head)
	{
		PTE *p;

		if (head >= pmap_max)
			head = 0;

		if (!phys_map[head].valid || phys_map[head].locked)
			continue;

		p = HTABORG+phys_map[head].pte_index;
		tlbie(VM_Base+phys_map[head].page_index);

		if (p->C)
		{
			p->C = 0;
			phys_map[head].dirty = 1;
			continue;
		}

		if (p->R)
		{
			p->R = 0;
			continue;
		}

		p->data[0] = 0;

		pmap_head = head+1;
		return head;
	}
}

static PTE* StorePTE(PTEG pteg, u32 virtual, u32 physical, u8 WIMG, u8 PP, int secondary)
{
	int i;
	PTE p = {{0}};

	p.valid = 1;
	p.VSID = VM_VSID;
	p.hash = secondary ? 1:0;
	p.API = virtual >> 22;
	p.RPN = physical >> 12;
	p.WIMG = WIMG;
	p.PP = PP;

	for (i=0; i < 8; i++)
	{
		if (pteg[i].data[0] == p.data[0]) { }
		else if (pteg[i].valid)
			continue;

		asm volatile("tlbie %0" : : "r"(virtual));
		pteg[i].data[1] = p.data[1];
		pteg[i].data[0] = p.data[0];
		return pteg+i;
	}

	return NULL;
}

static PTEG CalcPTEG(u32 virtual, int secondary)
{
	uint32_t segment_index = (virtual >> 12) & 0xFFFF;
	u32 ptr = MEM_VIRTUAL_TO_PHYSICAL(HTABORG);
	u32 hash = segment_index ^ VM_VSID;

	if (secondary) hash = ~hash;

	hash &= (HTABMASK << 10) | 0x3FF;
	ptr |= hash << 6;

	return (PTEG)MEM_PHYSICAL_TO_K0(ptr);
}

static PTE* insert_pte(u16 index, u32 physical, u8 WIMG, u8 PP)
{
	PTE *pte;
	int i;
	u32 virtual = (u32)(VM_Base+index);

	for (i=0; i < 2; i++)
	{
		PTEG pteg = CalcPTEG(virtual, i);
		pte = StorePTE(pteg, virtual, physical, WIMG, PP, i);
		if (pte)
			return pte;
	}

	return NULL;
}

static void tlbia(void)
{
	int i;
	for (i=0; i < 64; i++)
		asm volatile("tlbie %0" :: "r" (i*PAGE_SIZE));
}

//============================================================
//  pagefile backends
//
//  NAND: ISFS file in /tmp (always available, the default).
//  SD/USB (only with -DWII_VM_SELECT): a normal file through libfat.
//  The functions below are also called from the DSI handler.
//  Using libfat there is only safe while nothing else is inside
//  libfat on the same thread; osd_read/osd_write (wiifile.c) never
//  read into or write from the virtual window directly for that reason.
//============================================================

static int pf_raw_write(u32 off, const void* buf, u32 len)
{
#ifdef WII_VM_SELECT
	if (pf_backend != VM_BACKEND_NAND)
		return (lseek(pagefile_fd, off, SEEK_SET) == (off_t)off
			&& write(pagefile_fd, buf, len) == (int)len) ? 0 : -1;
#endif
	return (ISFS_Seek(pagefile_fd, off, SEEK_SET) >= 0
		&& ISFS_Write(pagefile_fd, buf, len) == (s32)len) ? 0 : -1;
}

static int pf_raw_read(u32 off, void* buf, u32 len)
{
#ifdef WII_VM_SELECT
	if (pf_backend != VM_BACKEND_NAND)
		return (lseek(pagefile_fd, off, SEEK_SET) == (off_t)off
			&& read(pagefile_fd, buf, len) == (int)len) ? 0 : -1;
#endif
	return (ISFS_Seek(pagefile_fd, off, SEEK_SET) >= 0
		&& ISFS_Read(pagefile_fd, buf, len) == (s32)len) ? 0 : -1;
}

// the file grows on demand (so loading is not delayed by writing the whole file
// up front): only the gap between the current end and 'upto' is filled with zeros
static int pf_fill_to(u32 upto)
{
	while (pagefile_len < upto)
	{
		u32 n = upto - pagefile_len;

		if (n > sizeof(zero_buf))
			n = sizeof(zero_buf);
		if (pf_raw_write(pagefile_len, zero_buf, n) != 0)
			return -1;
		pagefile_len += n;
	}
	return 0;
}

// write at 'off'; the data itself extends the file (no zeros are written first)
static int pf_write(u32 off, const void* buf, u32 len)
{
	if (pf_fill_to(off) != 0)
		return -1;
	if (pf_raw_write(off, buf, len) != 0)
		return -1;
	if (off + len > pagefile_len)
		pagefile_len = off + len;
	return 0;
}

#ifdef WII_VM_SELECT
// FAT devices only: extend the file to 'upto' bytes now and commit the new size and
// cluster chain to the disk with fsync. Called from VM_Alloc (normal context), so that
// while the machine runs the page faults only overwrite clusters that already exist and
// never change the FAT or the directory entry.
static int pf_reserve(u32 upto)
{
	// a big temporary zero buffer makes reserving large blocks (bitmaps) much faster;
	// the small static one is the fallback
	const u32 bigsize = 256 * 1024;
	u8* buf;
	u32 bufsize;
	int result = 0;

	if (pagefile_len >= upto)
		return 0;

	buf = (u8*)malloc(bigsize);
	if (buf != NULL)
	{
		memset(buf, 0, bigsize);
		bufsize = bigsize;
	}
	else
	{
		buf = zero_buf;
		bufsize = sizeof(zero_buf);
	}

	while (pagefile_len < upto)
	{
		u32 n = upto - pagefile_len;

		if (n > bufsize)
			n = bufsize;
		if (pf_raw_write(pagefile_len, buf, n) != 0)
		{
			result = -1;
			break;
		}
		pagefile_len += n;
	}
	if (buf != zero_buf)
		free(buf);

	if (result == 0 && fsync(pagefile_fd) != 0)
		result = -1;
	return result;
}
#endif

// creates an empty pagefile; returns 0 on success
static int pf_open(void)
{
	pagefile_len = 0;

#ifdef WII_VM_SELECT
	if (pf_choice != VM_BACKEND_NAND)
	{
		pf_path = (pf_choice == VM_BACKEND_SD) ? VM_FILENAME_SD : VM_FILENAME_USB;
		pagefile_fd = open(pf_path, O_RDWR | O_CREAT | O_TRUNC, 0666);
		if (pagefile_fd >= 0)
		{
			pf_backend = pf_choice;
			return 0;
		}
		// can't use that device: fall back to the NAND
		pagefile_fd = -1;
		pf_path = NULL;
	}
#endif
	pf_backend = VM_BACKEND_NAND;
	ISFS_Initialize();
	// start from an empty pagefile (a previous run may have left one behind)
	ISFS_Delete(VM_FILENAME);
	// doesn't matter if this fails, will be caught when file is opened
	ISFS_CreateFile(VM_FILENAME, 0, ISFS_OPEN_RW, ISFS_OPEN_RW, ISFS_OPEN_RW);
	pagefile_fd = ISFS_Open(VM_FILENAME, ISFS_OPEN_RW);
	return (pagefile_fd < 0) ? -1 : 0;
}

// closes and deletes the pagefile
static void pf_close(void)
{
	if (pagefile_fd < 0)
		return;
#ifdef WII_VM_SELECT
	if (pf_backend != VM_BACKEND_NAND)
	{
		close(pagefile_fd);
		if (pf_path != NULL)
			unlink(pf_path);
		pf_path = NULL;
		pagefile_fd = -1;
		return;
	}
#endif
	ISFS_Close(pagefile_fd);
	pagefile_fd = -1;
	ISFS_Delete(VM_FILENAME);
}

/* This definition is wrong, pHndl does not take frame_context* as a parameter,
 * it has to adjust the stack pointer and finish filling frame_context itself
 */
void __exception_sethandler(u32 nExcept, void (*pHndl)(frame_context*));
extern void default_exceptionhandler();
// use our own exception stub because libogc stupidly requires it
extern void dsi_handler();

void* VM_Init(size_t VMSize, size_t MEMSize)
{
	u32 i;
	u16 index, v_index;

	if (vm_initialized)
	{
		vm_initialized++;
		return VM_Base;
	}

	// parameter checking
	if (VMSize>MAX_VM_SIZE || MEMSize<MIN_MEM_SIZE || MEMSize>MAX_MEM_SIZE)
	{
		errno = EINVAL;
		return NULL;
	}

	VMSize = (VMSize+PAGE_SIZE-1)&PAGE_MASK;
	MEMSize = (MEMSize+PAGE_SIZE-1)&PAGE_MASK;
	VM_Base = (vm_page*)(0x80000000 - VMSize);
	pmap_max = MEMSize / PAGE_SIZE + 16;

	if (VMSize <= MEMSize)
	{
		errno = EINVAL;
		return NULL;
	}

	if (LWP_MutexInit(&vm_mutex, 0) != 0)
	{
		errno = ENOLCK;
		return NULL;
	}

	if (pf_open() != 0)
	{
		LWP_MutexDestroy(vm_mutex);
		vm_mutex = LWP_MUTEX_NULL;
		errno = ENOENT;
		return NULL;
	}
	st_pageins = st_pageouts = st_zerofills = st_errors = 0;
#ifdef WII_VM_VERIFY
	st_verify_bad = 0;
	st_verify_first = 0xFFFFFFFF;
	page_sum = (u32*)calloc(65536, sizeof(u32));
#endif

	// a pagefile in the NAND keeps the small window; SD/USB may use the full size
	if (pf_backend == VM_BACKEND_NAND && VMSize > VM_NAND_MAX_WINDOW)
	{
		VMSize = VM_NAND_MAX_WINDOW;
		VM_Base = (vm_page*)(0x80000000 - VMSize);
	}

	// physical pool (+ the hash table). Taken from the MAME heaps (MEM2 or the big
	// MEM1 heap) and aligned here to a page.
	MEMSize += PTE_SIZE;
	mem_raw = malloc(MEMSize + PAGE_SIZE);

	if (mem_raw==NULL)
	{
		pf_close();
		LWP_MutexDestroy(vm_mutex);
		vm_mutex = LWP_MUTEX_NULL;
		errno = ENOMEM;
		return NULL;
	}
	MEM_Base = (vm_page*)(((u32)mem_raw + PAGE_SIZE - 1) & PAGE_MASK);

	tlbia();
	DCZeroRange(MEM_Base, MEMSize);
	HTABORG = (PTE*)(((u32)MEM_Base+0xFFFF)&~0xFFFF);

	// initial commit: map pmap_max pages to fill PTEs with valid RPNs
	for (index=0,v_index=0; index<pmap_max; ++index,++v_index)
	{
		if ((PTE*)(MEM_Base+index) == HTABORG)
		{
			for (i=0; i<(PTE_SIZE/PAGE_SIZE); ++i,++index)
				phys_map[index].valid = 0;

			--index, --v_index;
			continue;
		}

		phys_map[index].valid = 1;
		phys_map[index].locked = 0;
		phys_map[index].dirty = 0;
		phys_map[index].page_index = v_index;
		phys_map[index].pte_index = insert_pte(v_index, MEM_VIRTUAL_TO_PHYSICAL(MEM_Base+index), 0, 0b10) - HTABORG;
		virt_map[v_index].committed = 0;
		virt_map[v_index].p_map_index = index;
	}

	// all indexes up to 65536
	for (; v_index; ++v_index)
	{
		virt_map[v_index].committed = 0;
		virt_map[v_index].p_map_index = pmap_max;
	}

	pmap_head = 0;

	// set SDR1
	mtspr(25, MEM_VIRTUAL_TO_PHYSICAL(HTABORG)|HTABMASK);
	// enable SR
	asm volatile("mtsrin %0,%1" :: "r"(VM_VSID), "r"(VM_Base));
	// hook DSI
	__exception_sethandler(EX_DSI, dsi_handler);

	vm_next = (u32)VM_Base;
	vm_end = 0x80000000;

	if (!vm_atexit_done)
	{
		atexit(VM_Deinit);
		vm_atexit_done = 1;
	}

	vm_initialized = 1;

	return VM_Base;
}

void VM_Deinit(void)
{
	if (!vm_initialized)
		return;
	if (--vm_initialized)
		return;

	// disable SR
	asm volatile("mtsrin %0,%1" :: "r"(0x80000000), "r"(VM_Base));
	// restore default DSI handler
	__exception_sethandler(EX_DSI, default_exceptionhandler);

	tlbia();
#ifdef WII_VM_VERIFY
	free(page_sum);
	page_sum = NULL;
#endif
	free(mem_raw);
	mem_raw = NULL;
	MEM_Base = NULL;
	vm_next = vm_end = 0;

	if (vm_mutex != LWP_MUTEX_NULL)
	{
		LWP_MutexDestroy(vm_mutex);
		vm_mutex = LWP_MUTEX_NULL;
	}

	pf_close();
}

//============================================================
//  VM_Alloc / VM_Owns / VM_GetStats  (MAME Wii additions)
//============================================================

// Allocates a page-aligned block from the virtual window. Blocks are never
// freed individually; everything is released by VM_Deinit.
void* VM_Alloc(size_t size)
{
	u32 p;

	if (!vm_initialized || size == 0)
		return NULL;

	size = (size + PAGE_SIZE - 1) & PAGE_MASK;
	LWP_MutexLock(vm_mutex);
	if (size > vm_end - vm_next)
	{
		LWP_MutexUnlock(vm_mutex);
		return NULL;
	}
	p = vm_next;
	vm_next += size;
#ifdef WII_VM_SELECT
	// SD/USB: reserve the disk space for the block now (see pf_reserve); if the disk
	// is full the allocation fails and MAME reports the lack of memory as usual
	if (pf_backend != VM_BACKEND_NAND && pf_reserve(vm_next - (u32)VM_Base) != 0)
	{
		vm_next = p;
		LWP_MutexUnlock(vm_mutex);
		return NULL;
	}
#endif
	LWP_MutexUnlock(vm_mutex);
	return (void*)p;
}

int VM_Owns(const void* ptr)
{
	return vm_initialized && (u32)ptr >= (u32)VM_Base && (u32)ptr < vm_end;
}

int VM_IsActive(void)
{
	return vm_initialized != 0;
}

#ifdef WII_VM_VERIFY
void VM_GetVerify(u32* bad, u32* first_page)
{
	if (bad) *bad = st_verify_bad;
	if (first_page) *first_page = st_verify_first;
}
#endif

int VM_GetBackend(void)
{
	return pf_backend;
}

size_t VM_GetWindowSize(void)
{
	return vm_initialized ? vm_end - (u32)VM_Base : 0;
}

#ifdef WII_VM_SELECT
void VM_SetBackend(int backend)
{
	pf_choice = backend;
}
#endif

void VM_GetStats(u32* pageins, u32* pageouts, u32* zerofills, u32* errors, u32* used_bytes)
{
	if (pageins) *pageins = st_pageins;
	if (pageouts) *pageouts = st_pageouts;
	if (zerofills) *zerofills = st_zerofills;
	if (errors) *errors = st_errors;
	if (used_bytes) *used_bytes = vm_initialized ? vm_next - (u32)VM_Base : 0;
}

void VM_InvalidateAll(void)
{
	u16 index;
	u32 irq;

	if (!vm_initialized)
		return;

	LWP_MutexLock(vm_mutex);

	_CPU_ISR_Disable(irq);

	tlbia();

	for (index=0; index < pmap_max; index++)
	{
		if (phys_map[index].valid)
		{
			PTE *p = HTABORG+phys_map[index].pte_index;

			// clear reference bits
			p->R = 0;
			p->C = 0;
			// unlock
			phys_map[index].locked = 0;
			// page is clean
			phys_map[index].dirty = 0;
			// clear physical memory
			DCZeroRange(MEM_Base+index, PAGE_SIZE);
		}

		virt_map[index].committed = 0;
	}

	for (; index; index++)
		virt_map[index].committed = 0;

	pmap_head = 0;

	_CPU_ISR_Restore(irq);

	LWP_MutexUnlock(vm_mutex);
}

int vm_dsi_handler(frame_context* state, u32 dsisr_val)
{
	u16 virt_index;
	u16 phys_index;
	u16 flush_v_index;

	if (state->DAR<(u32)VM_Base || state->DAR>=0x80000000)
		return 0;
	if ((dsisr_val&~0x02000000)!=0x40000000)
		return 0;
	if (!vm_initialized)
		return 0;

	LWP_MutexLock(vm_mutex);

	state->DAR &= ~0xFFF;
	virt_index = (vm_page*)state->DAR - VM_Base;

	phys_index = locate_oldest();

	// purge phys_index if it's dirty
	if (phys_map[phys_index].dirty)
	{
		unsigned int pages_to_flush;

		flush_v_index = phys_map[phys_index].page_index;
		virt_map[flush_v_index].committed = 1;
		// mark this virtual page as unmapped
		virt_map[flush_v_index].p_map_index = pmap_max;
		phys_map[phys_index].dirty = 0;

		// optimize by flushing up to four dirty pages at once
		// try with 64. We gain a few seconds. Is it safe?
		for (pages_to_flush=1; pages_to_flush < 64; pages_to_flush++)
		{
			PTE *p;

			// check for end of physical mem
			if (phys_index+pages_to_flush >= pmap_max)
				break;

			// check for p_map hole
			if (!phys_map[pmap_head].valid)
				break;

			// make sure physical pages hold consecutive virtual pages
			if (phys_map[pmap_head].page_index != flush_v_index+pages_to_flush)
				break;

			// page should only be flushed if it's dirty
			p = HTABORG+phys_map[pmap_head].pte_index;
			if (p->C)
			{
				tlbie(VM_Base+phys_map[pmap_head].page_index);
				p->C = 0;
			}
			else if (!phys_map[pmap_head].dirty)
				break;

			virt_map[flush_v_index+pages_to_flush].committed = 1;
			phys_map[pmap_head].dirty = 0;
			pmap_head++;
		}

		if (pf_write(flush_v_index*PAGE_SIZE, MEM_Base+phys_index, PAGE_SIZE*pages_to_flush) == 0)
		{
			st_pageouts += pages_to_flush;
#ifdef WII_VM_VERIFY
			if (page_sum != NULL)
			{
				unsigned int k;
				for (k = 0; k < pages_to_flush; k++)
					page_sum[flush_v_index + k] = page_checksum(MEM_Base + phys_index + k);
			}
#endif
		}
		else
			st_errors++;
	}

	// fetch virtual_index if it has been previously committed
	if (virt_map[virt_index].committed)
	{
		if (pf_raw_read(virt_index*PAGE_SIZE, MEM_Base+phys_index, PAGE_SIZE) == 0)
		{
			st_pageins++;
#ifdef WII_VM_VERIFY
			if (page_sum != NULL && page_sum[virt_index] != 0 && page_checksum(MEM_Base + phys_index) != page_sum[virt_index])
			{
				st_verify_bad++;
				if (st_verify_first == 0xFFFFFFFF)
					st_verify_first = virt_index;
			}
#endif
		}
		else
		{
			// can't do anything better inside an exception handler
			DCZeroRange(MEM_Base+phys_index, PAGE_SIZE);
			st_errors++;
		}
	}
	else
	{
		DCZeroRange(MEM_Base+phys_index, PAGE_SIZE);
		st_zerofills++;
	}

	virt_map[virt_index].p_map_index = phys_index;
	phys_map[phys_index].page_index = virt_index;
	phys_map[phys_index].pte_index = insert_pte(virt_index, MEM_VIRTUAL_TO_PHYSICAL(MEM_Base+phys_index), 0, 0b10) - HTABORG;

	LWP_MutexUnlock(vm_mutex);

	return 1;
}

#endif /* WII_VM */
