#ifndef FFMPEG_INTERNAL_TYPES_H
#define FFMPEG_INTERNAL_TYPES_H

#include <cstdint>
#include <cstddef>

extern "C" {

// ============================================================
// 时间与通用常量
// ============================================================
#define AV_NOPTS_VALUE          INT64_MIN
#define AV_TIME_BASE            1000000
#define AV_TIME_BASE_Q          {1, AV_TIME_BASE}

// ============================================================
// 错误码
// ============================================================
#define AVERROR_EOF             (-541478725)
#define AVERROR_EXIT            (-1414092869)
#define AVERROR_INVALIDDATA     (-1094995529)
#define AVERROR_EAGAIN          (-11)
#define AVERROR_ENOMEM          (-12)
#define AVERROR_UNKNOWN         (-1313558101)

// ============================================================
// 像素格式
// ============================================================
#define AV_PIX_FMT_NONE         (-1)
#define AV_PIX_FMT_YUV420P      0
#define AV_PIX_FMT_RGB24        2
#define AV_PIX_FMT_BGR24        3
#define AV_PIX_FMT_YUV422P      4
#define AV_PIX_FMT_YUV444P      5
#define AV_PIX_FMT_NV12         23
#define AV_PIX_FMT_NV21         24
#define AV_PIX_FMT_ARGB         25
#define AV_PIX_FMT_RGBA         26
#define AV_PIX_FMT_ABGR         27
#define AV_PIX_FMT_BGRA         28
#define AV_PIX_FMT_RGB32        28

// ============================================================
// 采样格式
// ============================================================
#define AV_SAMPLE_FMT_NONE      (-1)
#define AV_SAMPLE_FMT_U8        0
#define AV_SAMPLE_FMT_S16       1
#define AV_SAMPLE_FMT_S32       2
#define AV_SAMPLE_FMT_FLT       3
#define AV_SAMPLE_FMT_DBL       4
#define AV_SAMPLE_FMT_U8P       5
#define AV_SAMPLE_FMT_S16P      6
#define AV_SAMPLE_FMT_S32P      7
#define AV_SAMPLE_FMT_FLTP      8
#define AV_SAMPLE_FMT_DBLP      9
#define AV_SAMPLE_FMT_S64       10
#define AV_SAMPLE_FMT_S64P      11
#define AV_SAMPLE_FMT_NB        12

// ============================================================
// 媒体类型
// ============================================================
#define AVMEDIA_TYPE_UNKNOWN    (-1)
#define AVMEDIA_TYPE_VIDEO      0
#define AVMEDIA_TYPE_AUDIO      1
#define AVMEDIA_TYPE_DATA       2
#define AVMEDIA_TYPE_SUBTITLE   3
#define AVMEDIA_TYPE_ATTACHMENT 4
#define AVMEDIA_TYPE_NB         5

// ============================================================
// AVDictionary 标志
// ============================================================
#define AV_DICT_MATCH_CASE      1
#define AV_DICT_IGNORE_SUFFIX   2

// ============================================================
// 声道布局 mask（4.x/5.x/6.x 通用）
// ============================================================
#define AV_CH_FRONT_LEFT        (1ULL << 0)
#define AV_CH_FRONT_RIGHT       (1ULL << 1)
#define AV_CH_FRONT_CENTER      (1ULL << 2)
#define AV_CH_LOW_FREQUENCY     (1ULL << 3)
#define AV_CH_BACK_LEFT         (1ULL << 4)
#define AV_CH_BACK_RIGHT        (1ULL << 5)
#define AV_CH_FRONT_LEFT_OF_CENTER   (1ULL << 6)
#define AV_CH_FRONT_RIGHT_OF_CENTER  (1ULL << 7)
#define AV_CH_BACK_CENTER       (1ULL << 8)
#define AV_CH_SIDE_LEFT         (1ULL << 9)
#define AV_CH_SIDE_RIGHT        (1ULL << 10)
#define AV_CH_TOP_CENTER        (1ULL << 11)
#define AV_CH_TOP_FRONT_LEFT    (1ULL << 12)
#define AV_CH_TOP_FRONT_CENTER  (1ULL << 13)
#define AV_CH_TOP_FRONT_RIGHT   (1ULL << 14)
#define AV_CH_TOP_BACK_LEFT     (1ULL << 15)
#define AV_CH_TOP_BACK_CENTER   (1ULL << 16)
#define AV_CH_TOP_BACK_RIGHT    (1ULL << 17)

#define AV_CH_LAYOUT_MONO       (AV_CH_FRONT_CENTER)
#define AV_CH_LAYOUT_STEREO     (AV_CH_FRONT_LEFT | AV_CH_FRONT_RIGHT)

// ============================================================
// avfilter 常量
// ============================================================
#define AV_BUFFERSRC_FLAG_KEEP_REF  (1 << 3)
#define AV_BUFFERSINK_FLAG_PEEK     (1)
#define AV_BUFFERSINK_FLAG_NO_REQUEST (2)

// ============================================================
// swscale 标志
// ============================================================
#define SWS_FAST_BILINEAR       1
#define SWS_BILINEAR            2
#define SWS_BICUBIC             4
#define SWS_X                   8
#define SWS_POINT               16
#define SWS_AREA                32
#define SWS_BICUBLIN            64
#define SWS_GAUSS               128
#define SWS_SINC                256
#define SWS_LANCZOS             512
#define SWS_SPLINE              1024

// ============================================================
// 基础结构体
// ============================================================
typedef struct AVRational
{
    int num;
    int den;
} AVRational;

typedef struct AVDictionaryEntry
{
    char *key;
    char *value;
} AVDictionaryEntry;

typedef struct AVDictionary
{
    AVDictionaryEntry *elems;
    int count;
} AVDictionary;

typedef struct AVBuffer AVBuffer;

typedef struct AVBufferRef
{
    AVBuffer *buffer;
    uint8_t *data;
    int size;
} AVBufferRef;

typedef struct AVIOInterruptCB
{
    int (*callback)(void *);
    void *opaque;
} AVIOInterruptCB;

// ============================================================
// AVChannelLayout —— 仅 5.x/6.x 使用
// ============================================================
typedef struct AVChannelCustom
{
    int id;
    char name[16];
    void *opaque;
} AVChannelCustom;

typedef struct AVChannelLayout
{
    int order;
    int nb_channels;
    union
    {
        uint64_t mask;
        AVChannelCustom *map;
    } u;
    void *opaque;
} AVChannelLayout;

// ============================================================
// AVCodecParameters：4.x
// ============================================================
typedef struct AVCodecParameters_v4
{
    int      codec_type;
    int      codec_id;
    uint32_t codec_tag;
    uint8_t *extradata;
    int      extradata_size;
    int      format;
    int64_t  bit_rate;
    int      bits_per_coded_sample;
    int      bits_per_raw_sample;
    int      profile;
    int      level;
    int      width;
    int      height;
    AVRational sample_aspect_ratio;
    int      field_order;
    int      color_range;
    int      color_primaries;
    int      color_trc;
    int      color_space;
    int      chroma_location;
    int      video_delay;
    uint64_t channel_layout;
    int      channels;
    int      sample_rate;
    int      block_align;
    int      frame_size;
    int      initial_padding;
    int      trailing_padding;
    int      seek_preroll;
} AVCodecParameters_v4;

// ============================================================
// AVCodecParameters：5.x/6.x
// ============================================================
typedef struct AVCodecParameters_v5
{
    int      codec_type;
    int      codec_id;
    uint32_t codec_tag;
    uint8_t *extradata;
    int      extradata_size;
    int      format;
    int64_t  bit_rate;
    int      bits_per_coded_sample;
    int      bits_per_raw_sample;
    int      profile;
    int      level;
    int      width;
    int      height;
    AVRational sample_aspect_ratio;
    int      field_order;
    int      color_range;
    int      color_primaries;
    int      color_trc;
    int      color_space;
    int      chroma_location;
    int      video_delay;
    AVChannelLayout ch_layout;
    int      sample_rate;
    int      block_align;
    int      frame_size;
    int      initial_padding;
    int      trailing_padding;
    int      seek_preroll;
} AVCodecParameters_v5;

// ============================================================
// AVCodec
//
// 4.x/5.x/6.x 前部字段一致：
//   name(0), long_name(8), type(16), id(20), capabilities(24),
//   max_lowres(28, uint8_t), 填充到 32,
//   supported_framerates(32), pix_fmts(40), supported_samplerates(48),
//   sample_fmts(56), channel_layouts(64), priv_class(72), profiles(80),
//   priv_data_size(88)
// ============================================================
typedef struct AVCodec
{
    const char *name;
    const char *long_name;
    int type;
    int id;
    uint32_t capabilities;
    uint8_t max_lowres;
    const AVRational *supported_framerates;
    const int *pix_fmts;
    const int *supported_samplerates;
    const int *sample_fmts;
    const uint64_t *channel_layouts;
    const void *priv_class;
    const void *profiles;
    int priv_data_size;
} AVCodec;

// ============================================================
// AVPacket 系列（4.x/5.x/6.x 布局一致，直接共用）
// ============================================================
typedef struct AVPacketSideData
{
    uint8_t *data;
    size_t size;
    int type;
} AVPacketSideData;

typedef struct AVPacket
{
    AVBufferRef *buf;
    int64_t pts;
    int64_t dts;
    uint8_t *data;
    int size;
    int stream_index;
    int flags;
    AVPacketSideData *side_data;
    int side_data_elems;
    int64_t duration;
    int64_t pos;
    void *opaque;
    AVBufferRef *opaque_ref;
    AVRational time_base;
} AVPacket;

typedef struct AVFrameSideData
{
    int type;
    uint8_t *data;
    size_t size;
    AVDictionary *metadata;
    AVBufferRef *buf;
} AVFrameSideData;

// ============================================================
// AVFrame 公共前缀（4.x/5.x/6.x 中到 sample_rate 为止偏移相同）
// ============================================================
typedef struct AVFrame_Common
{
    uint8_t *data[8];
    int linesize[8];
    uint8_t **extended_data;
    int width;
    int height;
    int nb_samples;
    int format;
    int key_frame;
    int pict_type;
    AVRational sample_aspect_ratio;
    int64_t pts;
    int64_t pkt_dts;
    AVRational time_base;
    int quality;
    void *opaque;
    int repeat_pict;
    int interlaced_frame;
    int top_field_first;
    int palette_has_changed;
    int64_t reordered_opaque;
    int sample_rate;
} AVFrame_Common;

// ============================================================
// AVFrame：4.x（sample_rate 后是 channel_layout，channels 在末尾）
// ============================================================
typedef struct AVFrame_v4
{
    AVFrame_Common common;
    uint64_t channel_layout;
    AVBufferRef *buf[8];
    AVBufferRef **extended_buf;
    int nb_extended_buf;
    AVFrameSideData **side_data;
    int nb_side_data;
    int flags;
    int color_range;
    int color_primaries;
    int color_trc;
    int colorspace;
    int chroma_location;
    int64_t best_effort_timestamp;
    int64_t pkt_pos;
    int64_t pkt_duration;
    AVDictionary *metadata;
    int decode_error_flags;
    int channels;
    int pkt_size;
} AVFrame_v4;

// ============================================================
// AVFrame：5.x/6.x（sample_rate 后是 ch_layout）
// ============================================================
typedef struct AVFrame_v5
{
    AVFrame_Common common;
    AVChannelLayout ch_layout;
} AVFrame_v5;

// ============================================================
// AVStream：4.x
//
// 4.x 里 codecpar 就在 index/id 之后（偏移 8）。为避免依赖此布局，
// 运行时改用 findCodecparInStream 做三重校验探测，此结构体仅作文档。
// ============================================================
typedef struct AVStream_v4
{
    int              index;
    int              id;
    void            *codecpar;
    void            *priv_data;
    AVRational       time_base;
    int64_t          start_time;
    int64_t          duration;
    int64_t          nb_frames;
    int              disposition;
    int              discard;
    AVRational       sample_aspect_ratio;
    AVDictionary    *metadata;
    AVRational       avg_frame_rate;
    AVPacket         attached_pic;
    AVPacketSideData *side_data;
    int              nb_side_data;
    int              event_flags;
    AVRational       r_frame_rate;
    void            *codec;
    int              pts_wrap_bits;
    int64_t          reference_dts;
    int64_t          first_dts;
    int64_t          cur_dts;
} AVStream_v4;

// ============================================================
// AVStream：5.x/6.x（av_class 占 8 字节开头，codecpar 在偏移 16）
// ============================================================
typedef struct AVStream_v5
{
    const void *av_class;
    int         index;
    int         id;
    void       *codecpar;
    void       *priv_data;
    AVRational  time_base;
    int64_t     start_time;
    int64_t     duration;
    int64_t     nb_frames;
    int         disposition;
    int         discard;
    AVRational  sample_aspect_ratio;
    AVDictionary *metadata;
    AVRational  avg_frame_rate;
    AVPacket    attached_pic;
    AVPacketSideData *side_data;
    int         nb_side_data;
    int         event_flags;
    AVRational  r_frame_rate;
    void       *codec;
    int         pts_wrap_bits;
    int64_t     reference_dts;
    int64_t     first_dts;
    int64_t     cur_dts;
} AVStream_v5;

// ============================================================
// AVInputFormat（仅占位）
// ============================================================
typedef struct AVInputFormat
{
    const char *name;
    const char *long_name;
    int flags;
    const char *extensions;
    const void *priv_class;
    const char *mime_type;
    void *next;
    int raw_codec_id;
    int priv_data_size;
    void *read_probe;
    void *read_header;
    void *read_packet;
    void *read_close;
    void *read_seek;
    void *read_timestamp;
    void *read_play;
    void *read_pause;
    void *read_seek2;
} AVInputFormat;

typedef struct AVIOContext AVIOContext;

// ============================================================
// AVFormatContext（4.x/5.x/6.x 前部字段偏移一致；只用 streams/nb_streams/duration）
// ============================================================
typedef struct AVFormatContext
{
    const void *av_class;
    const void *iformat;
    const void *oformat;
    void *priv_data;
    AVIOContext *pb;
    int ctx_flags;
    unsigned int nb_streams;
    void **streams;
    char *url;
    int64_t start_time;
    int64_t duration;
    int64_t bit_rate;
    unsigned int packet_size;
    int max_delay;
    int flags;
    int64_t probesize;
    int64_t max_analyze_duration;
    const uint8_t *key;
    int keylen;
    unsigned int nb_programs;
    void **programs;
    int video_codec_id;
    int audio_codec_id;
    int subtitle_codec_id;
    unsigned int max_index_size;
    unsigned int max_picture_buffer;
    unsigned int nb_chapters;
    void **chapters;
    AVDictionary *metadata;
    int64_t start_time_realtime;
    int fps_probe_size;
    int error_recognition;
    AVIOInterruptCB interrupt_callback;
    int debug;
    int64_t max_interleave_delta;
    int strict_std_compliance;
    int event_flags;
    int max_ts_probe;
    int avoid_negative_ts;
    int ts_id;
    int audio_preload;
    int max_chunk_duration;
    int max_chunk_size;
    int use_wallclock_as_timestamps;
    int avio_flags;
    int duration_estimate;
    int64_t skip_estimate_duration_from_pts;
    int format_probesize;
    char *codec_whitelist;
    char *format_whitelist;
    void *internal;
    int io_repositioned;
    const void *video_codec;
    const void *audio_codec;
    const void *subtitle_codec;
    const void *data_codec;
    int metadata_header_padding;
    void *opaque;
    void *control_message_cb;
    int64_t output_ts_offset;
    uint8_t *dump_separator;
    int data_codec_id;
    void *open_cb;
    void *protocol_whitelist;
    int io_open;
    void *io_close;
    void *protocol_blacklist;
    int max_streams;
} AVFormatContext;


typedef struct AVCodecContext AVCodecContext;

typedef struct SwsContext SwsContext;
typedef struct SwsFilter SwsFilter;
typedef struct SwrContext SwrContext;

typedef struct AVFilter AVFilter;
typedef struct AVFilterContext AVFilterContext;
typedef struct AVFilterLink AVFilterLink;
typedef struct AVFilterGraph AVFilterGraph;
typedef struct AVFilterPad AVFilterPad;
typedef struct AVBufferSrcParameters AVBufferSrcParameters;
typedef struct AVFilterGraphInternal AVFilterGraphInternal;

typedef struct AVFilterInOut
{
    char *name;
    AVFilterContext *filter_ctx;
    int pad_idx;
    struct AVFilterInOut *next;
} AVFilterInOut;

struct AVFormatContext_v4
{
    const void *av_class;
    void *iformat;
    void *oformat;
    void *priv_data;
    void *pb;
    int ctx_flags;
    unsigned int nb_streams;
    void **streams;
    char *url;
    int64_t start_time;
    int64_t duration;
};

struct AVFormatContext_v5
{
    const void *av_class;
    const void *iformat;
    const void *oformat;
    void *priv_data;
    void *pb;
    int ctx_flags;
    unsigned int nb_streams;
    void **streams;
    char *url;
    int64_t start_time;
    int64_t duration;
};

} // extern "C"

#endif // FFMPEG_INTERNAL_TYPES_H
