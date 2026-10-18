#include "ffmpeg_loader.h"
#include "compile_header/ffmpeg_abi.h"
#include "global_loader.h"

std::atomic<Ffmpeg_Loader *> Ffmpeg_Loader::m_instance{nullptr};
std::mutex Ffmpeg_Loader::m_mutex;

Ffmpeg_Loader *Ffmpeg_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Ffmpeg_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Ffmpeg_Loader::cleanup()
{
    Ffmpeg_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        if (tmp->m_avformat_network_deinit)
        {
            tmp->m_avformat_network_deinit();
        }
        delete tmp;
    }
}
Ffmpeg_Loader::Ffmpeg_Loader()
{
    loadLibrary();
}
Ffmpeg_Loader::~Ffmpeg_Loader()
{}
int Ffmpeg_Loader::loadLibrary(bool force)
{
    auto *loader = Global_Loader::instance();

    int retFormat = loader->loadLibrary(
        {Global_Loader::defaultPath_libavformat,
         "libavformat.so.60", "libavformat.so.59", "libavformat.so.58",
         "libavformat.so", "avformat",
#ifdef USE_PLATFORM_WIN32
         "avformat-60.dll", "avformat-59.dll", "avformat-58.dll", "avformat.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_avformat_open_input),        {"avformat_open_input"}},
            {reinterpret_cast<void **>(&m_avformat_find_stream_info),  {"avformat_find_stream_info"}},
            {reinterpret_cast<void **>(&m_av_find_best_stream),        {"av_find_best_stream"}},
            {reinterpret_cast<void **>(&m_av_read_frame),              {"av_read_frame"}},
            {reinterpret_cast<void **>(&m_avformat_close_input),       {"avformat_close_input"}},
            {reinterpret_cast<void **>(&m_avformat_network_init),      {"avformat_network_init"}},
            {reinterpret_cast<void **>(&m_avformat_network_deinit),    {"avformat_network_deinit"}},
            {reinterpret_cast<void **>(&m_avformat_seek_file),         {"avformat_seek_file"}},
            {reinterpret_cast<void **>(&m_avformat_flush),             {"avformat_flush"}},
            {reinterpret_cast<void **>(&m_avformat_alloc_context),     {"avformat_alloc_context"}}
        },
        "avformat",
        force
    );

    int retCodec = loader->loadLibrary(
        {Global_Loader::defaultPath_libavcodec,
         "libavcodec.so.60", "libavcodec.so.59", "libavcodec.so.58",
         "libavcodec.so", "avcodec",
#ifdef USE_PLATFORM_WIN32
         "avcodec-60.dll", "avcodec-59.dll", "avcodec-58.dll", "avcodec.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_avcodec_find_decoder),              {"avcodec_find_decoder"}},
            {reinterpret_cast<void **>(&m_avcodec_alloc_context3),            {"avcodec_alloc_context3"}},
            {reinterpret_cast<void **>(&m_avcodec_parameters_to_context),     {"avcodec_parameters_to_context"}},
            {reinterpret_cast<void **>(&m_avcodec_open2),                     {"avcodec_open2"}},
            {reinterpret_cast<void **>(&m_avcodec_send_packet),               {"avcodec_send_packet"}},
            {reinterpret_cast<void **>(&m_avcodec_receive_frame),             {"avcodec_receive_frame"}},
            {reinterpret_cast<void **>(&m_avcodec_free_context),              {"avcodec_free_context"}},
            {reinterpret_cast<void **>(&m_avcodec_flush_buffers),             {"avcodec_flush_buffers"}},
            {reinterpret_cast<void **>(&m_av_packet_alloc),                   {"av_packet_alloc"}},
            {reinterpret_cast<void **>(&m_av_packet_unref),                   {"av_packet_unref"}},
            {reinterpret_cast<void **>(&m_av_packet_free),                    {"av_packet_free"}}
        },
        "avcodec",
        force
    );

    int retUtil = loader->loadLibrary(
        {Global_Loader::defaultPath_libavutil,
         "libavutil.so.58", "libavutil.so.57", "libavutil.so.56",
         "libavutil.so", "avutil",
#ifdef USE_PLATFORM_WIN32
         "avutil-58.dll", "avutil-57.dll", "avutil-56.dll", "avutil.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_av_frame_alloc),             {"av_frame_alloc"}},
            {reinterpret_cast<void **>(&m_av_frame_free),              {"av_frame_free"}},
            {reinterpret_cast<void **>(&m_av_frame_unref),             {"av_frame_unref"}},
            {reinterpret_cast<void **>(&m_av_rescale_q),               {"av_rescale_q"}},
            {reinterpret_cast<void **>(&m_av_dict_set),                {"av_dict_set"}},
            {reinterpret_cast<void **>(&m_av_dict_free),               {"av_dict_free"}},
            {reinterpret_cast<void **>(&m_av_strerror),                {"av_strerror"}},
            {reinterpret_cast<void **>(&m_av_samples_alloc),           {"av_samples_alloc"}},
            {reinterpret_cast<void **>(&m_av_freep),                   {"av_freep"}},
            {reinterpret_cast<void **>(&m_av_get_bytes_per_sample),    {"av_get_bytes_per_sample"}},
            {reinterpret_cast<void **>(&m_av_mallocz),                 {"av_mallocz"}},
            {reinterpret_cast<void **>(&m_avutil_version),             {"avutil_version"}},
            {reinterpret_cast<void **>(&m_av_opt_set_q),               {"av_opt_set_q"}},
            {reinterpret_cast<void **>(&m_av_opt_set_int),             {"av_opt_set_int"}}
        },
        "avutil",
        force
    );

    int retScale = loader->loadLibrary(
        {Global_Loader::defaultPath_libswscale,
         "libswscale.so.7", "libswscale.so.6", "libswscale.so.5",
         "libswscale.so", "swscale",
#ifdef USE_PLATFORM_WIN32
         "swscale-7.dll", "swscale-6.dll", "swscale-5.dll", "swscale.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_sws_getContext),   {"sws_getContext"}},
            {reinterpret_cast<void **>(&m_sws_scale),        {"sws_scale"}},
            {reinterpret_cast<void **>(&m_sws_freeContext),  {"sws_freeContext"}}
        },
        "swscale",
        force
    );

    int retResample = loader->loadLibrary(
        {Global_Loader::defaultPath_libswresample,
         "libswresample.so.4", "libswresample.so.3",
         "libswresample.so", "swresample",
#ifdef USE_PLATFORM_WIN32
         "swresample-4.dll", "swresample-3.dll", "swresample.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_swr_alloc_set_opts),  {"swr_alloc_set_opts"}},
            {reinterpret_cast<void **>(&m_swr_init),            {"swr_init"}},
            {reinterpret_cast<void **>(&m_swr_convert),         {"swr_convert"}},
            {reinterpret_cast<void **>(&m_swr_free),            {"swr_free"}}
        },
        "swresample",
        force
    );

    int retFilter = loader->loadLibrary(
        {Global_Loader::defaultPath_libavfilter,
         "libavfilter.so.9", "libavfilter.so.8", "libavfilter.so.7",
         "libavfilter.so", "avfilter",
#ifdef USE_PLATFORM_WIN32
         "avfilter-9.dll", "avfilter-8.dll", "avfilter-7.dll", "avfilter.dll",
#endif
         },
        {
            {reinterpret_cast<void **>(&m_avfilter_get_by_name),            {"avfilter_get_by_name"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_alloc),            {"avfilter_graph_alloc"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_create_filter),    {"avfilter_graph_create_filter"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_parse_ptr),        {"avfilter_graph_parse_ptr"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_config),           {"avfilter_graph_config"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_free),             {"avfilter_graph_free"}},
            {reinterpret_cast<void **>(&m_avfilter_graph_get_filter),       {"avfilter_graph_get_filter"}},
            {reinterpret_cast<void **>(&m_av_buffersrc_add_frame_flags),    {"av_buffersrc_add_frame_flags"}},
            {reinterpret_cast<void **>(&m_av_buffersink_get_frame),         {"av_buffersink_get_frame"}},
            {reinterpret_cast<void **>(&m_avfilter_inout_free),             {"avfilter_inout_free"}},
            {reinterpret_cast<void **>(&m_avfilter_link),                   {"avfilter_link"}}
        },
        "avfilter",
        force
    );

    int merged = Global_Loader::mergeLoadResults({retFormat, retCodec, retUtil, retScale, retResample, retFilter});

    if (merged == -2)
    {
        return -2;
    }
    if (merged == -1)
    {
        return -1;
    }

    // avutil 版本函数缺失时直接失败
    if (!m_avutil_version)
    {
        return -1;
    }

    unsigned int v = m_avutil_version();
    int major = static_cast<int>((v >> 16) & 0xFF);
    FfmpegABI::setAvutilMajor(major);

    if (m_avformat_network_init)
    {
        m_avformat_network_init();
    }

    return merged;
}
bool Ffmpeg_Loader::isLoaded() const
{
    return m_avformat_open_input
           && m_avformat_find_stream_info
           && m_av_find_best_stream
           && m_av_read_frame
           && m_avcodec_find_decoder
           && m_avcodec_alloc_context3
           && m_avcodec_parameters_to_context
           && m_avcodec_open2
           && m_avcodec_send_packet
           && m_avcodec_receive_frame
           && m_av_packet_alloc
           && m_av_frame_alloc
           && m_sws_getContext
            && m_swr_alloc_set_opts;
}
P_Version Ffmpeg_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
