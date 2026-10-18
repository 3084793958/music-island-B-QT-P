#ifndef QDBUS_LOADER_H
#define QDBUS_LOADER_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonValue>
#include <QJsonObject>
#include <QJsonArray>
#include <functional>
#include <atomic>
#include <mutex>
#include <QHash>
#include <QSet>

struct DBusConnection;
struct DBusMessage;
struct DBusMessageIter;
struct DBusError;

#include <stdint.h>
typedef uint32_t dbus_uint32_t;
typedef int32_t  dbus_int32_t;
typedef uint16_t dbus_uint16_t;
typedef int16_t  dbus_int16_t;
typedef uint64_t dbus_uint64_t;
typedef int64_t  dbus_int64_t;
typedef uint32_t dbus_bool_t;
typedef uint32_t dbus_unichar_t;

typedef enum
{
    DBUS_HANDLER_RESULT_HANDLED,
    DBUS_HANDLER_RESULT_NOT_YET_HANDLED,
    DBUS_HANDLER_RESULT_NEED_MEMORY
} DBusHandlerResult;

class QSocketNotifier;
class QTimer;

#include "interfaces/loader/qdbus_loader_interface.h"

class QDbus_Loader : public QObject, public QDbus_Loader_Interface
{
    Q_OBJECT
public:
    static QDbus_Loader *instance();
    static void cleanup();
    QDbus_Loader(const QDbus_Loader &) = delete;
    QDbus_Loader &operator=(const QDbus_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    QVariantList callMethod(const QString &service,
                            const QString &path,
                            const QString &interface,
                            const QString &method,
                            const QVariantList &args = QVariantList()) override;

    bool emitSignal(const QString &path,
                    const QString &interface,
                    const QString &name,
                    const QVariantList &args = QVariantList()) override;

    bool emitTargetedSignal(const QString &service,
                            const QString &path,
                            const QString &interface,
                            const QString &name,
                            const QVariantList &args = QVariantList()) override;

    using SignalCallback = std::function<void(const QVariantList &args)>;
    bool connectSignal(const QString &service,
                       const QString &path,
                       const QString &interface,
                       const QString &name,
                       SignalCallback callback) override;
    bool disconnectSignal(const QString &service,
                          const QString &path,
                          const QString &interface,
                          const QString &name) override;

    bool connectSignalToSlot(const QString &service,
                             const QString &path,
                             const QString &interface,
                             const QString &name,
                             QObject *receiver,
                             const char *slot) override;
    bool disconnectSignalFromSlot(const QString &service,
                                  const QString &path,
                                  const QString &interface,
                                  const QString &name,
                                  QObject *receiver,
                                  const char *slot) override;

    QString getGlobalMenuLayoutJson_for_Raw_GlobalMenu_Manager(const QString &service,
                                                               const QString &path,
                                                               int parentId = 0) override;
    bool connectLayoutUpdatedSignal_for_Raw_GlobalMenu_Manager(const QString &service,
                                                               const QString &path,
                                                               QObject *receiver,
                                                               const char *slot) override;
    bool disconnectLayoutUpdatedSignal_for_Raw_GlobalMenu_Manager(const QString &service,
                                                                  const QString &path,
                                                                  QObject *receiver,
                                                                  const char *slot) override;

private:
    explicit QDbus_Loader(QObject *parent = nullptr);
    ~QDbus_Loader() override;

    // 信号连接信息
    struct SignalSubscription
    {
        QString service;
        QString path;
        QString interface;
        QString name;
        QString matchRule;
        SignalCallback callback;
        QObject *receiver;
        const char *slot;
    };

    // 内部方法
    bool addMatch(const QString &matchRule, SignalCallback callback,
                  QObject *receiver, const char *slot);
    bool removeMatch(const QString &matchRule);
    void dispatchMessage(DBusMessage *msg);
    void installNotifier();
    void dispatchPendingMessages();
    QVariantList extractArgsFromMessage(DBusMessage *msg);
    QVariant extractVariantFromIter(DBusMessageIter *iter);
    bool appendArgsToMessage(DBusMessage *msg, const QVariantList &args);
    bool appendVariantToIter(DBusMessageIter *iter, const QVariant &var);

    QJsonObject buildMenuItemJson(const QString &service, const QString &path,
                                  int menuId, QSet<int> &visitedIds);

    // 回调类型
    typedef DBusHandlerResult (*DBusHandleMessageFunction)(DBusConnection *connection, DBusMessage *message, void *user_data);
    typedef void (*DBusFreeFunction)(void *memory);

    // 动态加载函数指针类型定义
    typedef DBusConnection* (*DBusBusGetFunc)(int type, DBusError *error);
    typedef void (*DBusConnectionUnrefFunc)(DBusConnection *connection);
    typedef int (*DBusConnectionGetUnixFdFunc)(DBusConnection *connection, int *fd);
    typedef void (*DBusConnectionSetExitOnDisconnectFunc)(DBusConnection *connection, int exit_on_disconnect);
    typedef dbus_bool_t (*DBusConnectionSendFunc)(DBusConnection *connection, DBusMessage *message, dbus_uint32_t *serial);
    typedef DBusMessage* (*DBusConnectionSendWithReplyAndBlockFunc)(DBusConnection *connection, DBusMessage *message, int timeout_milliseconds, DBusError *error);
    typedef DBusMessage* (*DBusConnectionPopMessageFunc)(DBusConnection *connection);
    typedef dbus_bool_t (*DBusConnectionReadWriteFunc)(DBusConnection *connection, int timeout_milliseconds);
    typedef dbus_bool_t (*DBusConnectionAddFilterFunc)(DBusConnection *connection, DBusHandleMessageFunction function, void *user_data, DBusFreeFunction free_data_function);

    typedef void (*DBusMessageUnrefFunc)(DBusMessage *message);
    typedef DBusMessage* (*DBusMessageNewSignalFunc)(const char *path, const char *interface, const char *name);
    typedef DBusMessage* (*DBusMessageNewMethodCallFunc)(const char *destination, const char *path, const char *interface, const char *method);
    typedef dbus_bool_t (*DBusMessageAppendArgsFunc)(DBusMessage *message, int first_arg_type, ...);
    typedef dbus_bool_t (*DBusMessageGetArgsFunc)(DBusMessage *message, DBusError *error, int first_arg_type, ...);
    typedef dbus_bool_t (*DBusMessageIsErrorFunc)(DBusMessage *message, const char *error_name);
    typedef int (*DBusMessageGetTypeFunc)(DBusMessage *message);
    typedef const char* (*DBusMessageGetPathFunc)(DBusMessage *message);
    typedef const char* (*DBusMessageGetInterfaceFunc)(DBusMessage *message);
    typedef const char* (*DBusMessageGetMemberFunc)(DBusMessage *message);
    typedef const char* (*DBusMessageGetErrorNameFunc)(DBusMessage *message);
    typedef dbus_bool_t (*DBusMessageIterInitFunc)(DBusMessage *message, DBusMessageIter *iter);
    typedef int (*DBusMessageIterGetArgTypeFunc)(DBusMessageIter *iter);
    typedef void (*DBusMessageIterGetBasicFunc)(DBusMessageIter *iter, void *value);
    typedef dbus_bool_t (*DBusMessageIterNextFunc)(DBusMessageIter *iter);
    typedef void (*DBusMessageIterRecurseFunc)(DBusMessageIter *iter, DBusMessageIter *sub);
    typedef char* (*DBusMessageIterGetSignatureFunc)(DBusMessageIter *iter);
    typedef void (*DBusMessageIterInitAppendFunc)(DBusMessage *message, DBusMessageIter *iter);
    typedef dbus_bool_t (*DBusMessageIterAppendBasicFunc)(DBusMessageIter *iter, int type, const void *value);
    typedef dbus_bool_t (*DBusMessageIterOpenContainerFunc)(DBusMessageIter *iter, int type, const char *contained_signature, DBusMessageIter *sub);
    typedef dbus_bool_t (*DBusMessageIterCloseContainerFunc)(DBusMessageIter *iter, DBusMessageIter *sub);
    typedef dbus_bool_t (*DBusMessageSetDestinationFunc)(DBusMessage *message, const char *destination);

    typedef void (*DBusErrorInitFunc)(DBusError *error);
    typedef void (*DBusErrorFreeFunc)(DBusError *error);
    typedef dbus_bool_t (*DBusErrorIsSetFunc)(const DBusError *error);

    typedef void (*DBusFreeFunc)(void *memory);
    typedef dbus_bool_t (*DBusBusAddMatchFunc)(DBusConnection *connection, const char *rule, DBusError *error);
    typedef void (*DBusBusRemoveMatchFunc)(DBusConnection *connection, const char *rule, DBusError *error);
    typedef dbus_bool_t (*DBusConnectionGetIsConnectedFunc)(DBusConnection *connection);


    // 函数指针成员
    DBusBusGetFunc m_bus_get = nullptr;
    DBusConnectionUnrefFunc m_conn_unref = nullptr;
    DBusConnectionGetUnixFdFunc m_conn_get_fd = nullptr;
    DBusConnectionSetExitOnDisconnectFunc m_conn_set_exit = nullptr;
    DBusConnectionSendFunc m_conn_send = nullptr;
    DBusConnectionSendWithReplyAndBlockFunc m_conn_send_with_reply = nullptr;
    DBusConnectionPopMessageFunc m_conn_pop_message = nullptr;
    DBusConnectionReadWriteFunc m_conn_read_write = nullptr;
    DBusConnectionAddFilterFunc m_conn_add_filter = nullptr;

    DBusMessageUnrefFunc m_msg_unref = nullptr;
    DBusMessageNewSignalFunc m_msg_new_signal = nullptr;
    DBusMessageNewMethodCallFunc m_msg_new_method_call = nullptr;
    DBusMessageAppendArgsFunc m_msg_append_args = nullptr;
    DBusMessageGetArgsFunc m_msg_get_args = nullptr;
    DBusMessageIsErrorFunc m_msg_is_error = nullptr;
    DBusMessageGetTypeFunc m_msg_get_type = nullptr;
    DBusMessageGetPathFunc m_msg_get_path = nullptr;
    DBusMessageGetInterfaceFunc m_msg_get_interface = nullptr;
    DBusMessageGetMemberFunc m_msg_get_member = nullptr;
    DBusMessageGetErrorNameFunc m_msg_get_error_name = nullptr;
    DBusMessageIterInitFunc m_msg_iter_init = nullptr;
    DBusMessageIterGetArgTypeFunc m_msg_iter_get_arg_type = nullptr;
    DBusMessageIterGetBasicFunc m_msg_iter_get_basic = nullptr;
    DBusMessageIterNextFunc m_msg_iter_next = nullptr;
    DBusMessageIterRecurseFunc m_msg_iter_recurse = nullptr;
    DBusMessageIterGetSignatureFunc m_msg_iter_get_signature = nullptr;
    DBusMessageIterInitAppendFunc m_msg_iter_init_append = nullptr;
    DBusMessageIterAppendBasicFunc m_msg_iter_append_basic = nullptr;
    DBusMessageIterOpenContainerFunc m_msg_iter_open_container = nullptr;
    DBusMessageIterCloseContainerFunc m_msg_iter_close_container = nullptr;
    DBusMessageSetDestinationFunc m_msg_set_destination = nullptr;

    DBusErrorInitFunc m_error_init = nullptr;
    DBusErrorFreeFunc m_error_free = nullptr;
    DBusErrorIsSetFunc m_error_is_set = nullptr;

    DBusFreeFunc m_dbus_free = nullptr;
    DBusBusAddMatchFunc m_bus_add_match = nullptr;
    DBusBusRemoveMatchFunc m_bus_remove_match = nullptr;
    DBusConnectionGetIsConnectedFunc m_conn_get_is_connected = nullptr;

    DBusConnection *m_connection = nullptr;
    QHash<QString, SignalSubscription*> m_subscriptions;
    QSet<QString> m_pendingRules;

    QSocketNotifier *m_notifier = nullptr;
    int m_emptyTriggerCount = 0;
    QTimer *m_reenableTimer = nullptr;
    void updateNotifierState();

    static std::atomic<QDbus_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // QDBUS_LOADER_H
