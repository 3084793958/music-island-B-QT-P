#include "pulse_loader.h"
#include "global_loader.h"

std::atomic<Pulse_Loader *> Pulse_Loader::m_instance{nullptr};
std::mutex Pulse_Loader::m_mutex;

Pulse_Loader *Pulse_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Pulse_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Pulse_Loader::cleanup()
{
    Pulse_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Pulse_Loader::Pulse_Loader()
{
    loadLibrary();
}
Pulse_Loader::~Pulse_Loader()
{
}
int Pulse_Loader::loadLibrary(bool force)
{
    int ret1 = Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_libpulse, "libpulse.so.0.20.3", "libpulse.so.0", "libpulse"},
                {
                    {reinterpret_cast<void**>(&m_pa_mainloop_new),                     {"pa_mainloop_new"}},
                    {reinterpret_cast<void**>(&m_pa_mainloop_get_api),                 {"pa_mainloop_get_api"}},
                    {reinterpret_cast<void**>(&m_pa_mainloop_free),                    {"pa_mainloop_free"}},
                    {reinterpret_cast<void**>(&m_pa_mainloop_iterate),                 {"pa_mainloop_iterate"}},
                    {reinterpret_cast<void**>(&m_pa_context_new),                      {"pa_context_new"}},
                    {reinterpret_cast<void**>(&m_pa_context_connect),                  {"pa_context_connect"}},
                    {reinterpret_cast<void**>(&m_pa_context_set_state_callback),       {"pa_context_set_state_callback"}},
                    {reinterpret_cast<void**>(&m_pa_context_get_state),                {"pa_context_get_state"}},
                    {reinterpret_cast<void**>(&m_pa_context_get_server_info),          {"pa_context_get_server_info"}},
                    {reinterpret_cast<void**>(&m_pa_context_get_sink_info_by_name),    {"pa_context_get_sink_info_by_name"}},
                    {reinterpret_cast<void**>(&m_pa_context_get_source_info_by_name),  {"pa_context_get_source_info_by_name"}},
                    {reinterpret_cast<void**>(&m_pa_context_disconnect),               {"pa_context_disconnect"}},
                    {reinterpret_cast<void**>(&m_pa_context_unref),                    {"pa_context_unref"}},
                    {reinterpret_cast<void**>(&m_pa_stream_new),                       {"pa_stream_new"}},
                    {reinterpret_cast<void**>(&m_pa_stream_set_state_callback),        {"pa_stream_set_state_callback"}},
                    {reinterpret_cast<void**>(&m_pa_stream_set_read_callback),         {"pa_stream_set_read_callback"}},
                    {reinterpret_cast<void**>(&m_pa_stream_connect_record),            {"pa_stream_connect_record"}},
                    {reinterpret_cast<void**>(&m_pa_stream_disconnect),                {"pa_stream_disconnect"}},
                    {reinterpret_cast<void**>(&m_pa_stream_unref),                     {"pa_stream_unref"}},
                    {reinterpret_cast<void**>(&m_pa_stream_peek),                      {"pa_stream_peek"}},
                    {reinterpret_cast<void**>(&m_pa_stream_drop),                      {"pa_stream_drop"}},
                    {reinterpret_cast<void**>(&m_pa_stream_get_state),                 {"pa_stream_get_state"}},
                    {reinterpret_cast<void**>(&m_pa_stream_get_sample_spec),           {"pa_stream_get_sample_spec"}},
                    {reinterpret_cast<void**>(&m_pa_frame_size),                       {"pa_frame_size"}},
                    {reinterpret_cast<void**>(&m_pa_operation_unref),                  {"pa_operation_unref"}}
                },
                "libpulse",
                force);

    int ret2 = Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_libpulse_simple, "libpulse-simple.so.0", "libpulse-simple.so", "libpulse-simple"},
                {
                    {reinterpret_cast<void**>(&m_pa_simple_new),   {"pa_simple_new"}},
                    {reinterpret_cast<void**>(&m_pa_simple_write), {"pa_simple_write"}},
                    {reinterpret_cast<void**>(&m_pa_simple_drain), {"pa_simple_drain"}},
                    {reinterpret_cast<void**>(&m_pa_simple_free),  {"pa_simple_free"}},
                    {reinterpret_cast<void**>(&m_pa_strerror),     {"pa_strerror"}}
                },
                "libpulse-simple",
                force);

    return Global_Loader::mergeLoadResults({ret1, ret2});
}
bool Pulse_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("libpulse");
}

P_Version Pulse_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
pa_mainloop* Pulse_Loader::pa_mainloop_new()
{
    return m_pa_mainloop_new ? m_pa_mainloop_new() : nullptr;
}
pa_mainloop_api* Pulse_Loader::pa_mainloop_get_api(pa_mainloop *m)
{
    return m_pa_mainloop_get_api ? m_pa_mainloop_get_api(m) : nullptr;
}
void Pulse_Loader::pa_mainloop_free(pa_mainloop *m)
{
    if (m_pa_mainloop_free)
    {
        m_pa_mainloop_free(m);
    }
}
int Pulse_Loader::pa_mainloop_iterate(pa_mainloop *m, int block, int *ret)
{
    return m_pa_mainloop_iterate ? m_pa_mainloop_iterate(m, block, ret) : -1;
}
pa_context* Pulse_Loader::pa_context_new(pa_mainloop_api *api, const char *name)
{
    return m_pa_context_new ? m_pa_context_new(api, name) : nullptr;
}
int Pulse_Loader::pa_context_connect(pa_context *c, const char *server, pa_context_flags flags, const void *api)
{
    return m_pa_context_connect ? m_pa_context_connect(c, server, flags, api) : -1;
}
void Pulse_Loader::pa_context_set_state_callback(pa_context *c, pa_context_notify_cb_t cb, void *userdata)
{
    if (m_pa_context_set_state_callback)
    {
        m_pa_context_set_state_callback(c, cb, userdata);
    }
}
pa_context_state_t Pulse_Loader::pa_context_get_state(pa_context *c)
{
    return m_pa_context_get_state ? m_pa_context_get_state(c) : PA_CONTEXT_UNCONNECTED;
}
pa_operation* Pulse_Loader::pa_context_get_server_info(pa_context *c, pa_server_info_cb_t cb, void *userdata)
{
    return m_pa_context_get_server_info ? m_pa_context_get_server_info(c, cb, userdata) : nullptr;
}
pa_operation* Pulse_Loader::pa_context_get_sink_info_by_name(pa_context *c, const char *name, pa_sink_info_cb_t cb, void *userdata)
{
    return m_pa_context_get_sink_info_by_name ? m_pa_context_get_sink_info_by_name(c, name, cb, userdata) : nullptr;
}
pa_operation* Pulse_Loader::pa_context_get_source_info_by_name(pa_context *c, const char *name, pa_source_info_cb_t cb, void *userdata)
{
    return m_pa_context_get_source_info_by_name ? m_pa_context_get_source_info_by_name(c, name, cb, userdata) : nullptr;
}
void Pulse_Loader::pa_context_disconnect(pa_context *c)
{
    if (m_pa_context_disconnect)
    {
        m_pa_context_disconnect(c);
    }
}
void Pulse_Loader::pa_context_unref(pa_context *c)
{
    if (m_pa_context_unref)
    {
        m_pa_context_unref(c);
    }
}
pa_stream* Pulse_Loader::pa_stream_new(pa_context *c, const char *name, const pa_sample_spec *ss, const pa_channel_map *map)
{
    return m_pa_stream_new ? m_pa_stream_new(c, name, ss, map) : nullptr;
}
void Pulse_Loader::pa_stream_set_state_callback(pa_stream *s, pa_stream_notify_cb_t cb, void *userdata)
{
    if (m_pa_stream_set_state_callback)
    {
        m_pa_stream_set_state_callback(s, cb, userdata);
    }
}
void Pulse_Loader::pa_stream_set_read_callback(pa_stream *s, pa_stream_request_cb_t cb, void *userdata)
{
    if (m_pa_stream_set_read_callback)
    {
        m_pa_stream_set_read_callback(s, cb, userdata);
    }
}
int Pulse_Loader::pa_stream_connect_record(pa_stream *s, const char *device, const pa_buffer_attr *attr, pa_stream_flags flags)
{
    return m_pa_stream_connect_record ? m_pa_stream_connect_record(s, device, attr, flags) : -1;
}
void Pulse_Loader::pa_stream_disconnect(pa_stream *s)
{
    if (m_pa_stream_disconnect)
    {
        m_pa_stream_disconnect(s);
    }
}
void Pulse_Loader::pa_stream_unref(pa_stream *s)
{
    if (m_pa_stream_unref)
    {
        m_pa_stream_unref(s);
    }
}
int Pulse_Loader::pa_stream_peek(pa_stream *p, const void **data, size_t *nbytes)
{
    return m_pa_stream_peek ? m_pa_stream_peek(p, data, nbytes) : -1;
}
void Pulse_Loader::pa_stream_drop(pa_stream *p)
{
    if (m_pa_stream_drop)
    {
        m_pa_stream_drop(p);
    }
}
pa_stream_state_t Pulse_Loader::pa_stream_get_state(pa_stream *p)
{
    return m_pa_stream_get_state ? m_pa_stream_get_state(p) : PA_STREAM_UNCONNECTED;
}
const pa_sample_spec* Pulse_Loader::pa_stream_get_sample_spec(pa_stream *p)
{
    return m_pa_stream_get_sample_spec ? m_pa_stream_get_sample_spec(p) : nullptr;
}
size_t Pulse_Loader::pa_frame_size(const pa_sample_spec *spec)
{
    return m_pa_frame_size ? m_pa_frame_size(spec) : 0;
}
void Pulse_Loader::pa_operation_unref(pa_operation *o)
{
    if (m_pa_operation_unref)
    {
        m_pa_operation_unref(o);
    }
}
pa_simple *Pulse_Loader::pa_simple_new(const char *server,
                                       const char *name,
                                       pa_stream_direction_t dir,
                                       const char *dev,
                                       const char *stream_name,
                                       const pa_sample_spec *ss,
                                       const pa_channel_map *map,
                                       const pa_buffer_attr *attr,
                                       int *error)
{
    return m_pa_simple_new ? m_pa_simple_new(server, name, dir, dev, stream_name, ss, map, attr, error) : nullptr;
}
int Pulse_Loader::pa_simple_write(pa_simple *s, const void *data, size_t bytes, int *error)
{
    return m_pa_simple_write ? m_pa_simple_write(s, data, bytes, error) : -1;
}
int Pulse_Loader::pa_simple_drain(pa_simple *s, int *error)
{
    return m_pa_simple_drain ? m_pa_simple_drain(s, error) : -1;
}
void Pulse_Loader::pa_simple_free(pa_simple *s)
{
    if (m_pa_simple_free)
    {
        m_pa_simple_free(s);
    }
}
const char *Pulse_Loader::pa_strerror(int error)
{
    return m_pa_strerror ? m_pa_strerror(error) : "unknown";
}
