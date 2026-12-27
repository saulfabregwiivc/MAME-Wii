//============================================================
//
//  wiimem2.c - MEM2 backed malloc for MAME Wii
//
//  Big allocations (ROM regions, decoded graphics, bitmaps...)
//  go to the 64MB MEM2, then to a separate big-block heap that
//  is carved out of MEM1 (wii_mem_init_mem1), instead of libc's
//  MEM1 heap. Small allocations stay in libc's heap (faster) and
//  fall back to the big heaps when it is full. Keeping large and
//  small blocks apart stops long-lived small allocations from
//  fragmenting MEM1 between games.
//
//  Hooked in with the linker (see LDFLAGS in the makefile):
//    -Wl,--wrap=malloc -Wl,--wrap=calloc
//    -Wl,--wrap=realloc -Wl,--wrap=free
//
//  memalign() is NOT wrapped; GX textures use wii_malloc_aligned32().
//
//============================================================

#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <errno.h>
#include "wiimisc.h"
#ifdef WII_VM
#include "wii_vm.h"
#endif

void wii_log(const char *format, ...);
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <ogc/system.h>
#include <ogc/lwp_heap.h>
#include <ogc/machine/processor.h>

// allocations of at least this many bytes try the big heaps first
#define MEM2_THRESHOLD		(16 * 1024)

// MEM2 left untouched at the top of the arena for libogc/IOS users
#define MEM2_MARGIN			(2 * 1024 * 1024)

// MEM1 left to libc's own heap (small blocks, GX textures) after the big
// MEM1 heap has been carved out of the arena (see wii_mem_init_mem1). Everything else goes to the
// big MEM1 heap, which holds only large blocks and is therefore not
// fragmented by long-lived small allocations.
#define MEM1_BIG_WANT		(16640 * 1024)		// 16.25 MB: a 16 MB block plus 256 KB of slack
// blocks at least this big may use the big MEM1 heap right away; smaller ones only as a last resort
#define MEM1_BIG_MIN		(1024 * 1024)
#define MEM1_SMALL_MIN		(256 * 1024)		// never leave libc's heap less than this

// MEM1 reserved for GX textures. Without a reserve the textures compete with the machine for
// the last free memory and, when a game takes everything, a texture allocation fails while the
// game is already running (nothing can be done then). With the reserve, running out of memory
// shows up while the machine starts, where MAME can report it (and retry with virtual memory).
#define MEM1_TEX_WANT		(1280 * 1024)
#define MEM1_TEX_MIN		(256 * 1024)

// allocations of at least this many bytes are logged (helps to spot memory hogs)
#define BIG_ALLOC_LOG		(1024 * 1024)

// MEM1 arena that program allocations must leave alone. newlib's internals (printf of
// floating point numbers, stdio buffers, strdup...) call _malloc_r/_calloc_r directly, which
// --wrap=malloc/calloc does not catch: they can only use libc's heap, with no MEM2 fallback.
#define LIBC_RESERVE		(128 * 1024)

#define MEM2_MAGIC			0x4D454D32	// 'MEM2'

typedef struct
{
	u32 raw;		// pointer returned by the lwp heap
	u32 size;		// user size
	u32 magic;
	u32 pad;
} m2_header;

// one lwp heap with accounting; used for both the MEM2 and the big MEM1 heap
typedef struct
{
	heap_cntrl heap;
	u32 start, end;		// address range, 0 if not available
	u32 used, peak;
} bigheap;

extern void *__real_malloc(size_t size);
extern void *__real_calloc(size_t n, size_t size);
extern void *__real_realloc(void *ptr, size_t size);
extern void __real_free(void *ptr);

static bigheap m2;					// MEM2
static bigheap m1;					// big blocks in MEM1
static bigheap tex;					// reserved for GX textures (MEM1)
static int m2_inited = 0;
static int mem_closed = 0;			// set by wii_mem_shutdown(): the arenas were handed back
static int mem_failed = 0;			// set when an allocation could not be satisfied
static u32 m1_old_hi = 0;			// arena 1 top before we carved the big MEM1 heap

static void m2_init(void)
{
	u32 lo, hi;

	m2_inited = 1;

	lo = (u32) SYS_GetArena2Lo();
	hi = (u32) SYS_GetArena2Hi();
	if (hi <= lo + 2 * MEM2_MARGIN)
		return;

	lo = (lo + 31) & ~31;
	hi = (hi - MEM2_MARGIN) & ~31;

	__lwp_heap_init(&m2.heap, (void *) lo, hi - lo, 32);
	m2.start = lo;
	m2.end = hi;

	// claim it so nobody else hands out the same memory
	SYS_SetArena2Lo((void *) hi);
}

//============================================================
//  wii_mem_init_mem1 - carve the big MEM1 heap out of arena 1
//
//  Call once from main(), after the video/GX setup has taken
//  its share and before MAME starts. Whatever is left of
//  arena 1 (all but MEM1_SMALL_MIN, up to MEM1_BIG_WANT) becomes a separate lwp heap
//  for large blocks. libc's heap (small blocks, textures) keeps
//  the rest, and both heaps fall back to MEM2.
//============================================================

void wii_mem_init_mem1(void)
{
	u32 lo = (u32) SYS_GetArena1Lo();
	u32 hi = (u32) SYS_GetArena1Hi();
	u32 base, size;

	if (m1.end != 0 || hi <= lo + MEM1_SMALL_MIN + 1024 * 1024)
		return;

	// the big heap gets MEM1_BIG_WANT bytes (a 16 MB graphics block must fit, and a
	// few small blocks that end up in this heap must not get in its way); libc's
	// heap keeps the rest of the arena, but at least MEM1_SMALL_MIN
	size = MEM1_BIG_WANT;
	if (size > hi - lo - MEM1_SMALL_MIN)
		size = hi - lo - MEM1_SMALL_MIN;
	base = (hi - size) & ~31;
	if (base <= lo)
		return;

	__lwp_heap_init(&m1.heap, (void *) base, hi - base, 32);
	m1.start = base;
	m1.end = hi;
	m1_old_hi = hi;
	SYS_SetArena1Hi((void *) base);

	// texture pool: taken from what libc's heap would keep, leaving it at least MEM1_SMALL_MIN
	{
		u32 avail = base - lo;

		if (avail >= MEM1_SMALL_MIN + MEM1_TEX_MIN)
		{
			u32 tsize = MEM1_TEX_WANT;
			u32 tbase;

			if (tsize > avail - MEM1_SMALL_MIN)
				tsize = avail - MEM1_SMALL_MIN;
			tbase = (base - tsize) & ~31;

			__lwp_heap_init(&tex.heap, (void *) tbase, base - tbase, 32);
			tex.start = tbase;
			tex.end = base;
			SYS_SetArena1Hi((void *) tbase);
			base = tbase;
		}
	}

	wii_log("[mem] MEM1 big heap %u KB, texture pool %u KB, libc heap keeps %u KB\n",
			(unsigned) ((m1.end - m1.start) / 1024), (unsigned) ((tex.end - tex.start) / 1024),
			(unsigned) ((base - lo) / 1024));
}

static inline int bh_owns(bigheap *bh, void *ptr)
{
	return (bh->end != 0 && (u32) ptr >= bh->start && (u32) ptr < bh->end);
}

// returns NULL if the heap is unavailable or full. Called with IRQs disabled.
static void *bh_alloc_locked(bigheap *bh, size_t size)
{
	u8 *raw, *p;
	m2_header *hdr;

	if (bh->end == 0 || mem_closed)
		return NULL;

	raw = (u8 *) __lwp_heap_allocate(&bh->heap, size + 64);
	if (raw == NULL)
		return NULL;

	// 32 byte aligned user pointer, header right before it
	p = (u8 *) (((u32) raw + 32 + 31) & ~31);
	hdr = (m2_header *) (p - sizeof(m2_header));
	hdr->raw = (u32) raw;
	hdr->size = size;
	hdr->magic = MEM2_MAGIC;

	bh->used += size;
	if (bh->used > bh->peak)
		bh->peak = bh->used;
	return p;
}

static void bh_free_locked(bigheap *bh, void *ptr)
{
	m2_header *hdr = (m2_header *) ((u8 *) ptr - sizeof(m2_header));

	if (mem_closed)
		return;		// arenas already handed back; never touch the heaps again
	if (hdr->magic != MEM2_MAGIC)
		return;		// corrupted or not ours; leak rather than crash
	hdr->magic = 0;
	bh->used -= hdr->size;
	__lwp_heap_free(&bh->heap, (void *) hdr->raw);
}

static inline int m2_owns(void *ptr) { return bh_owns(&m2, ptr); }
static inline int m1_owns(void *ptr) { return bh_owns(&m1, ptr); }
static inline int tex_owns(void *ptr) { return bh_owns(&tex, ptr); }

// MEM2 first, then the big MEM1 heap
static void *big_alloc(size_t size)
{
	void *p;
	u32 level;

	if (!m2_inited)
		m2_init();

	_CPU_ISR_Disable(level);
	p = bh_alloc_locked(&m2, size);
	if (p == NULL)
		p = bh_alloc_locked(&m1, size);
	_CPU_ISR_Restore(level);
	return p;
}

//============================================================
//  wii_malloc_aligned32 - 32 byte aligned block for GX textures
//
//  libc's memalign only knows the (now small) MEM1 heap; fall
//  back to the big heaps, which hand out 32 byte aligned blocks.
//  Release with free().
//============================================================

void *wii_malloc_aligned32(size_t size)
{
	void *p = NULL;
	u32 level;

	// the reserved texture pool first, then libc's heap, then the big heaps
	if (tex.end != 0)
	{
		_CPU_ISR_Disable(level);
		p = bh_alloc_locked(&tex, size);
		_CPU_ISR_Restore(level);
	}
	if (p == NULL)
		p = memalign(32, size);
	if (p == NULL)
		p = big_alloc(size);
	return p;
}

//============================================================
//  file log (works without SYS_STDIO_Report / USB Gecko)
//
//  The file is opened once, early in main(), so that messages
//  can still be written when the heaps are exhausted. Every
//  message is flushed to the card immediately in case the
//  program hangs right afterwards.
//============================================================

static int log_fd = -1;
static char log_buf[512];

void wii_log_init(const char *filename)
{
	log_fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC);
}

void wii_log(const char *format, ...)
{
	va_list args;
	int len;

	if (log_fd < 0)
		return;

	va_start(args, format);
	len = vsnprintf(log_buf, sizeof(log_buf), format, args);
	va_end(args);

	if (len > (int) sizeof(log_buf) - 1)
		len = sizeof(log_buf) - 1;
	if (len > 0)
	{
		write(log_fd, log_buf, len);
		fsync(log_fd);
	}
}

// matches MAME's output_callback_func; see mame_set_output_channel()
void wii_log_callback(void *param, const char *format, va_list args)
{
	int len;

	if (log_fd < 0)
		return;

	len = vsnprintf(log_buf, sizeof(log_buf), format, args);
	if (len > (int) sizeof(log_buf) - 1)
		len = sizeof(log_buf) - 1;
	if (len > 0)
	{
		write(log_fd, log_buf, len);
		fsync(log_fd);
	}
}

void wii_log_close(void)
{
	if (log_fd >= 0)
	{
		fsync(log_fd);
		close(log_fd);
		log_fd = -1;
	}
}

// true when libc's heap should not grow any further
static inline int libc_heap_low(void)
{
	return m1.end != 0 && !mem_closed &&
			(u32) SYS_GetArena1Hi() - (u32) SYS_GetArena1Lo() < LIBC_RESERVE;
}

void *__wrap_malloc(size_t size)
{
	void *p = NULL;

	if (size >= MEM2_THRESHOLD)
	{
		if (size >= MEM1_BIG_MIN)
			p = big_alloc(size);			// MEM2, then the big MEM1 heap
		else
		{
			u32 level;

			if (!m2_inited)
				m2_init();
			_CPU_ISR_Disable(level);
			p = bh_alloc_locked(&m2, size);		// mid-size: MEM2, then libc's heap (below)
			_CPU_ISR_Restore(level);
		}
		if (p != NULL)
		{
			if (size >= BIG_ALLOC_LOG)
				wii_log("[mem] big alloc %u KB -> %s\n", (unsigned) (size / 1024), m2_owns(p) ? "MEM2" : "MEM1 big heap");
			return p;
		}
	}

	// keep the last part of MEM1 for newlib's internal allocations (see LIBC_RESERVE)
	if (libc_heap_low())
		p = big_alloc(size);

	if (p == NULL)
		p = __real_malloc(size);
	if (p == NULL)
		p = big_alloc(size);		// libc's MEM1 heap is full: last resort, any size may go to the big heaps

	if (p == NULL)
	{
		struct mallinfo mi = mallinfo();
		mem_failed = 1;
		wii_log("[mem] malloc(%u) FAILED (MEM2 used %u KB, free %u KB; MEM1 big heap used %u KB, free %u KB; libc heap free %u KB)\n",
				(unsigned) size,
				(unsigned) (m2.used / 1024), (unsigned) ((m2.end - m2.start - m2.used) / 1024),
				(unsigned) (m1.used / 1024), (unsigned) ((m1.end - m1.start - m1.used) / 1024),
				(unsigned) (mi.fordblks / 1024));
	}
	return p;
}

void *__wrap_calloc(size_t n, size_t size)
{
	size_t total;
	void *p;

	if (n != 0 && size > ((size_t) -1) / n)
		return NULL;
	total = n * size;

	p = __wrap_malloc(total);
	if (p != NULL)
		memset(p, 0, total);
	return p;
}

void __wrap_free(void *ptr)
{
	u32 level;

	if (ptr == NULL)
		return;

#ifdef WII_VM
	// blocks in the virtual memory window are released all at once by VM_Deinit
	if (VM_Owns(ptr))
		return;
#endif

	if (m2_owns(ptr))
	{
		_CPU_ISR_Disable(level);
		bh_free_locked(&m2, ptr);
		_CPU_ISR_Restore(level);
	}
	else if (m1_owns(ptr))
	{
		_CPU_ISR_Disable(level);
		bh_free_locked(&m1, ptr);
		_CPU_ISR_Restore(level);
	}
	else if (tex_owns(ptr))
	{
		_CPU_ISR_Disable(level);
		bh_free_locked(&tex, ptr);
		_CPU_ISR_Restore(level);
	}
	else
		__real_free(ptr);
}

void *__wrap_realloc(void *ptr, size_t size)
{
	m2_header *hdr;
	void *newp;

	if (ptr == NULL)
		return __wrap_malloc(size);
	if (size == 0)
	{
		__wrap_free(ptr);
		return NULL;
	}

#ifdef WII_VM
	if (VM_Owns(ptr))
		return NULL;		// not supported (VM blocks have no size header)
#endif

	if (!m2_owns(ptr) && !m1_owns(ptr) && !tex_owns(ptr))
	{
		size_t old = malloc_usable_size(ptr);

		// let libc handle it, unless the block has to grow and libc's heap is running low
		if (size <= old || !libc_heap_low())
		{
			newp = __real_realloc(ptr, size);
			if (newp != NULL)
				return newp;
		}

		// move the block; __wrap_malloc can use the big heaps
		newp = __wrap_malloc(size);
		if (newp == NULL)
			return NULL;
		memcpy(newp, ptr, old < size ? old : size);
		__real_free(ptr);
		return newp;
	}

	hdr = (m2_header *) ((u8 *) ptr - sizeof(m2_header));
	if (size <= hdr->size)
		return ptr;

	newp = __wrap_malloc(size);
	if (newp == NULL)
		return NULL;
	memcpy(newp, ptr, hdr->size);
	__wrap_free(ptr);
	return newp;
}

//============================================================
//  wii_mem_report - dump heap state to the log
//============================================================

void wii_mem_report(const char *where)
{
	struct mallinfo mi;

	if (!m2_inited)
		m2_init();
	mi = mallinfo();

	wii_log("[mem] %s: libc heap free %u KB, MEM1 arena free %u KB, texture pool used %u KB of %u KB (peak %u KB), MEM1 big heap used %u KB of %u KB (peak %u KB), MEM2 used %u KB of %u KB (peak %u KB)\n",
			where,
			(unsigned) (mi.fordblks / 1024),
			(unsigned) (((u32) SYS_GetArena1Hi() - (u32) SYS_GetArena1Lo()) / 1024),
			(unsigned) (tex.used / 1024), (unsigned) ((tex.end - tex.start) / 1024), (unsigned) (tex.peak / 1024),
			(unsigned) (m1.used / 1024), (unsigned) ((m1.end - m1.start) / 1024), (unsigned) (m1.peak / 1024),
			(unsigned) (m2.used / 1024), (unsigned) ((m2.end - m2.start) / 1024), (unsigned) (m2.peak / 1024));
}

//============================================================
//  wii_mem_machine_start - called as every machine starts
//
//  If the big MEM1 heap has no live block, rebuild it: that
//  throws away all fragmentation. (MEM2 can't be rebuilt, a few
//  long-lived blocks of the program live there.)
//============================================================

void wii_mem_machine_start(void)
{
	u32 level;

	if (m1.end != 0 && m1.used == 0 && !mem_closed)
	{
		_CPU_ISR_Disable(level);
		__lwp_heap_init(&m1.heap, (void *) m1.start, m1.end - m1.start, 32);
		_CPU_ISR_Restore(level);
	}
	if (tex.end != 0 && tex.used == 0 && !mem_closed)
	{
		_CPU_ISR_Disable(level);
		__lwp_heap_init(&tex.heap, (void *) tex.start, tex.end - tex.start, 32);
		_CPU_ISR_Restore(level);
	}
}

//============================================================
//  wii_mem_shutdown - hand the arenas back before exiting
//
//  Called once, right before main() returns. Logs what was
//  still allocated, gives the arenas back to libogc and turns
//  the big heaps off: later free()s of their blocks are ignored
//  and later allocations come from libc's heap, so nothing can
//  touch memory that libogc/HBC may reuse.
//============================================================

void wii_mem_shutdown(void)
{
	u32 level;

	if (mem_closed)
		return;

	wii_log("[mem] shutdown: MEM2 still allocated %u KB (peak %u KB), MEM1 big heap %u KB (peak %u KB)\n",
			(unsigned) (m2.used / 1024), (unsigned) (m2.peak / 1024),
			(unsigned) (m1.used / 1024), (unsigned) (m1.peak / 1024));

	_CPU_ISR_Disable(level);
	if (m2.end != 0)
		SYS_SetArena2Lo((void *) m2.start);
	if (m1.end != 0 && m1_old_hi != 0)
		SYS_SetArena1Hi((void *) m1_old_hi);
	mem_closed = 1;
	_CPU_ISR_Restore(level);
}

#ifdef WII_VM

//============================================================
//  Virtual memory rescue mode
//
//  Normally MAME runs entirely from MEM1/MEM2. A game that does
//  not fit (mame.c notices because an allocation failed while it
//  started) is started again with wii_vm_request() set. For that
//  machine a pagefile in NAND (wii_vm.c) backs a window of virtual
//  memory, and the big read-mostly ROM regions are placed in it
//  (wii_vm_region_alloc). The pool of real RAM that backs the
//  window is taken from the normal heaps, so the mode is only
//  used for the machine that needs it and everything is released
//  when that machine ends.
//============================================================

// size of the virtual window and of the real RAM that backs it. A pagefile in the NAND
// is limited to a 48 MB window (VM_NAND_MAX_WINDOW in wii_vm.h); with the choice of device
// (-DWII_VM_SELECT) a pagefile on SD/USB gets the large window (96 MB), which is what the big
// bitmaps of some games need. VM_Init lowers it to 48 MB when the pagefile ends up in the NAND.
#ifdef WII_VM_SELECT
/* 192 MB was originally used for SD/USB VM pagefile but let's use only 96 MB for now to not overload USB... */
#define VM_WINDOW_SIZE		(96 * 1024 * 1024)
#else
#define VM_WINDOW_SIZE		VM_NAND_MAX_WINDOW
#endif
#define VM_POOL_SIZE		(8 * 1024 * 1024)

// regions at least this big go to virtual memory
#define VM_MIN_REGION		(1024 * 1024)

static int vm_wanted = 0;

const char *wii_vm_backend_name(void);

#ifdef WII_VM_SELECT
//============================================================
//  vm.cfg - which device holds the pagefile
//
//  Read from the mame folder every time virtual memory is
//  started. Created with the default (nand) if it is missing.
//============================================================

#define VM_CFG_NAME		"vm.cfg"

void wii_vm_ensure_cfg(void);

static const char vm_cfg_default[] =
	"# MAME Wii virtual memory (paging)\r\n"
	"# pagefile = nand | sd | usb\r\n"
	"#   nand: pagefile in the Wii's internal NAND (default)\r\n"
	"#   sd:   sd:/" WII_MAME_DIR "/pagefile.sys\r\n"
	"#   usb:  usb:/" WII_MAME_DIR "/pagefile.sys\r\n"
	"# If the chosen device can't be used, the NAND is used instead.\r\n"
	"pagefile = nand\r\n";

//============================================================
//  wii_vm_ensure_cfg
//
//  Called from main() on startup (like the default.cfg check):
//  if vm.cfg is missing or empty, write the default one.
//============================================================

void wii_vm_ensure_cfg(void)
{
	FILE *f = fopen(VM_CFG_NAME, "rb");
	long size = -1;

	if (f != NULL)
	{
		if (fseek(f, 0, SEEK_END) == 0)
			size = ftell(f);
		fclose(f);
		if (size > 0)
			return;
	}

	f = fopen(VM_CFG_NAME, "wb");
	if (f == NULL)
	{
		wii_log("[vm] could not create %s\n", VM_CFG_NAME);
		return;
	}
	fputs(vm_cfg_default, f);
	fclose(f);
	wii_log("[vm] %s was missing, wrote the default (pagefile = nand)\n", VM_CFG_NAME);
}

static int vm_read_backend(void)
{
	char line[128];
	int backend = VM_BACKEND_NAND;
	FILE *f;

	// normally created at startup; this also covers it being deleted while running
	wii_vm_ensure_cfg();

	f = fopen(VM_CFG_NAME, "r");
	if (f == NULL)
		return backend;

	while (fgets(line, sizeof(line), f) != NULL)
	{
		char *p = line, *v;

		while (*p == ' ' || *p == '\t')
			p++;
		if (strncmp(p, "pagefile", 8) != 0)
			continue;
		v = strchr(p, '=');
		if (v == NULL)
			continue;
		for (v++; *v == ' ' || *v == '\t'; v++)
			;
		if (strncasecmp(v, "sd", 2) == 0)
			backend = VM_BACKEND_SD;
		else if (strncasecmp(v, "usb", 3) == 0)
			backend = VM_BACKEND_USB;
		else
			backend = VM_BACKEND_NAND;
	}
	fclose(f);
	return backend;
}

//============================================================
//  Support for the "Virtual Memory (pagefile)" menu (uimenu.c)
//============================================================

const char *wii_vm_backend_label(int backend);

const char *wii_vm_backend_label(int backend)
{
	return backend == VM_BACKEND_SD ? "SD" : backend == VM_BACKEND_USB ? "USB" : "NAND";
}

// the device currently stored in vm.cfg
int wii_vm_cfg_get(void)
{
	return vm_read_backend();
}

// 0: usable, 1: device not mounted, 2: mounted but it has no mame folder
int wii_vm_backend_status(int backend)
{
	DIR *d;

	if (backend == VM_BACKEND_NAND)
		return 0;

	d = opendir(backend == VM_BACKEND_SD ? "sd:/" : "usb:/");
	if (d == NULL)
		return 1;
	closedir(d);

	d = opendir(backend == VM_BACKEND_SD ? "sd:/" WII_MAME_DIR : "usb:/" WII_MAME_DIR);
	if (d == NULL)
		return 2;
	closedir(d);
	return 0;
}

// the device that holds the pagefile of the running machine, or -1 if virtual memory is off
int wii_vm_backend_active(void)
{
	return VM_IsActive() ? VM_GetBackend() : -1;
}

// Stores 'backend' in vm.cfg, changing only the "pagefile =" line (comments and other
// lines are kept). Returns 0 on success, -1 if vm.cfg can't be read or created,
// -2 if it can't be written.
int wii_vm_cfg_set(int backend)
{
	static const char *const names[] = { "nand", "sd", "usb" };
	char *in, *out, *p;
	size_t n, outlen = 0;
	long size;
	int replaced = 0;
	FILE *f;

	if (backend < 0 || backend > 2)
		return -1;

	wii_vm_ensure_cfg();
	f = fopen(VM_CFG_NAME, "rb");
	if (f == NULL)
		return -1;
	if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || size > 8192 || fseek(f, 0, SEEK_SET) != 0)
	{
		fclose(f);
		return -1;
	}

	in = (char *) malloc(size + 1);
	out = (char *) malloc(size + 64);
	if (in == NULL || out == NULL)
	{
		fclose(f);
		free(in);
		free(out);
		return -1;
	}
	n = fread(in, 1, size, f);
	fclose(f);
	in[n] = 0;

	// copy line by line, replacing the "pagefile =" line
	p = in;
	while (*p != 0)
	{
		char *eol = p, *q;
		size_t linelen;
		int has_nl;

		while (*eol != 0 && *eol != '\n')
			eol++;
		linelen = eol - p;
		has_nl = (*eol == '\n');

		for (q = p; q < eol && (*q == ' ' || *q == '\t'); q++)
			;
		if (!replaced && (size_t) (eol - q) >= 8 && strncmp(q, "pagefile", 8) == 0 && memchr(q, '=', eol - q) != NULL)
		{
			int crlf = (linelen > 0 && p[linelen - 1] == '\r');

			outlen += sprintf(out + outlen, "pagefile = %s%s", names[backend], crlf ? "\r" : "");
			replaced = 1;
		}
		else
		{
			memcpy(out + outlen, p, linelen);
			outlen += linelen;
		}
		if (has_nl)
			out[outlen++] = '\n';
		p = has_nl ? eol + 1 : eol;
	}
	if (!replaced)
	{
		if (outlen > 0 && out[outlen - 1] != '\n')
			outlen += sprintf(out + outlen, "\r\n");
		outlen += sprintf(out + outlen, "pagefile = %s\r\n", names[backend]);
	}

	f = fopen(VM_CFG_NAME, "wb");
	if (f == NULL)
	{
		free(in);
		free(out);
		return -2;
	}
	n = fwrite(out, 1, outlen, f);
	free(in);
	free(out);
	if (n != outlen)
	{
		fclose(f);
		return -2;
	}
	if (fclose(f) != 0)
		return -2;

	wii_log("[vm] vm.cfg: pagefile = %s (changed from the menu)\n", names[backend]);
	return 0;
}
#endif

void wii_vm_request(void)
{
	vm_wanted = 1;
}

// true if an allocation failed since the last wii_vm_machine_begin
int wii_mem_failed(void)
{
	return mem_failed;
}

// called before a machine is initialized (before its ROMs are loaded)
void wii_vm_machine_begin(void)
{
	int want = vm_wanted;

	mem_failed = 0;
	vm_wanted = 0;			// the request is for this machine only

	if (!want || mem_closed)
		return;

#ifdef WII_VM_SELECT
	VM_SetBackend(vm_read_backend());
#endif

	if (VM_Init(VM_WINDOW_SIZE, VM_POOL_SIZE) == NULL)
	{
		wii_log("[vm] VM_Init failed (errno %d); starting without virtual memory\n", errno);
		return;
	}
	wii_log("[vm] virtual memory on: %u MB window, %u MB real RAM pool, pagefile on %s\n",
			(unsigned) (VM_GetWindowSize() / (1024 * 1024)), (unsigned) (VM_POOL_SIZE / (1024 * 1024)),
			wii_vm_backend_name());
	wii_mem_report("vm on");
}

// called after a machine has been destroyed
void wii_vm_machine_end(void)
{
	u32 pageins, pageouts, zerofills, errors, used;

	// (vm_wanted is not cleared here: mame.c asks for the retry before the failed
	// machine is destroyed, and the request is consumed by wii_vm_machine_begin)
	if (!VM_IsActive())
		return;

	VM_GetStats(&pageins, &pageouts, &zerofills, &errors, &used);
	wii_log("[vm] virtual memory off: %u KB used, page-ins %u, page-outs %u, zero-fills %u, errors %u\n",
			(unsigned) (used / 1024), (unsigned) pageins, (unsigned) pageouts,
			(unsigned) zerofills, (unsigned) errors);
#ifdef WII_VM_VERIFY
	{
		u32 bad, first;

		VM_GetVerify(&bad, &first);
		wii_log("[vm] verify: %u pages came back different from what was written (first virtual page: %d)\n",
				(unsigned) bad, (int) first);
	}
#endif
	VM_Deinit();
}

// name of the device that holds the pagefile of the running machine ("NAND", "SD" or
// "USB"), or NULL if virtual memory is not active
const char *wii_vm_backend_name(void)
{
	if (!VM_IsActive())
		return NULL;
	return VM_GetBackend() == VM_BACKEND_SD ? "SD" : VM_GetBackend() == VM_BACKEND_USB ? "USB" : "NAND";
}

// block from the virtual window, or NULL when the mode is off (or full)
void *wii_vm_alloc(size_t size)
{
	void *p;

	if (!VM_IsActive())
		return NULL;
	p = VM_Alloc(size);
	if (p != NULL)
		wii_log("[vm] %u KB in virtual memory\n", (unsigned) (size / 1024));
	return p;
}

// memory for a ROM region: only large graphics/sample regions go to virtual memory
// (the CPU ROMs are executed all the time and stay in real RAM)
void *wii_vm_region_alloc(const char *name, size_t size)
{
	if (size < VM_MIN_REGION)
		return NULL;
	if (strncmp(name, "gfx", 3) != 0 && strcmp(name, "shared") != 0)
		return NULL;
	return wii_vm_alloc(size);
}

#endif /* WII_VM */
