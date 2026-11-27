//============================================================
//
//  wiimem2.c - MEM2 backed malloc for MAME Wii
//
//  Big allocations (ROM regions, decoded graphics, bitmaps...)
//  go to the 64MB MEM2 instead of the 24MB MEM1 heap that
//  libogc's malloc uses by default. Small allocations stay in
//  MEM1 (faster) and either heap falls back to the other one.
//
//  Hooked in with the linker (see LDFLAGS in the makefile):
//    -Wl,--wrap=malloc -Wl,--wrap=calloc
//    -Wl,--wrap=realloc -Wl,--wrap=free
//
//  memalign() is NOT wrapped on purpose: GX FIFO and textures
//  are small and stay in MEM1.
//
//============================================================

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <ogc/system.h>
#include <ogc/lwp_heap.h>
#include <ogc/machine/processor.h>

// allocations of at least this many bytes try MEM2 first
#define MEM2_THRESHOLD		(16 * 1024)

// MEM2 left untouched at the top of the arena for libogc/IOS users
#define MEM2_MARGIN			(2 * 1024 * 1024)

#define MEM2_MAGIC			0x4D454D32	// 'MEM2'

typedef struct
{
	u32 raw;		// pointer returned by the lwp heap
	u32 size;		// user size
	u32 magic;
	u32 pad;
} m2_header;

extern void *__real_malloc(size_t size);
extern void *__real_calloc(size_t n, size_t size);
extern void *__real_realloc(void *ptr, size_t size);
extern void __real_free(void *ptr);

static heap_cntrl m2_heap;
static int m2_inited = 0;
static u32 m2_start = 0, m2_end = 0;
static u32 m2_used = 0, m2_peak = 0;
static int m2_closed = 0;		// set by wii_mem_shutdown(): the arena was handed back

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

	__lwp_heap_init(&m2_heap, (void *) lo, hi - lo, 32);
	m2_start = lo;
	m2_end = hi;

	// claim it so nobody else hands out the same memory
	SYS_SetArena2Lo((void *) hi);
}

static inline int m2_owns(void *ptr)
{
	return ((u32) ptr >= m2_start && (u32) ptr < m2_end);
}

// returns NULL if MEM2 is unavailable or full. Called with IRQs disabled.
static void *m2_alloc_locked(size_t size)
{
	u8 *raw, *p;
	m2_header *hdr;

	if (!m2_inited)
		m2_init();
	if (m2_end == 0 || m2_closed)
		return NULL;

	raw = (u8 *) __lwp_heap_allocate(&m2_heap, size + 64);
	if (raw == NULL)
		return NULL;

	// 32 byte aligned user pointer, header right before it
	p = (u8 *) (((u32) raw + 32 + 31) & ~31);
	hdr = (m2_header *) (p - sizeof(m2_header));
	hdr->raw = (u32) raw;
	hdr->size = size;
	hdr->magic = MEM2_MAGIC;

	m2_used += size;
	if (m2_used > m2_peak)
		m2_peak = m2_used;
	return p;
}

static void m2_free_locked(void *ptr)
{
	m2_header *hdr = (m2_header *) ((u8 *) ptr - sizeof(m2_header));

	if (m2_closed)
		return;		// arena already handed back; never touch the heap again
	if (hdr->magic != MEM2_MAGIC)
		return;		// corrupted or not ours; leak rather than crash
	hdr->magic = 0;
	m2_used -= hdr->size;
	__lwp_heap_free(&m2_heap, (void *) hdr->raw);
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
	u32 level;

	if (size >= MEM2_THRESHOLD)
	{
		_CPU_ISR_Disable(level);
		p = m2_alloc_locked(size);
		_CPU_ISR_Restore(level);
		if (p != NULL)
			return p;
	}

	p = __real_malloc(size);
	if (p == NULL && size < MEM2_THRESHOLD)
	{
		// MEM1 is full: try MEM2 for small blocks too
		_CPU_ISR_Disable(level);
		p = m2_alloc_locked(size);
		_CPU_ISR_Restore(level);
	}
	if (p == NULL)
		wii_log("[mem] malloc(%u) FAILED (MEM2 used %u KB, peak %u KB)\n",
				(unsigned) size, (unsigned) (m2_used / 1024), (unsigned) (m2_peak / 1024));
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
		m2_free_locked(ptr);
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

	if (!m2_owns(ptr))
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
//  wii_mem_report - dump heap state to stderr
//============================================================

void wii_mem_report(const char *where)
{
	if (!m2_inited)
		m2_init();

	wii_log("[mem] %s: MEM1 arena free %u KB, MEM2 used %u KB (peak %u KB, total %u KB)\n",
			where,
			(unsigned) (((u32) SYS_GetArena1Hi() - (u32) SYS_GetArena1Lo()) / 1024),
			(unsigned) (m2_used / 1024),
			(unsigned) (m2_peak / 1024),
			(unsigned) ((m2_end - m2_start) / 1024));
}

//============================================================
//  wii_mem_shutdown - hand the MEM2 arena back before exiting
//
//  Called once, right before main() returns. Logs what was
//  still allocated (a leak check for game switching), gives
//  the arena back to libogc and turns the MEM2 heap off:
//  later free()s of MEM2 blocks are ignored and later
//  allocations come from MEM1, so nothing can touch memory
//  that libogc/HBC may reuse.
//============================================================

void wii_mem_shutdown(void)
{
	u32 level;

	if (m2_closed)
		return;

	wii_log("[mem] shutdown: MEM2 still allocated %u KB (peak %u KB)\n",
			(unsigned) (m2_used / 1024), (unsigned) (m2_peak / 1024));

	_CPU_ISR_Disable(level);
	if (m2_end != 0)
		SYS_SetArena2Lo((void *) m2_start);
	m2_closed = 1;
	_CPU_ISR_Restore(level);
}
