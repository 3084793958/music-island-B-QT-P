#ifndef FFMPEG_LOADER_H
#define FFMPEG_LOADER_H

#include <QString>
#include <atomic>
#include <mutex>
#include <stddef.h>

#include "compile_header/ffmpeg_internal_types.h"
#include "interfaces/loader/ffmpeg_loader_interface.h"

class Multimedia_Loader;

class Ffmpeg_Loader : public Ffmpeg_Loader_Interface
{
    friend class Multimedia_Loader;//这里偷点懒
public:
    static Ffmpeg_Loader *instance();
    static void cleanup();
    Ffmpeg_Loader(const Ffmpeg_Loader &) = delete;
    Ffmpeg_Loader &operator=(const Ffmpeg_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

private:
    explicit Ffmpeg_Loader();
    ~Ffmpeg_Loader() override;

    // avformat
    typedef int (*AvformatOpenInputFunc)(void **, const char *, void *, void **);
    typedef int (*AvformatFindStreamInfoFunc)(void *, void **);
    typedef int (*AvFindBestStreamFunc)(void *, int, int, int, void **, int);
    typedef int (*AvReadFrameFunc)(void *, void *);
    typedef void (*AvformatCloseInputFunc)(void **);
    typedef int (*AvformatNetworkInitFunc)(void);
    typedef void (*AvformatNetworkDeinitFunc)(void);
    typedef int (*AvformatSeekFileFunc)(void *, int, int64_t, int64_t, int64_t, int);
    typedef void (*AvformatFlushFunc)(void *);
    typedef void *(*AvformatAllocContextFunc)(void);

    // avcodec
    typedef void *(*AvcodecFindDecoderFunc)(int);
    typedef void *(*AvcodecAllocContext3Func)(void *);
    typedef int (*AvcodecParametersToContextFunc)(void *, const void *);
    typedef int (*AvcodecOpen2Func)(void *, void *, void **);
    typedef int (*AvcodecSendPacketFunc)(void *, const void *);
    typedef int (*AvcodecReceiveFrameFunc)(void *, void *);
    typedef void (*AvcodecFreeContextFunc)(void **);
    typedef void (*AvcodecFlushBuffersFunc)(void *);
    typedef void *(*AvPacketAllocFunc)(void);
    typedef void (*AvPacketUnrefFunc)(void *);
    typedef void (*AvPacketFreeFunc)(void **);

    // avutil
    typedef void *(*AvFrameAllocFunc)(void);
    typedef void (*AvFrameFreeFunc)(void **);
    typedef void (*AvFrameUnrefFunc)(void *);
    typedef int64_t (*AvRescaleQFunc)(int64_t, AVRational, AVRational);
    typedef int (*AvDictSetFunc)(void **, const char *, const char *, int);
    typedef void (*AvDictFreeFunc)(void **);
    typedef int (*AvStrerrorFunc)(int, char *, size_t);
    typedef int (*AvSamplesAllocFunc)(uint8_t **, int *, int, int, int, int);
    typedef void (*AvFreepFunc)(void *);
    typedef int (*AvGetBytesPerSampleFunc)(int);
    typedef void *(*AvMalloczFunc)(size_t size);
    typedef unsigned int (*AvutilVersionFunc)(void);
    typedef int (*AvOptSetQFunc)(void *obj, const char *name, AVRational val, int search_flags);
    typedef int (*AvOptSetIntFunc)(void *obj, const char *name, int64_t val, int search_flags);

    // swscale
    typedef void *(*SwsGetContextFunc)(int, int, int, int, int, int, int, void *, void *, const double *);
    typedef int (*SwsScaleFunc)(void *, const uint8_t *const [], const int [], int, int, uint8_t *const [], const int []);
    typedef void (*SwsFreeContextFunc)(void *);

    // swresample
    typedef void *(*SwrAllocSetOptsFunc)(void *, int64_t, int, int, int64_t, int, int, int, void *);
    typedef int (*SwrInitFunc)(void *);
    typedef int (*SwrConvertFunc)(void *, uint8_t **, int, const uint8_t **, int);
    typedef void (*SwrFreeFunc)(void **);

    // avfilter
    typedef void *(*AvfilterGetByNameFunc)(const char *);
    typedef void *(*AvfilterGraphAllocFunc)(void);
    typedef int (*AvfilterGraphCreateFilterFunc)(void **, void *, const char *, const char *, void *, void *);
    typedef int (*AvfilterGraphParsePtrFunc)(void *, const char *, void **, void **, void *);
    typedef int (*AvfilterGraphConfigFunc)(void *, void *);
    typedef void (*AvfilterGraphFreeFunc)(void **);
    typedef void *(*AvfilterGraphGetFilterFunc)(void *, const char *);
    typedef int (*AvBuffersrcAddFrameFlagsFunc)(void *, void *, int);
    typedef int (*AvBuffersinkGetFrameFunc)(void *, void *);
    typedef void (*AvfilterInoutFreeFunc)(void **);
    typedef int (*AvfilterLinkFunc)(void *src, unsigned srcpad, void *dst, unsigned dstpad);

    // 函数指针成员
    AvformatOpenInputFunc             m_avformat_open_input = nullptr;
    AvformatFindStreamInfoFunc        m_avformat_find_stream_info = nullptr;
    AvFindBestStreamFunc              m_av_find_best_stream = nullptr;
    AvReadFrameFunc                   m_av_read_frame = nullptr;
    AvformatCloseInputFunc            m_avformat_close_input = nullptr;
    AvformatNetworkInitFunc           m_avformat_network_init = nullptr;
    AvformatNetworkDeinitFunc         m_avformat_network_deinit = nullptr;
    AvformatSeekFileFunc              m_avformat_seek_file = nullptr;
    AvformatFlushFunc                 m_avformat_flush = nullptr;
    AvformatAllocContextFunc          m_avformat_alloc_context = nullptr;

    AvcodecFindDecoderFunc            m_avcodec_find_decoder = nullptr;
    AvcodecAllocContext3Func          m_avcodec_alloc_context3 = nullptr;
    AvcodecParametersToContextFunc    m_avcodec_parameters_to_context = nullptr;
    AvcodecOpen2Func                  m_avcodec_open2 = nullptr;
    AvcodecSendPacketFunc             m_avcodec_send_packet = nullptr;
    AvcodecReceiveFrameFunc           m_avcodec_receive_frame = nullptr;
    AvcodecFreeContextFunc            m_avcodec_free_context = nullptr;
    AvcodecFlushBuffersFunc           m_avcodec_flush_buffers = nullptr;
    AvPacketAllocFunc                 m_av_packet_alloc = nullptr;
    AvPacketUnrefFunc                 m_av_packet_unref = nullptr;
    AvPacketFreeFunc                  m_av_packet_free = nullptr;

    AvFrameAllocFunc                  m_av_frame_alloc = nullptr;
    AvFrameFreeFunc                   m_av_frame_free = nullptr;
    AvFrameUnrefFunc                  m_av_frame_unref = nullptr;
    AvRescaleQFunc                    m_av_rescale_q = nullptr;
    AvDictSetFunc                     m_av_dict_set = nullptr;
    AvDictFreeFunc                    m_av_dict_free = nullptr;
    AvStrerrorFunc                    m_av_strerror = nullptr;
    AvSamplesAllocFunc                m_av_samples_alloc = nullptr;
    AvFreepFunc                       m_av_freep = nullptr;
    AvGetBytesPerSampleFunc           m_av_get_bytes_per_sample = nullptr;
    AvMalloczFunc                     m_av_mallocz = nullptr;
    AvutilVersionFunc                 m_avutil_version = nullptr;
    AvOptSetQFunc                     m_av_opt_set_q = nullptr;
    AvOptSetIntFunc                   m_av_opt_set_int = nullptr;

    SwsGetContextFunc                 m_sws_getContext = nullptr;
    SwsScaleFunc                      m_sws_scale = nullptr;
    SwsFreeContextFunc                m_sws_freeContext = nullptr;

    SwrAllocSetOptsFunc               m_swr_alloc_set_opts = nullptr;
    SwrInitFunc                       m_swr_init = nullptr;
    SwrConvertFunc                    m_swr_convert = nullptr;
    SwrFreeFunc                       m_swr_free = nullptr;

    AvfilterGetByNameFunc             m_avfilter_get_by_name = nullptr;
    AvfilterGraphAllocFunc            m_avfilter_graph_alloc = nullptr;
    AvfilterGraphCreateFilterFunc     m_avfilter_graph_create_filter = nullptr;
    AvfilterGraphParsePtrFunc         m_avfilter_graph_parse_ptr = nullptr;
    AvfilterGraphConfigFunc           m_avfilter_graph_config = nullptr;
    AvfilterGraphFreeFunc             m_avfilter_graph_free = nullptr;
    AvfilterGraphGetFilterFunc        m_avfilter_graph_get_filter = nullptr;
    AvBuffersrcAddFrameFlagsFunc      m_av_buffersrc_add_frame_flags = nullptr;
    AvBuffersinkGetFrameFunc          m_av_buffersink_get_frame = nullptr;
    AvfilterInoutFreeFunc             m_avfilter_inout_free = nullptr;
    AvfilterLinkFunc                  m_avfilter_link = nullptr;

    static std::atomic<Ffmpeg_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // FFMPEG_LOADER_H
