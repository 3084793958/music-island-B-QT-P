#ifndef PULSE_LOADER_H
#define PULSE_LOADER_H

#include <atomic>
#include <mutex>
#include <stddef.h>

#include "interfaces/loader/pulse_loader_interface.h"

class Pulse_Loader : public Pulse_Loader_Interface
{
public:
    static Pulse_Loader *instance();
    static void cleanup();
    Pulse_Loader(const Pulse_Loader &) = delete;
    Pulse_Loader &operator=(const Pulse_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    pa_mainloop* pa_mainloop_new() override;
    pa_mainloop_api* pa_mainloop_get_api(pa_mainloop *m) override;
    void pa_mainloop_free(pa_mainloop *m) override;
    int pa_mainloop_iterate(pa_mainloop *m, int block, int *ret) override;

    pa_context* pa_context_new(pa_mainloop_api *api, const char *name) override;
    int pa_context_connect(pa_context *c, const char *server, pa_context_flags flags, const void *api) override;
    void pa_context_set_state_callback(pa_context *c, pa_context_notify_cb_t cb, void *userdata) override;
    pa_context_state_t pa_context_get_state(pa_context *c) override;
    pa_operation* pa_context_get_server_info(pa_context *c, pa_server_info_cb_t cb, void *userdata) override;
    pa_operation* pa_context_get_sink_info_by_name(pa_context *c, const char *name, pa_sink_info_cb_t cb, void *userdata) override;
    pa_operation* pa_context_get_source_info_by_name(pa_context *c, const char *name, pa_source_info_cb_t cb, void *userdata) override;
    void pa_context_disconnect(pa_context *c) override;
    void pa_context_unref(pa_context *c) override;

    pa_stream* pa_stream_new(pa_context *c, const char *name, const pa_sample_spec *ss, const pa_channel_map *map) override;
    void pa_stream_set_state_callback(pa_stream *s, pa_stream_notify_cb_t cb, void *userdata) override;
    void pa_stream_set_read_callback(pa_stream *s, pa_stream_request_cb_t cb, void *userdata) override;
    int pa_stream_connect_record(pa_stream *s, const char *device, const pa_buffer_attr *attr, pa_stream_flags flags) override;
    void pa_stream_disconnect(pa_stream *s) override;
    void pa_stream_unref(pa_stream *s) override;
    int pa_stream_peek(pa_stream *p, const void **data, size_t *nbytes) override;
    void pa_stream_drop(pa_stream *p) override;
    pa_stream_state_t pa_stream_get_state(pa_stream *p) override;
    const pa_sample_spec* pa_stream_get_sample_spec(pa_stream *p) override;
    size_t pa_frame_size(const pa_sample_spec *spec) override;

    void pa_operation_unref(pa_operation *o) override;

    pa_simple *pa_simple_new(const char *server,
                             const char *name,
                             pa_stream_direction_t dir,
                             const char *dev,
                             const char *stream_name,
                             const pa_sample_spec *ss,
                             const pa_channel_map *map,
                             const pa_buffer_attr *attr,
                             int *error) override;
    int pa_simple_write(pa_simple *s, const void *data, size_t bytes, int *error) override;
    int pa_simple_drain(pa_simple *s, int *error) override;
    void pa_simple_free(pa_simple *s) override;
    const char *pa_strerror(int error) override;

private:
    explicit Pulse_Loader();
    ~Pulse_Loader() override;

    typedef pa_mainloop* (*PaMainloopNewFunc)();
    typedef pa_mainloop_api* (*PaMainloopGetApiFunc)(pa_mainloop*);
    typedef void (*PaMainloopFreeFunc)(pa_mainloop*);
    typedef int (*PaMainloopIterateFunc)(pa_mainloop*, int, int*);

    typedef pa_context* (*PaContextNewFunc)(pa_mainloop_api*, const char*);
    typedef int (*PaContextConnectFunc)(pa_context*, const char*, pa_context_flags, const void*);
    typedef void (*PaContextSetStateCallbackFunc)(pa_context*, pa_context_notify_cb_t, void*);
    typedef pa_context_state_t (*PaContextGetStateFunc)(pa_context*);
    typedef pa_operation* (*PaContextGetServerInfoFunc)(pa_context*, pa_server_info_cb_t, void*);
    typedef pa_operation* (*PaContextGetSinkInfoByNameFunc)(pa_context*, const char*, pa_sink_info_cb_t, void*);
    typedef pa_operation* (*PaContextGetSourceInfoByNameFunc)(pa_context*, const char*, pa_source_info_cb_t, void*);
    typedef void (*PaContextDisconnectFunc)(pa_context*);
    typedef void (*PaContextUnrefFunc)(pa_context*);

    typedef pa_stream* (*PaStreamNewFunc)(pa_context*, const char*, const pa_sample_spec*, const pa_channel_map*);
    typedef void (*PaStreamSetStateCallbackFunc)(pa_stream*, pa_stream_notify_cb_t, void*);
    typedef void (*PaStreamSetReadCallbackFunc)(pa_stream*, pa_stream_request_cb_t, void*);
    typedef int (*PaStreamConnectRecordFunc)(pa_stream*, const char*, const pa_buffer_attr*, pa_stream_flags);
    typedef void (*PaStreamDisconnectFunc)(pa_stream*);
    typedef void (*PaStreamUnrefFunc)(pa_stream*);
    typedef int (*PaStreamPeekFunc)(pa_stream*, const void**, size_t*);
    typedef void (*PaStreamDropFunc)(pa_stream*);
    typedef pa_stream_state_t (*PaStreamGetStateFunc)(pa_stream*);
    typedef const pa_sample_spec* (*PaStreamGetSampleSpecFunc)(pa_stream*);
    typedef size_t (*PaFrameSizeFunc)(const pa_sample_spec*);

    typedef void (*PaOperationUnrefFunc)(pa_operation*);

    typedef pa_simple *(*PaSimpleNewFunc)(const char *, const char *, pa_stream_direction_t,
                                          const char *, const char *, const pa_sample_spec *,
                                          const pa_channel_map *, const pa_buffer_attr *, int *);
    typedef int (*PaSimpleWriteFunc)(pa_simple *, const void *, size_t, int *);
    typedef int (*PaSimpleDrainFunc)(pa_simple *, int *);
    typedef void (*PaSimpleFreeFunc)(pa_simple *);
    typedef const char *(*PaStrerrorFunc)(int);

    PaMainloopNewFunc                 m_pa_mainloop_new = nullptr;
    PaMainloopGetApiFunc              m_pa_mainloop_get_api = nullptr;
    PaMainloopFreeFunc                m_pa_mainloop_free = nullptr;
    PaMainloopIterateFunc             m_pa_mainloop_iterate = nullptr;

    PaContextNewFunc                  m_pa_context_new = nullptr;
    PaContextConnectFunc              m_pa_context_connect = nullptr;
    PaContextSetStateCallbackFunc     m_pa_context_set_state_callback = nullptr;
    PaContextGetStateFunc             m_pa_context_get_state = nullptr;
    PaContextGetServerInfoFunc        m_pa_context_get_server_info = nullptr;
    PaContextGetSinkInfoByNameFunc    m_pa_context_get_sink_info_by_name = nullptr;
    PaContextGetSourceInfoByNameFunc  m_pa_context_get_source_info_by_name = nullptr;
    PaContextDisconnectFunc           m_pa_context_disconnect = nullptr;
    PaContextUnrefFunc                m_pa_context_unref = nullptr;

    PaStreamNewFunc                   m_pa_stream_new = nullptr;
    PaStreamSetStateCallbackFunc      m_pa_stream_set_state_callback = nullptr;
    PaStreamSetReadCallbackFunc       m_pa_stream_set_read_callback = nullptr;
    PaStreamConnectRecordFunc         m_pa_stream_connect_record = nullptr;
    PaStreamDisconnectFunc            m_pa_stream_disconnect = nullptr;
    PaStreamUnrefFunc                 m_pa_stream_unref = nullptr;
    PaStreamPeekFunc                  m_pa_stream_peek = nullptr;
    PaStreamDropFunc                  m_pa_stream_drop = nullptr;
    PaStreamGetStateFunc              m_pa_stream_get_state = nullptr;
    PaStreamGetSampleSpecFunc         m_pa_stream_get_sample_spec = nullptr;
    PaFrameSizeFunc                   m_pa_frame_size = nullptr;

    PaOperationUnrefFunc              m_pa_operation_unref = nullptr;

    PaSimpleNewFunc                   m_pa_simple_new = nullptr;
    PaSimpleWriteFunc                 m_pa_simple_write = nullptr;
    PaSimpleDrainFunc                 m_pa_simple_drain = nullptr;
    PaSimpleFreeFunc                  m_pa_simple_free = nullptr;
    PaStrerrorFunc                    m_pa_strerror = nullptr;

    static std::atomic<Pulse_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // PULSE_LOADER_H
