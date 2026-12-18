/*
 * Copyright (C) 2016 RDK Management
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */
#ifndef __WESTEROS_SINK_SOC_H__
#define __WESTEROS_SINK_SOC_H__

#include "nexus_config.h"
#include "nexus_platform.h"
#include "default_nexus.h"
#include "nxclient.h"
#include "nexus_surface_client.h"
#include "nexus_core_utils.h"
#include "nexus_stc_channel.h"
#include "nexus_simple_video_decoder.h"

#include "simplebuffer-client-protocol.h"

/* SoC Video Frame Capture via the rdk-capture-session property.  The capture library is
 * dlopen()ed and reached through RdkCaptureSinkBridge plus the Broadcom extension table. */
#include "capture-sink-bridge.h"
#include "capture-broadcom-ext.h"
#define WESTEROS_SINK_SOC_HAVE_CAPTURE_SESSION 1

#define WESTEROS_SINK_CAPS \
           "video/x-brcm-avd;"


#define NUM_CAPTURE_SURFACES (NEXUS_SIMPLE_DECODER_MAX_SURFACES)
#define SEGSTART_PTS_DIFF_WAIT_MAX_MS (3*1000)  /* making same as AUD_DEC_SEGSTART_DECODESTART_MAX_MS, decoder will wait for PTS under this value */

#if NEXUS_COMMON_PLATFORM_VERSION >= NEXUS_PLATFORM_VERSION(22,0) || defined NEXUS_RATECONTROL_API_BACKPORT
#define RATECONTROL_SUPPPORTED (1)
#else
#define RATECONTROL_SUPPPORTED (0)
#endif
#define MIN_PLAYBACK_RATE_WITH_AUDIO (0.25)
#define MAX_PLAYBACK_RATE_WITH_AUDIO (2.0)

typedef enum
{
   GST_SOC_METRIC_VIDEO_FRAME_DROP= 1,
   /* 2 is reserved (formerly audio frame drop). It is never posted and never reused. */
   GST_SOC_METRIC_VIDEO_DECODE_ERROR= 3,
   GST_SOC_METRIC_AUDIO_DECODE_ERROR= 4,
   GST_SOC_METRIC_VIDEO_FRAME_REPEAT= 5,
   GST_SOC_METRIC_AUDIO_GAP= 6,
   GST_SOC_METRIC_BUFFER_UNDERFLOW= 7
} GstWesterosSinkSocMetric;

typedef enum
{
   GST_SOC_METRIC_OCCURRENCE= 1,
   GST_SOC_METRIC_EPISODE_STARTED= 2,
   GST_SOC_METRIC_EPISODE_RESOLVED= 3
} GstWesterosSinkSocMetricObservation;

typedef struct
{
   guint32 previous;
} GstWesterosSinkSocMetricCounter;

typedef struct
{
   gboolean active;
   guint64 started_ns;
   guint64 count;
   gint64 pts_ns;
} GstWesterosSinkSocMetricEpisode;

struct _GstWesterosSinkSoc
{
   int captureWidth;
   int captureHeight;
   int captureWidthNext;
   int captureHeightNext;
   bool secureGraphics;
   NEXUS_SurfaceHandle captureSurface[NUM_CAPTURE_SURFACES];

   NxClient_AllocResults allocSurface;
   int surfaceClientId;
   NEXUS_SurfaceClientHandle surfaceClient;
   NEXUS_SurfaceClientHandle videoWindow;

   gboolean forceAspectRatio;
   gboolean hideVideoDuringCapture;
   gboolean useImmediateOutput;
   gboolean usePip;
   gboolean useLowDelay;
   gboolean frameStepOnPreroll;
   gboolean enableTextureSignal;
   gboolean enableDecodeErrorSignal;
   gboolean disableSourceFollow;
   gint latencyTarget;
   
   unsigned int connectId;

   int videoDecoderId;
   NEXUS_SimpleVideoDecoderHandle videoDecoder;

   NEXUS_SimpleStcChannelHandle stcChannel;
   NEXUS_PidChannelHandle videoPidChannel;

   gboolean haveResources;
   long long timeResourcesLost;
   gint64 positionResourcesLost;

   int codec;
   gboolean quitCaptureThread;
   GThread *captureThread;
   long long startTime;
   int captureCount;
   int frameCount;
   int noFrameCount;
   guint32 numDecoded;
   guint32 numDropped;
   guint32 numDroppedOutOfSegment;
   guint64 metricRendered;
   guint64 metricDropped;
   guint64 metricCorrupted;
   GMutex metricMutex;
   GCond metricPublished;
   GQueue metricMessages;
   gboolean metricPublishScheduled;
   GThread *metricPublishThread;
   GstWesterosSinkSocMetricCounter metricDisplayed;
   GstWesterosSinkSocMetricCounter metricErrors;
   GstWesterosSinkSocMetricCounter metricInputErrors;
   GstWesterosSinkSocMetricCounter metricDecodeDrops;
   GstWesterosSinkSocMetricCounter metricDisplayDrops;
   GstWesterosSinkSocMetricCounter metricDisplayErrors;
   GstWesterosSinkSocMetricCounter metricRepeats;
   GstWesterosSinkSocMetricCounter metricFifoEmpty;
   GstWesterosSinkSocMetricEpisode metricRepeat;
   GstWesterosSinkSocMetricEpisode metricUnderflow;
   gboolean metricActive;
   gboolean metricStartPending;   /* start state unknown, the next sample reads it */
   gboolean metricEos;
   gboolean metricNormalPresentation;
   gboolean metricUnderflowEnabled;
   guint metricSuppressWindow;            /* suppress window (position-establishment window): 0 closed, 1 open: wait restart, 2 open: wait output */
   guint32 metricSuppressWindowDisplayed; /* numDisplayed when the window started waiting for output */
   gfloat metricClientSpeed;      /* last client play speed seen, a change opens the window */
   gboolean firstPtsCallbackCalled;
   gboolean ignoreDiscontinuity;
   gboolean checkForEOS;
   gboolean emitEOS;
   gint64 lastRenderPts;
   gboolean emitUnderflow;
   gboolean emitPTSError;
   gboolean emitResourceChange;
   gboolean emitDecodeError;
   gboolean decodeError;
   guint streamFrameRate;
   guint prevQueueDepth;
   guint prevFifoDepth;
   guint prevNumDecoded;
   guint prevNumDecodeErrors;
   gboolean captureEnabled;
   gboolean videoPlaying;
   int framesBeforeHideVideo;

   gboolean presentationStarted;
   unsigned int ptsOffset;
   gboolean zoomSet;
   NEXUS_VideoWindowContentMode zoomMode;
   double pixelAspectRatio;
   gboolean havePixelAspectRatio;
   gboolean pixelAspectRatioChanged;
   gboolean enableCCPassthru;
   guint lastStartPts45k;
   gboolean chkBufToStartPts;
   NEXUS_VideoFormat outputFormat;
   gfloat serverPlaySpeed;
   gfloat clientPlaySpeed;
   gboolean clientPlaying;
   gboolean stoppedForPlaySpeedChange;
   gboolean secureVideo;
   gboolean haveHardware;
   gboolean logLatency;
   #ifdef ENABLE_SW_DECODE
   GstPad *dataProbePad;
   gboolean dataProbeNeedStartCodes;
   gulong dataProbeId;
   bool removeDataProbe;
   int dataProbeCodecDataLen;
   unsigned char *dataProbeCodecData;
   bool swPrerolled;
   NEXUS_SurfaceHandle swWorkSurface;
   int swNextCaptureSurface;
   NEXUS_Graphics2DHandle g2d;
   bool g2dEventCreated;
   BKNI_EventHandle g2dEvent;
   int frameWidth;
   int frameHeight;
   #endif

   #if ((NEXUS_PLATFORM_VERSION_MAJOR >= 18) || (NEXUS_PLATFORM_VERSION_MAJOR >= 17 && NEXUS_PLATFORM_VERSION_MINOR >= 3))
   NEXUS_VideoEotf eotf;
   NEXUS_ContentLightLevel contentLightLevel;
   NEXUS_MasteringDisplayColorVolume masteringDisplayColorVolume;
   #endif

   int videoX;
   int videoY;
   int videoWidth;
   int videoHeight;

   struct wl_sb *sb;
   int activeBuffers;

   /* ICaptureSession support */
   void *captureSession;             /* Borrowed ICaptureSession pointer */
   gboolean captureSessionEnabled;   /* Whether capture session is active */
   gboolean captureSessionConnected; /* Connected to session during NULL->READY */
   void *captureLibrary;                       /* dlopen() handle of the capture library */
   const RdkCaptureSinkBridge *captureBridge;  /* generic sink bridge */
   const BrcmCaptureExt *captureExt;           /* Broadcom decoder extension */
   RdkCaptureSinkLink *captureLink;            /* link returned by captureBridge->connect() */
};

void gst_westeros_sink_soc_class_init(GstWesterosSinkClass *klass);
gboolean gst_westeros_sink_soc_init( GstWesterosSink *sink );
void gst_westeros_sink_soc_term( GstWesterosSink *sink );
void gst_westeros_sink_soc_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
void gst_westeros_sink_soc_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
gboolean gst_westeros_sink_soc_null_to_ready( GstWesterosSink *sink, gboolean *passToDefault );
gboolean gst_westeros_sink_soc_ready_to_paused( GstWesterosSink *sink, gboolean *passToDefault );
gboolean gst_westeros_sink_soc_paused_to_playing( GstWesterosSink *sink, gboolean *passToDefault );
gboolean gst_westeros_sink_soc_playing_to_paused( GstWesterosSink *sink, gboolean *passToDefault );
gboolean gst_westeros_sink_soc_paused_to_ready( GstWesterosSink *sink, gboolean *passToDefault );
gboolean gst_westeros_sink_soc_ready_to_null( GstWesterosSink *sink, gboolean *passToDefault );
void gst_westeros_sink_soc_registryHandleGlobal( GstWesterosSink *sink, 
                                 struct wl_registry *registry, uint32_t id,
		                           const char *interface, uint32_t version);
void gst_westeros_sink_soc_registryHandleGlobalRemove(GstWesterosSink *sink,
                                 struct wl_registry *registry,
			                        uint32_t name);
gboolean gst_westeros_sink_soc_accept_caps( GstWesterosSink *sink, GstCaps *caps );
void gst_westeros_sink_soc_set_startPTS( GstWesterosSink *sink, gint64 pts );
void gst_westeros_sink_soc_render( GstWesterosSink *sink, GstBuffer *buffer );
void gst_westeros_sink_soc_flush( GstWesterosSink *sink );
gboolean gst_westeros_sink_soc_start_video( GstWesterosSink *sink );
void gst_westeros_sink_soc_eos_event( GstWesterosSink *sink );
void gst_westeros_sink_soc_set_video_path( GstWesterosSink *sink, bool useGfxPath );
void gst_westeros_sink_soc_update_video_position( GstWesterosSink *sink );
gboolean gst_westeros_sink_soc_query( GstWesterosSink *sink, GstQuery *query );
gboolean gst_westeros_sink_soc_set_capture_session( GstWesterosSink *sink, void *session );
void gst_westeros_sink_soc_capture_preroll( GstWesterosSink *sink, GstBuffer *buffer );

#endif
