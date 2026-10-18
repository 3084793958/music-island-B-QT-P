#include "alsa_loader.h"
#include "global_loader.h"

std::atomic<Alsa_Loader *> Alsa_Loader::m_instance{nullptr};
std::mutex Alsa_Loader::m_mutex;

Alsa_Loader *Alsa_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Alsa_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Alsa_Loader::cleanup()
{
    Alsa_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Alsa_Loader::Alsa_Loader()
{
    loadLibrary();
}
Alsa_Loader::~Alsa_Loader()
{}
int Alsa_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_libasound, "libasound.so.2.0.0", "libasound.so.2", "libasound"},
                {
                    {reinterpret_cast<void**>(&m_snd_pcm_open),                       {"snd_pcm_open"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_close),                      {"snd_pcm_close"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_prepare),                    {"snd_pcm_prepare"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_drop),                       {"snd_pcm_drop"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_drain),                      {"snd_pcm_drain"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_readi),                      {"snd_pcm_readi"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_writei),                     {"snd_pcm_writei"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_any),              {"snd_pcm_hw_params_any"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_set_access),       {"snd_pcm_hw_params_set_access"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_set_format),       {"snd_pcm_hw_params_set_format"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_set_channels),     {"snd_pcm_hw_params_set_channels"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_set_rate_near),    {"snd_pcm_hw_params_set_rate_near"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params),                  {"snd_pcm_hw_params"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_free),             {"snd_pcm_hw_params_free"}},
                    {reinterpret_cast<void**>(&m_snd_pcm_hw_params_malloc),           {"snd_pcm_hw_params_malloc"}},
                    {reinterpret_cast<void**>(&m_snd_strerror),                       {"snd_strerror"}}
                },
                "libasound", force);
}
bool Alsa_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("libasound");
}
P_Version Alsa_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
int Alsa_Loader::snd_pcm_open(snd_pcm_t** pcm, const char* name, int stream, int mode)
{
    return m_snd_pcm_open ? m_snd_pcm_open(pcm, name, stream, mode) : -1;
}
int Alsa_Loader::snd_pcm_close(snd_pcm_t* pcm)
{
    return m_snd_pcm_close ? m_snd_pcm_close(pcm) : -1;
}
int Alsa_Loader::snd_pcm_prepare(snd_pcm_t* pcm)
{
    return m_snd_pcm_prepare ? m_snd_pcm_prepare(pcm) : -1;
}
int Alsa_Loader::snd_pcm_drop(snd_pcm_t* pcm)
{
    return m_snd_pcm_drop ? m_snd_pcm_drop(pcm) : -1;
}
int Alsa_Loader::snd_pcm_drain(snd_pcm_t* pcm)
{
    return m_snd_pcm_drain ? m_snd_pcm_drain(pcm) : -1;
}
snd_pcm_sframes_t Alsa_Loader::snd_pcm_readi(snd_pcm_t* pcm, void* buffer, unsigned long size)
{
    return m_snd_pcm_readi ? m_snd_pcm_readi(pcm, buffer, size) : -1;
}
snd_pcm_sframes_t Alsa_Loader::snd_pcm_writei(snd_pcm_t* pcm, const void* buffer, unsigned long size)
{
    return m_snd_pcm_writei ? m_snd_pcm_writei(pcm, buffer, size) : -1;
}
int Alsa_Loader::snd_pcm_hw_params_any(snd_pcm_t* pcm, snd_pcm_hw_params_t* params)
{
    return m_snd_pcm_hw_params_any ? m_snd_pcm_hw_params_any(pcm, params) : -1;
}
int Alsa_Loader::snd_pcm_hw_params_set_access(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, int access)
{
    return m_snd_pcm_hw_params_set_access ? m_snd_pcm_hw_params_set_access(pcm, params, access) : -1;
}
int Alsa_Loader::snd_pcm_hw_params_set_format(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, int format)
{
    return m_snd_pcm_hw_params_set_format ? m_snd_pcm_hw_params_set_format(pcm, params, format) : -1;
}
int Alsa_Loader::snd_pcm_hw_params_set_channels(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int val)
{
    return m_snd_pcm_hw_params_set_channels ? m_snd_pcm_hw_params_set_channels(pcm, params, val) : -1;
}
int Alsa_Loader::snd_pcm_hw_params_set_rate_near(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int* val, int* dir)
{
    return m_snd_pcm_hw_params_set_rate_near ? m_snd_pcm_hw_params_set_rate_near(pcm, params, val, dir) : -1;
}
int Alsa_Loader::snd_pcm_hw_params(snd_pcm_t* pcm, snd_pcm_hw_params_t* params)
{
    return m_snd_pcm_hw_params ? m_snd_pcm_hw_params(pcm, params) : -1;
}
void Alsa_Loader::snd_pcm_hw_params_free(snd_pcm_hw_params_t* params)
{
    if (m_snd_pcm_hw_params_free)
    {
        m_snd_pcm_hw_params_free(params);
    }
}
int Alsa_Loader::snd_pcm_hw_params_malloc(snd_pcm_hw_params_t** ptr)
{
    return m_snd_pcm_hw_params_malloc ? m_snd_pcm_hw_params_malloc(ptr) : -1;
}
const char* Alsa_Loader::snd_strerror(int errnum)
{
    return m_snd_strerror ? m_snd_strerror(errnum) : "Unknown error";
}
