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
// MEM1 heap has been carved out of the arena. Everything else goes to the
// big MEM1 heap, which holds only large blocks and is therefore not
// fragmented by long-lived small allocations.
#define MEM1_SMALL_RESERVE	(1400 * 1024)

// allocations of at least this many bytes are logged (helps to spot memory hogs)
#define BIG_ALLOC_LOG		(1024 * 1024)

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
static int m2_inited = 0;
static int mem_closed = 0;			// set by wii_mem_shutdown(): the arenas were handed back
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
//  arena 1 after MEM1_SMALL_RESERVE becomes a separate lwp heap
//  for large blocks. libc's heap (small blocks, textures) keeps
//  MEM1_SMALL_RESERVE bytes, and both heaps fall back to MEM2.
//============================================================

void wii_mem_init_mem1(void)
{
	u32 lo = (u32) SYS_GetArena1Lo();
	u32 hi = (u32) SYS_GetArena1Hi();
	u32 base;

	if (m1.end != 0 || hi <= lo + MEM1_SMALL_RESERVE + 1024 * 1024)
		return;

	base = (lo + MEM1_SMALL_RESERVE + 31) & ~31;		// libc's heap keeps [lo, base)
	if (base >= hi)
		return;

	__lwp_heap_init(&m1.heap, (void *) base, hi - base, 32);
	m1.start = base;
	m1.end = hi;
	m1_old_hi = hi;
	SYS_SetArena1Hi((void *) base);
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
	void *p = memalign(32, size);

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

void *__wrap_malloc(size_t size)
{
	void *p = NULL;

	if (size >= MEM2_THRESHOLD)
	{
		p = big_alloc(size);
		if (p != NULL)
		{
			if (size >= BIG_ALLOC_LOG)
				wii_log("[mem] big alloc %u KB -> %s\n", (unsigned) (size / 1024), m2_owns(p) ? "MEM2" : "MEM1 big heap");
			return p;
		}
	}

	p = __real_malloc(size);
	if (p == NULL && size < MEM2_THRESHOLD)
		p = big_alloc(size);		// libc's MEM1 heap is full: small blocks may go to the big heaps

	if (p == NULL)
	{
		struct mallinfo mi = mallinfo();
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

	if (!m2_owns(ptr) && !m1_owns(ptr))
		return __real_realloc(ptr, size);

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

	wii_log("[mem] %s: libc heap free %u KB, MEM1 arena free %u KB, MEM1 big heap used %u KB of %u KB (peak %u KB), MEM2 used %u KB of %u KB (peak %u KB)\n",
			where,
			(unsigned) (mi.fordblks / 1024),
			(unsigned) (((u32) SYS_GetArena1Hi() - (u32) SYS_GetArena1Lo()) / 1024),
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
