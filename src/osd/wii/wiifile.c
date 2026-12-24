//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#include <string.h>
#include <sys/stat.h>
#ifdef WII_VM_SELECT
#include <stdlib.h>
#include "wii_vm.h"
#endif
#include "osdcore.h"


//============================================================
//  create_parent_dirs
//
//  MAME asks for OPEN_FLAG_CREATE_PATHS when it writes nvram,
//  diffs, snapshots, etc. into a folder that may not exist yet.
//  fopen() will not create folders, so do it here.
//============================================================

static void create_parent_dirs(const char *path)
{
	char buf[512];
	size_t i, len = strlen(path);

	if (len == 0 || len >= sizeof(buf))
		return;
	strcpy(buf, path);

	for (i = 1; i < len; i++)
	{
		if (buf[i] == '/' || buf[i] == '\\')
		{
			char sep = buf[i];
			if (buf[i - 1] == ':' || buf[i - 1] == '/' || buf[i - 1] == '\\')
				continue;			// device prefix ("sd:/") or doubled separator
			buf[i] = 0;
			mkdir(buf, 0777);		// fails harmlessly if it exists
			buf[i] = sep;
		}
	}
}


//============================================================
//  osd_open
//============================================================

file_error osd_open(const char *path, UINT32 openflags, osd_file **file, UINT64 *filesize)
{
	const char *mode;
	FILE *fileptr;

	// based on the flags, choose a mode
	if (openflags & OPEN_FLAG_WRITE)
	{
		if (openflags & OPEN_FLAG_READ)
			mode = (openflags & OPEN_FLAG_CREATE) ? "w+b" : "r+b";
		else
			mode = "wb";
	}
	else if (openflags & OPEN_FLAG_READ)
		mode = "rb";
	else
		return FILERR_INVALID_ACCESS;

	// open the file
	fileptr = fopen(path, mode);
	if (fileptr == NULL && (openflags & OPEN_FLAG_WRITE) && (openflags & OPEN_FLAG_CREATE_PATHS))
	{
		create_parent_dirs(path);
		fileptr = fopen(path, mode);
	}
	if (fileptr == NULL)
		return FILERR_NOT_FOUND;

	// store the file pointer directly as an osd_file
	*file = (osd_file *)fileptr;

	// get the size -- note that most fseek/ftell implementations are limited to 32 bits
	fseek(fileptr, 0, SEEK_END);
	*filesize = ftell(fileptr);
	fseek(fileptr, 0, SEEK_SET);

	return FILERR_NONE;
}


//============================================================
//  osd_close
//============================================================

file_error osd_close(osd_file *file)
{
	// close the file handle
	fclose((FILE *)file);
	return FILERR_NONE;
}


#ifdef WII_VM_SELECT
//============================================================
//  bounce buffers for the virtual memory window
//
//  With the pagefile on SD/USB, a page fault handled inside libfat
//  (fread/fwrite filling or reading a buffer that lives in the
//  virtual window) would re-enter libfat from the fault handler.
//  So data for such buffers goes through a normal RAM buffer.
//============================================================

#define VM_BOUNCE_SIZE		(32 * 1024)

static size_t fread_bounced(void *dst, size_t length, FILE *f)
{
	UINT8 *tmp = (UINT8 *)malloc(VM_BOUNCE_SIZE);
	size_t total = 0;

	if (tmp == NULL)
		return fread(dst, 1, length, f);		// no memory for a bounce buffer: read directly

	while (length > 0)
	{
		size_t chunk = (length > VM_BOUNCE_SIZE) ? VM_BOUNCE_SIZE : length;
		size_t got = fread(tmp, 1, chunk, f);

		memcpy((UINT8 *)dst + total, tmp, got);
		total += got;
		length -= got;
		if (got < chunk)
			break;
	}
	free(tmp);
	return total;
}

static size_t fwrite_bounced(const void *src, size_t length, FILE *f)
{
	UINT8 *tmp = (UINT8 *)malloc(VM_BOUNCE_SIZE);
	size_t total = 0;

	if (tmp == NULL)
		return fwrite(src, 1, length, f);

	while (length > 0)
	{
		size_t chunk = (length > VM_BOUNCE_SIZE) ? VM_BOUNCE_SIZE : length;
		size_t put;

		memcpy(tmp, (const UINT8 *)src + total, chunk);
		put = fwrite(tmp, 1, chunk, f);
		total += put;
		length -= put;
		if (put < chunk)
			break;
	}
	free(tmp);
	return total;
}
#endif


//============================================================
//  osd_read
//============================================================

file_error osd_read(osd_file *file, void *buffer, UINT64 offset, UINT32 length, UINT32 *actual)
{
	size_t count;

	// seek to the new location; note that most fseek implementations are limited to 32 bits
	fseek((FILE *)file, offset, SEEK_SET);

	// perform the read
#ifdef WII_VM_SELECT
	if (VM_Owns(buffer))
		count = fread_bounced(buffer, length, (FILE *)file);
	else
#endif
	count = fread(buffer, 1, length, (FILE *)file);
	if (actual != NULL)
		*actual = count;

	return FILERR_NONE;
}


//============================================================
//  osd_write
//============================================================

file_error osd_write(osd_file *file, const void *buffer, UINT64 offset, UINT32 length, UINT32 *actual)
{
	size_t count;

	// seek to the new location; note that most fseek implementations are limited to 32 bits
	fseek((FILE *)file, offset, SEEK_SET);

	// perform the write
#ifdef WII_VM_SELECT
	if (VM_Owns(buffer))
		count = fwrite_bounced(buffer, length, (FILE *)file);
	else
#endif
	count = fwrite(buffer, 1, length, (FILE *)file);
	if (actual != NULL)
		*actual = count;

	return FILERR_NONE;
}


//============================================================
//  osd_rmfile
//============================================================

file_error osd_rmfile(const char *filename)
{
	return remove(filename) ? FILERR_FAILURE : FILERR_NONE;
}


//============================================================
//  osd_get_physical_drive_geometry
//============================================================

int osd_get_physical_drive_geometry(const char *filename, UINT32 *cylinders, UINT32 *heads, UINT32 *sectors, UINT32 *bps)
{
	// there is no standard way of doing this, so we always return FALSE, indicating
	// that a given path is not a physical drive
	return FALSE;
}


//============================================================
//  osd_uchar_from_osdchar
//============================================================

int osd_uchar_from_osdchar(UINT32 /* unicode_char */ *uchar, const char *osdchar, size_t count)
{
	// we assume a standard 1:1 mapping of characters to the first 256 unicode characters
	*uchar = (UINT8)*osdchar;
	return 1;
}
