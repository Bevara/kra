/*
 *  The picture inside a Krita or OpenRaster file - see kra_zip.c.
 */
#ifndef _KRA_ZIP_H_
#define _KRA_ZIP_H_

#include <stddef.h>

#define KRA_ERR_ARCHIVE -1 /* not a ZIP archive, or a damaged one */
#define KRA_ERR_PICTURE -2 /* no picture that can be read in it */
#define KRA_ERR_MEMORY -3

typedef struct
{
	unsigned char *data; /* a PNG file, malloc()'d */
	size_t size;
	const char *name;
	int reduced; /* a preview, smaller than the drawing */
} KraPicture;

int kra_picture(const unsigned char *data, size_t size, KraPicture *picture);

#endif
