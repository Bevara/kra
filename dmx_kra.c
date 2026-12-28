/*
 *			GPAC - Multimedia Framework C SDK
 *
 *  This file is part of GPAC / Krita and OpenRaster demultiplexer filter.
 *
 *  Drawings are saved with all their layers, and with the picture that they make.
 *  This filter takes that one out, as the PNG file it is, for the decoder of PNG.
 */

#include <gpac/filters.h>
#include <gpac/constants.h>
#include <stdlib.h>
#include <string.h>

#include "kra_zip.h"

typedef struct
{
	GF_FilterPid *ipid, *opid;
	KraPicture picture;
	Bool done;
} GF_KraDmxCtx;

static GF_Err kradmx_configure_pid(GF_Filter *filter, GF_FilterPid *pid, Bool is_remove)
{
	GF_KraDmxCtx *ctx = gf_filter_get_udta(filter);

	if (is_remove)
	{
		if (ctx->opid)
			gf_filter_pid_remove(ctx->opid);
		ctx->opid = ctx->ipid = NULL;
		return GF_OK;
	}
	if (!gf_filter_pid_check_caps(pid))
		return GF_NOT_SUPPORTED;
	ctx->ipid = pid;
	/* the whole file in one packet */
	gf_filter_pid_set_framing_mode(pid, GF_TRUE);
	return GF_OK;
}

static Bool kradmx_process_event(GF_Filter *filter, const GF_FilterEvent *evt)
{
	/* nothing to seek in a still picture; let the source run */
	return GF_FALSE;
}

static GF_Err kradmx_process(GF_Filter *filter)
{
	GF_KraDmxCtx *ctx = gf_filter_get_udta(filter);
	GF_FilterPacket *pck;
	const u8 *data;
	u8 *output;
	u32 size;
	int res;

	if (ctx->done)
		return GF_EOS;
	pck = gf_filter_pid_get_packet(ctx->ipid);
	if (!pck)
	{
		if (!gf_filter_pid_is_eos(ctx->ipid))
			return GF_OK;
		ctx->done = GF_TRUE;
		return GF_EOS;
	}
	ctx->done = GF_TRUE;
	data = gf_filter_pck_get_data(pck, &size);
	res = data ? kra_picture(data, size, &ctx->picture) : KRA_ERR_ARCHIVE;
	gf_filter_pid_drop_packet(ctx->ipid);
	if (res)
	{
		GF_Err e = res == KRA_ERR_MEMORY ? GF_OUT_OF_MEM : GF_NON_COMPLIANT_BITSTREAM;
		GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[KraDmx] %s\n", res == KRA_ERR_MEMORY ? "Out of memory" : res == KRA_ERR_PICTURE ? "No picture of the whole drawing in the file" : "Not a Krita or OpenRaster file, or a damaged one"));
		/* no output pid yet: without this, the session waits for one */
		gf_filter_setup_failure(filter, e);
		return e;
	}
	if (ctx->picture.reduced)
		GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[KraDmx] Only a preview in the file, %s\n", ctx->picture.name));

	/* The type is the one the next filter declares. Left out, the session would take
	 * that of the archive, upstream. */
	ctx->opid = gf_filter_pid_new(filter);
	if (!ctx->opid)
		return GF_OUT_OF_MEM;
	gf_filter_pid_set_property(ctx->opid, GF_PROP_PID_STREAM_TYPE, &PROP_UINT(GF_STREAM_FILE));
	gf_filter_pid_set_property(ctx->opid, GF_PROP_PID_FILE_EXT, &PROP_STRING("png"));
	gf_filter_pid_set_property(ctx->opid, GF_PROP_PID_MIME, &PROP_STRING("image/png"));

	pck = gf_filter_pck_new_alloc(ctx->opid, (u32)ctx->picture.size, &output);
	if (!pck)
		return GF_OUT_OF_MEM;
	memcpy(output, ctx->picture.data, ctx->picture.size);
	free(ctx->picture.data);
	ctx->picture.data = NULL;
	gf_filter_pck_set_framing(pck, GF_TRUE, GF_TRUE);
	gf_filter_pck_set_sap(pck, GF_FILTER_SAP_1);
	gf_filter_pck_send(pck);
	gf_filter_pid_set_eos(ctx->opid);
	return GF_EOS;
}

static void kradmx_finalize(GF_Filter *filter)
{
	GF_KraDmxCtx *ctx = gf_filter_get_udta(filter);
	free(ctx->picture.data);
}

/* No probe_data, many other formats are ZIP archives; and no MIME type, which would
 * keep away the files that servers send with another one. */
static const GF_FilterCapability KraDmxCaps[] = {
	CAP_UINT(GF_CAPS_INPUT, GF_PROP_PID_STREAM_TYPE, GF_STREAM_FILE),
	CAP_STRING(GF_CAPS_INPUT, GF_PROP_PID_FILE_EXT, "kra|ora|sketch|procreate"),
	CAP_UINT(GF_CAPS_OUTPUT, GF_PROP_PID_STREAM_TYPE, GF_STREAM_FILE),
};

static GF_FilterRegister KraDmxRegister = {
	.name = "kradmx",
	GF_FS_SET_DESCRIPTION("Krita and OpenRaster demultiplexer")
	GF_FS_SET_HELP("This filter opens the drawings of Krita (.kra) and OpenRaster (.ora) and outputs the picture of all their layers together, which is a PNG file, for its decoder. Of Sketch and Procreate files, it gives the preview.")
	.private_size = sizeof(GF_KraDmxCtx),
	SETCAPS(KraDmxCaps),
	.configure_pid = kradmx_configure_pid,
	.process = kradmx_process,
	.process_event = kradmx_process_event,
	.finalize = kradmx_finalize,
};

static const GF_FilterRegister *kradmx_register(GF_FilterSession *session)
{
	return &KraDmxRegister;
}

#include "filter_register.h"
__attribute__((constructor))
static void register_kradmx(void)
{
	gf_filter_auto_register("kradmx", kradmx_register);
}
