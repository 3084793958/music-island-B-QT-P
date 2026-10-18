#ifndef ALSA_LOADER_H
#define ALSA_LOADER_H

#include <atomic>
#include <mutex>
#include "interfaces/loader/alsa_loader_interface.h"

class Alsa_Loader : public Alsa_Loader_Interface
{
public:
    static Alsa_Loader *instance();
    static void cleanup();
    Alsa_Loader(const Alsa_Loader &) = delete;
    Alsa_Loader &operator=(const Alsa_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;

    P_Version loader_version() override;

    int snd_pcm_open(snd_pcm_t** pcm, const char* name, int stream, int mode) override;
    int snd_pcm_close(snd_pcm_t* pcm) override;
    int snd_pcm_prepare(snd_pcm_t* pcm) override;
    int snd_pcm_drop(snd_pcm_t* pcm) override;
    int snd_pcm_drain(snd_pcm_t* pcm) override;
    snd_pcm_sframes_t snd_pcm_readi(snd_pcm_t* pcm, void* buffer, unsigned long size) override;
    snd_pcm_sframes_t snd_pcm_writei(snd_pcm_t* pcm, const void* buffer, unsigned long size) override;
    int snd_pcm_hw_params_any(snd_pcm_t* pcm, snd_pcm_hw_params_t* params) override;
    int snd_pcm_hw_params_set_access(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, int access) override;
    int snd_pcm_hw_params_set_format(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, int format) override;
    int snd_pcm_hw_params_set_channels(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int val) override;
    int snd_pcm_hw_params_set_rate_near(snd_pcm_t* pcm, snd_pcm_hw_params_t* params, unsigned int* val, int* dir) override;
    int snd_pcm_hw_params(snd_pcm_t* pcm, snd_pcm_hw_params_t* params) override;
    void snd_pcm_hw_params_free(snd_pcm_hw_params_t* params) override;
    int snd_pcm_hw_params_malloc(snd_pcm_hw_params_t** ptr) override;
    const char* snd_strerror(int errnum) override;

private:
    explicit Alsa_Loader();
    ~Alsa_Loader() override;

    snd_pcm_open_func                  m_snd_pcm_open = nullptr;
    snd_pcm_close_func                 m_snd_pcm_close = nullptr;
    snd_pcm_prepare_func               m_snd_pcm_prepare = nullptr;
    snd_pcm_drop_func                  m_snd_pcm_drop = nullptr;
    snd_pcm_drain_func                 m_snd_pcm_drain = nullptr;
    snd_pcm_readi_func                 m_snd_pcm_readi = nullptr;
    snd_pcm_writei_func                m_snd_pcm_writei = nullptr;
    snd_pcm_hw_params_any_func         m_snd_pcm_hw_params_any = nullptr;
    snd_pcm_hw_params_set_access_func  m_snd_pcm_hw_params_set_access = nullptr;
    snd_pcm_hw_params_set_format_func  m_snd_pcm_hw_params_set_format = nullptr;
    snd_pcm_hw_params_set_channels_func m_snd_pcm_hw_params_set_channels = nullptr;
    snd_pcm_hw_params_set_rate_near_func m_snd_pcm_hw_params_set_rate_near = nullptr;
    snd_pcm_hw_params_func             m_snd_pcm_hw_params = nullptr;
    snd_pcm_hw_params_free_func        m_snd_pcm_hw_params_free = nullptr;
    snd_pcm_hw_params_malloc_func      m_snd_pcm_hw_params_malloc = nullptr;
    snd_strerror_func                  m_snd_strerror = nullptr;

    static std::atomic<Alsa_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // ALSA_LOADER_H
