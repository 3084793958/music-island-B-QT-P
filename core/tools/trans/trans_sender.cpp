#include "trans_sender.h"

std::atomic<Trans_Sender *> Trans_Sender::m_instance{nullptr};
std::mutex Trans_Sender::m_mutex;

Trans_Sender *Trans_Sender::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Trans_Sender();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Trans_Sender::cleanup()
{
    Trans_Sender *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

Trans_Sender::Trans_Sender()
    :QObject(nullptr)
{}

void Trans_Sender::Trans_All()
{
    TranslatableBase::retranslateAll();
    emit instance()->Trans_sig();
}
