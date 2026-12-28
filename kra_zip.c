/*
 *  Finds, in the ZIP archives that drawing programs save, the picture of the whole
 *  drawing. Its compression, deflate, is undone by zlib, which the solver holds.
 */

#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "kra_zip.h"

/* By order of preference. The first is the whole drawing, at its size */
static const char *const names[] = {
	"mergedimage.png",          /* Krita, OpenRaster */
	"preview.png",              /* Krita */
	"Thumbnails/thumbnail.png", /* OpenRaster */
	"previews/preview.png",     /* Sketch */
	"QuickLook/Thumbnail.png",  /* Procreate */
};
#define NB_NAMES (sizeof(names) / sizeof(names[0]))

static unsigned int u16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static size_t u32(const unsigned char *p) { return u16(p) | ((size_t)u16(p + 2) << 16); }

static int extract(const unsigned char *data, size_t size, const unsigned char *entry, KraPicture *out)
{
	static const unsigned char png[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
	size_t at = u32(entry + 42), packed = u32(entry + 20), full = u32(entry + 24);
	unsigned int method = u16(entry + 10);
	z_stream z;
	int res;

	if ((u16(entry + 8) & 1) || size < 30 || at > size - 30 || memcmp(data + at, "PK\3\4", 4))
		return KRA_ERR_PICTURE;
	at += 30 + u16(data + at + 26) + u16(data + at + 28);
	/* deflate cannot do better than 1032 to 1: checked before the size announced
	 * is allocated */
	if (at > size || packed > size - at || full < sizeof(png) || full / 1032 > packed || (method ? method != 8 : full != packed))
		return KRA_ERR_PICTURE;
	out->data = malloc(full);
	if (!out->data)
		return KRA_ERR_MEMORY;
	out->size = full;
	if (!method)
		memcpy(out->data, data + at, full);
	else
	{
		memset(&z, 0, sizeof(z));
		if (inflateInit2(&z, -15) != Z_OK)
		{
			free(out->data);
			return KRA_ERR_MEMORY;
		}
		z.next_in = (Bytef *)(data + at);
		z.avail_in = (uInt)packed;
		z.next_out = out->data;
		z.avail_out = (uInt)full;
		res = inflate(&z, Z_FINISH);
		inflateEnd(&z);
		if (res != Z_STREAM_END || z.avail_out)
			full = 0;
	}
	if (!full || crc32(0, out->data, (uInt)full) != u32(entry + 16) || memcmp(out->data, png, sizeof(png)))
	{
		free(out->data);
		return KRA_ERR_PICTURE;
	}
	return 0;
}

int kra_picture(const unsigned char *data, size_t size, KraPicture *out)
{
	const unsigned char *found[NB_NAMES] = {NULL};
	size_t i, at, count, len;
	int res;

	memset(out, 0, sizeof(*out));
	if (size < 22 || memcmp(data, "PK\3\4", 4))
		return KRA_ERR_ARCHIVE;
	/* the list of files is found from the end, before a comment of 64 kB at most */
	for (i = size - 22; memcmp(data + i, "PK\5\6", 4); i--)
		if (!i || size - i > 22 + 65535)
			return KRA_ERR_ARCHIVE;
	for (count = u16(data + i + 10), at = u32(data + i + 16); count; count--)
	{
		if (size < 46 || at > size - 46 || memcmp(data + at, "PK\1\2", 4))
			break;
		len = u16(data + at + 28);
		if (len > size - 46 - at)
			break;
		for (i = 0; i < NB_NAMES; i++)
			if (len == strlen(names[i]) && !memcmp(data + at + 46, names[i], len))
				found[i] = data + at;
		at += 46 + len + u16(data + at + 30) + u16(data + at + 32);
	}
	for (i = 0; i < NB_NAMES; i++)
	{
		if (!found[i])
			continue;
		res = extract(data, size, found[i], out);
		if (res == KRA_ERR_MEMORY)
			return res;
		if (!res)
		{
			out->name = names[i];
			out->reduced = i > 0;
			return 0;
		}
	}
	out->data = NULL;
	return count && !found[0] ? KRA_ERR_ARCHIVE : KRA_ERR_PICTURE;
}
