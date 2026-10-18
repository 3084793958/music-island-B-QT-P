#include "qdbus_loader.h"
#include "global_loader.h"


struct DBusError
{
    const char *name;
    const char *message;
    unsigned int dummy1 : 1;
    unsigned int dummy2 : 1;
    unsigned int dummy3 : 1;
    unsigned int dummy4 : 1;
    unsigned int dummy5 : 1;
    void *padding1;
};
#define DBUS_ERROR_INIT { nullptr, nullptr, 1, 0, 0, 0, 0, nullptr }

struct DBusMessageIter
{
    void *dummy1;
    void *dummy2;
    dbus_uint32_t dummy3;
    int dummy4;
    int dummy5;
    int dummy6;
    int dummy7;
    int dummy8;
    int dummy9;
    int dummy10;
    int dummy11;
    int pad1;
    void *pad2;
    void *pad3;
};
#define DBUS_MESSAGE_ITER_INIT_CLOSED { nullptr, nullptr, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, nullptr, nullptr }

#define DBUS_LITTLE_ENDIAN ('l')
#define DBUS_BIG_ENDIAN    ('B')
#define DBUS_MAJOR_PROTOCOL_VERSION 1

#define DBUS_TYPE_INVALID       (static_cast<int>('\0'))
#define DBUS_TYPE_BYTE          (static_cast<int>('y'))
#define DBUS_TYPE_BOOLEAN       (static_cast<int>('b'))
#define DBUS_TYPE_INT16         (static_cast<int>('n'))
#define DBUS_TYPE_UINT16        (static_cast<int>('q'))
#define DBUS_TYPE_INT32         (static_cast<int>('i'))
#define DBUS_TYPE_UINT32        (static_cast<int>('u'))
#define DBUS_TYPE_INT64         (static_cast<int>('x'))
#define DBUS_TYPE_UINT64        (static_cast<int>('t'))
#define DBUS_TYPE_DOUBLE        (static_cast<int>('d'))
#define DBUS_TYPE_STRING        (static_cast<int>('s'))
#define DBUS_TYPE_OBJECT_PATH   (static_cast<int>('o'))
#define DBUS_TYPE_SIGNATURE     (static_cast<int>('g'))
#define DBUS_TYPE_UNIX_FD       (static_cast<int>('h'))
#define DBUS_TYPE_ARRAY         (static_cast<int>('a'))
#define DBUS_TYPE_VARIANT       (static_cast<int>('v'))
#define DBUS_TYPE_STRUCT        (static_cast<int>('r'))
#define DBUS_TYPE_DICT_ENTRY    (static_cast<int>('e'))

#define DBUS_TYPE_INVALID_AS_STRING        "\0"
#define DBUS_TYPE_BYTE_AS_STRING           "y"
#define DBUS_TYPE_BOOLEAN_AS_STRING        "b"
#define DBUS_TYPE_INT16_AS_STRING          "n"
#define DBUS_TYPE_UINT16_AS_STRING         "q"
#define DBUS_TYPE_INT32_AS_STRING          "i"
#define DBUS_TYPE_UINT32_AS_STRING         "u"
#define DBUS_TYPE_INT64_AS_STRING          "x"
#define DBUS_TYPE_UINT64_AS_STRING         "t"
#define DBUS_TYPE_DOUBLE_AS_STRING         "d"
#define DBUS_TYPE_STRING_AS_STRING         "s"
#define DBUS_TYPE_OBJECT_PATH_AS_STRING    "o"
#define DBUS_TYPE_SIGNATURE_AS_STRING      "g"
#define DBUS_TYPE_UNIX_FD_AS_STRING        "h"
#define DBUS_TYPE_ARRAY_AS_STRING          "a"
#define DBUS_TYPE_VARIANT_AS_STRING        "v"
#define DBUS_TYPE_STRUCT_AS_STRING         "r"
#define DBUS_TYPE_DICT_ENTRY_AS_STRING     "e"

#define DBUS_STRUCT_BEGIN_CHAR          (static_cast<int>('('))
#define DBUS_STRUCT_END_CHAR            (static_cast<int>(')'))
#define DBUS_DICT_ENTRY_BEGIN_CHAR      (static_cast<int>('{'))
#define DBUS_DICT_ENTRY_END_CHAR        (static_cast<int>('}'))

#define DBUS_STRUCT_BEGIN_CHAR_AS_STRING     "("
#define DBUS_STRUCT_END_CHAR_AS_STRING       ")"
#define DBUS_DICT_ENTRY_BEGIN_CHAR_AS_STRING "{"
#define DBUS_DICT_ENTRY_END_CHAR_AS_STRING   "}"

#define DBUS_NUMBER_OF_TYPES    (16)
#define DBUS_MAXIMUM_NAME_LENGTH 255
#define DBUS_MAXIMUM_SIGNATURE_LENGTH 255
#define DBUS_MAXIMUM_MATCH_RULE_LENGTH 1024
#define DBUS_MAXIMUM_MATCH_RULE_ARG_NUMBER 63
#define DBUS_MAXIMUM_ARRAY_LENGTH (67108864)
#define DBUS_MAXIMUM_ARRAY_LENGTH_BITS 26
#define DBUS_MAXIMUM_MESSAGE_LENGTH (DBUS_MAXIMUM_ARRAY_LENGTH * 2)
#define DBUS_MAXIMUM_MESSAGE_LENGTH_BITS 27
#define DBUS_MAXIMUM_MESSAGE_UNIX_FDS (DBUS_MAXIMUM_MESSAGE_LENGTH/4)
#define DBUS_MAXIMUM_MESSAGE_UNIX_FDS_BITS (DBUS_MAXIMUM_MESSAGE_LENGTH_BITS-2)
#define DBUS_MAXIMUM_TYPE_RECURSION_DEPTH 32

#define DBUS_MESSAGE_TYPE_INVALID       0
#define DBUS_MESSAGE_TYPE_METHOD_CALL   1
#define DBUS_MESSAGE_TYPE_METHOD_RETURN 2
#define DBUS_MESSAGE_TYPE_ERROR         3
#define DBUS_MESSAGE_TYPE_SIGNAL        4
#define DBUS_NUM_MESSAGE_TYPES          5

#define DBUS_HEADER_FLAG_NO_REPLY_EXPECTED 0x1
#define DBUS_HEADER_FLAG_NO_AUTO_START     0x2
#define DBUS_HEADER_FLAG_ALLOW_INTERACTIVE_AUTHORIZATION 0x4

#define DBUS_HEADER_FIELD_INVALID        0
#define DBUS_HEADER_FIELD_PATH           1
#define DBUS_HEADER_FIELD_INTERFACE      2
#define DBUS_HEADER_FIELD_MEMBER         3
#define DBUS_HEADER_FIELD_ERROR_NAME     4
#define DBUS_HEADER_FIELD_REPLY_SERIAL   5
#define DBUS_HEADER_FIELD_DESTINATION    6
#define DBUS_HEADER_FIELD_SENDER         7
#define DBUS_HEADER_FIELD_SIGNATURE      8
#define DBUS_HEADER_FIELD_UNIX_FDS       9
#define DBUS_HEADER_FIELD_LAST DBUS_HEADER_FIELD_UNIX_FDS

#define DBUS_HEADER_SIGNATURE                   \
     DBUS_TYPE_BYTE_AS_STRING                   \
     DBUS_TYPE_BYTE_AS_STRING                   \
     DBUS_TYPE_BYTE_AS_STRING                   \
     DBUS_TYPE_BYTE_AS_STRING                   \
     DBUS_TYPE_UINT32_AS_STRING                 \
     DBUS_TYPE_UINT32_AS_STRING                 \
     DBUS_TYPE_ARRAY_AS_STRING                  \
     DBUS_STRUCT_BEGIN_CHAR_AS_STRING           \
     DBUS_TYPE_BYTE_AS_STRING                   \
     DBUS_TYPE_VARIANT_AS_STRING                \
     DBUS_STRUCT_END_CHAR_AS_STRING

#define DBUS_MINIMUM_HEADER_SIZE 16

#define DBUS_ERROR_FAILED                     "org.freedesktop.DBus.Error.Failed"
#define DBUS_ERROR_NO_MEMORY                  "org.freedesktop.DBus.Error.NoMemory"
#define DBUS_ERROR_SERVICE_UNKNOWN            "org.freedesktop.DBus.Error.ServiceUnknown"
#define DBUS_ERROR_NAME_HAS_NO_OWNER          "org.freedesktop.DBus.Error.NameHasNoOwner"
#define DBUS_ERROR_NO_REPLY                   "org.freedesktop.DBus.Error.NoReply"
#define DBUS_ERROR_IO_ERROR                   "org.freedesktop.DBus.Error.IOError"
#define DBUS_ERROR_BAD_ADDRESS                "org.freedesktop.DBus.Error.BadAddress"
#define DBUS_ERROR_NOT_SUPPORTED              "org.freedesktop.DBus.Error.NotSupported"
#define DBUS_ERROR_LIMITS_EXCEEDED            "org.freedesktop.DBus.Error.LimitsExceeded"
#define DBUS_ERROR_ACCESS_DENIED              "org.freedesktop.DBus.Error.AccessDenied"
#define DBUS_ERROR_AUTH_FAILED                "org.freedesktop.DBus.Error.AuthFailed"
#define DBUS_ERROR_NO_SERVER                  "org.freedesktop.DBus.Error.NoServer"
#define DBUS_ERROR_TIMEOUT                    "org.freedesktop.DBus.Error.Timeout"
#define DBUS_ERROR_NO_NETWORK                 "org.freedesktop.DBus.Error.NoNetwork"
#define DBUS_ERROR_ADDRESS_IN_USE             "org.freedesktop.DBus.Error.AddressInUse"
#define DBUS_ERROR_DISCONNECTED               "org.freedesktop.DBus.Error.Disconnected"
#define DBUS_ERROR_INVALID_ARGS               "org.freedesktop.DBus.Error.InvalidArgs"
#define DBUS_ERROR_FILE_NOT_FOUND             "org.freedesktop.DBus.Error.FileNotFound"
#define DBUS_ERROR_FILE_EXISTS                "org.freedesktop.DBus.Error.FileExists"
#define DBUS_ERROR_UNKNOWN_METHOD             "org.freedesktop.DBus.Error.UnknownMethod"
#define DBUS_ERROR_UNKNOWN_OBJECT             "org.freedesktop.DBus.Error.UnknownObject"
#define DBUS_ERROR_UNKNOWN_INTERFACE          "org.freedesktop.DBus.Error.UnknownInterface"
#define DBUS_ERROR_UNKNOWN_PROPERTY           "org.freedesktop.DBus.Error.UnknownProperty"
#define DBUS_ERROR_PROPERTY_READ_ONLY         "org.freedesktop.DBus.Error.PropertyReadOnly"
#define DBUS_ERROR_TIMED_OUT                  "org.freedesktop.DBus.Error.TimedOut"
#define DBUS_ERROR_MATCH_RULE_NOT_FOUND       "org.freedesktop.DBus.Error.MatchRuleNotFound"
#define DBUS_ERROR_MATCH_RULE_INVALID         "org.freedesktop.DBus.Error.MatchRuleInvalid"
#define DBUS_ERROR_SPAWN_EXEC_FAILED          "org.freedesktop.DBus.Error.Spawn.ExecFailed"
#define DBUS_ERROR_SPAWN_FORK_FAILED          "org.freedesktop.DBus.Error.Spawn.ForkFailed"
#define DBUS_ERROR_SPAWN_CHILD_EXITED         "org.freedesktop.DBus.Error.Spawn.ChildExited"
#define DBUS_ERROR_SPAWN_CHILD_SIGNALED       "org.freedesktop.DBus.Error.Spawn.ChildSignaled"
#define DBUS_ERROR_SPAWN_FAILED               "org.freedesktop.DBus.Error.Spawn.Failed"
#define DBUS_ERROR_SPAWN_SETUP_FAILED         "org.freedesktop.DBus.Error.Spawn.FailedToSetup"
#define DBUS_ERROR_SPAWN_CONFIG_INVALID       "org.freedesktop.DBus.Error.Spawn.ConfigInvalid"
#define DBUS_ERROR_SPAWN_SERVICE_INVALID      "org.freedesktop.DBus.Error.Spawn.ServiceNotValid"
#define DBUS_ERROR_SPAWN_SERVICE_NOT_FOUND    "org.freedesktop.DBus.Error.Spawn.ServiceNotFound"
#define DBUS_ERROR_SPAWN_PERMISSIONS_INVALID  "org.freedesktop.DBus.Error.Spawn.PermissionsInvalid"
#define DBUS_ERROR_SPAWN_FILE_INVALID         "org.freedesktop.DBus.Error.Spawn.FileInvalid"
#define DBUS_ERROR_SPAWN_NO_MEMORY            "org.freedesktop.DBus.Error.Spawn.NoMemory"
#define DBUS_ERROR_UNIX_PROCESS_ID_UNKNOWN    "org.freedesktop.DBus.Error.UnixProcessIdUnknown"
#define DBUS_ERROR_INVALID_SIGNATURE          "org.freedesktop.DBus.Error.InvalidSignature"
#define DBUS_ERROR_INVALID_FILE_CONTENT       "org.freedesktop.DBus.Error.InvalidFileContent"
#define DBUS_ERROR_SELINUX_SECURITY_CONTEXT_UNKNOWN    "org.freedesktop.DBus.Error.SELinuxSecurityContextUnknown"
#define DBUS_ERROR_ADT_AUDIT_DATA_UNKNOWN     "org.freedesktop.DBus.Error.AdtAuditDataUnknown"
#define DBUS_ERROR_OBJECT_PATH_IN_USE         "org.freedesktop.DBus.Error.ObjectPathInUse"
#define DBUS_ERROR_INCONSISTENT_MESSAGE       "org.freedesktop.DBus.Error.InconsistentMessage"
#define DBUS_ERROR_INTERACTIVE_AUTHORIZATION_REQUIRED "org.freedesktop.DBus.Error.InteractiveAuthorizationRequired"

typedef enum
{
    DBUS_BUS_SESSION,
    DBUS_BUS_SYSTEM,
    DBUS_BUS_STARTER
} DBusBusType;

#define DBUS_SERVICE_DBUS      "org.freedesktop.DBus"
#define DBUS_PATH_DBUS  "/org/freedesktop/DBus"
#define DBUS_PATH_LOCAL "/org/freedesktop/DBus/Local"
#define DBUS_INTERFACE_DBUS           "org.freedesktop.DBus"
#define DBUS_INTERFACE_MONITORING     "org.freedesktop.DBus.Monitoring"
#define DBUS_INTERFACE_VERBOSE        "org.freedesktop.DBus.Verbose"
#define DBUS_INTERFACE_INTROSPECTABLE "org.freedesktop.DBus.Introspectable"
#define DBUS_INTERFACE_PROPERTIES     "org.freedesktop.DBus.Properties"
#define DBUS_INTERFACE_PEER           "org.freedesktop.DBus.Peer"
#define DBUS_INTERFACE_LOCAL "org.freedesktop.DBus.Local"

#define DBUS_NAME_FLAG_ALLOW_REPLACEMENT 0x1
#define DBUS_NAME_FLAG_REPLACE_EXISTING  0x2
#define DBUS_NAME_FLAG_DO_NOT_QUEUE      0x4

#define DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER  1
#define DBUS_REQUEST_NAME_REPLY_IN_QUEUE       2
#define DBUS_REQUEST_NAME_REPLY_EXISTS         3
#define DBUS_REQUEST_NAME_REPLY_ALREADY_OWNER  4

#define DBUS_RELEASE_NAME_REPLY_RELEASED        1
#define DBUS_RELEASE_NAME_REPLY_NON_EXISTENT    2
#define DBUS_RELEASE_NAME_REPLY_NOT_OWNER       3

#define DBUS_START_REPLY_SUCCESS         1
#define DBUS_START_REPLY_ALREADY_RUNNING 2

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct DBusMessageIter DBusMessageIter;
typedef struct DBusError DBusError;



#include <QSocketNotifier>
#include <QCoreApplication>
#include <QMetaObject>
#include <QJsonDocument>
#include <QRegularExpression>
#include <cstring>
#include <new>
#include <QTimer>

std::atomic<QDbus_Loader *> QDbus_Loader::m_instance{nullptr};
std::mutex QDbus_Loader::m_mutex;

QDbus_Loader *QDbus_Loader::instance()
{
    QDbus_Loader *tmp = m_instance.load(std::memory_order_acquire);
    if (tmp == nullptr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (tmp == nullptr)
        {
            tmp = new QDbus_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void QDbus_Loader::cleanup()
{
    QDbus_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

QDbus_Loader::QDbus_Loader(QObject *parent)
    : QObject(parent)
{
    loadLibrary();
}
QDbus_Loader::~QDbus_Loader()
{
    qDeleteAll(m_subscriptions);
    m_subscriptions.clear();

    if (m_reenableTimer)
    {
        m_reenableTimer->stop();
        delete m_reenableTimer;
        m_reenableTimer = nullptr;
    }

    if (m_connection && m_conn_unref)
    {
        m_conn_unref(m_connection);
    }
}
bool QDbus_Loader::isLoaded() const
{
    return m_connection != nullptr;
}
P_Version QDbus_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
int QDbus_Loader::loadLibrary(bool force)
{
    int ret = Global_Loader::instance()->loadLibrary(
        {Global_Loader::defaultPath_dbus1, "libdbus-1.so.3", "libdbus-1.so", "dbus-1"},
        {
            {reinterpret_cast<void**>(&m_bus_get), {"dbus_bus_get"}},
            {reinterpret_cast<void**>(&m_conn_unref), {"dbus_connection_unref"}},
            {reinterpret_cast<void**>(&m_conn_get_fd), {"dbus_connection_get_unix_fd"}},
            {reinterpret_cast<void**>(&m_conn_set_exit), {"dbus_connection_set_exit_on_disconnect"}},
            {reinterpret_cast<void**>(&m_conn_send), {"dbus_connection_send"}},
            {reinterpret_cast<void**>(&m_conn_send_with_reply), {"dbus_connection_send_with_reply_and_block"}},
            {reinterpret_cast<void**>(&m_conn_pop_message), {"dbus_connection_pop_message"}},
            {reinterpret_cast<void**>(&m_conn_read_write), {"dbus_connection_read_write"}},
            {reinterpret_cast<void**>(&m_conn_add_filter), {"dbus_connection_add_filter"}},
            {reinterpret_cast<void**>(&m_msg_unref), {"dbus_message_unref"}},
            {reinterpret_cast<void**>(&m_msg_new_signal), {"dbus_message_new_signal"}},
            {reinterpret_cast<void**>(&m_msg_new_method_call), {"dbus_message_new_method_call"}},
            {reinterpret_cast<void**>(&m_msg_append_args), {"dbus_message_append_args"}},
            {reinterpret_cast<void**>(&m_msg_get_args), {"dbus_message_get_args"}},
            {reinterpret_cast<void**>(&m_msg_is_error), {"dbus_message_is_error"}},
            {reinterpret_cast<void**>(&m_msg_get_type), {"dbus_message_get_type"}},
            {reinterpret_cast<void**>(&m_msg_get_path), {"dbus_message_get_path"}},
            {reinterpret_cast<void**>(&m_msg_get_interface), {"dbus_message_get_interface"}},
            {reinterpret_cast<void**>(&m_msg_get_member), {"dbus_message_get_member"}},
            {reinterpret_cast<void**>(&m_msg_get_error_name), {"dbus_message_get_error_name"}},
            {reinterpret_cast<void**>(&m_msg_iter_init), {"dbus_message_iter_init"}},
            {reinterpret_cast<void**>(&m_msg_iter_get_arg_type), {"dbus_message_iter_get_arg_type"}},
            {reinterpret_cast<void**>(&m_msg_iter_get_basic), {"dbus_message_iter_get_basic"}},
            {reinterpret_cast<void**>(&m_msg_iter_next), {"dbus_message_iter_next"}},
            {reinterpret_cast<void**>(&m_msg_iter_recurse), {"dbus_message_iter_recurse"}},
            {reinterpret_cast<void**>(&m_msg_iter_get_signature), {"dbus_message_iter_get_signature"}},
            {reinterpret_cast<void**>(&m_msg_iter_init_append), {"dbus_message_iter_init_append"}},
            {reinterpret_cast<void**>(&m_msg_iter_append_basic), {"dbus_message_iter_append_basic"}},
            {reinterpret_cast<void**>(&m_msg_iter_open_container), {"dbus_message_iter_open_container"}},
            {reinterpret_cast<void**>(&m_msg_iter_close_container), {"dbus_message_iter_close_container"}},
            {reinterpret_cast<void**>(&m_msg_set_destination), {"dbus_message_set_destination"}},
            {reinterpret_cast<void**>(&m_error_init), {"dbus_error_init"}},
            {reinterpret_cast<void**>(&m_error_free), {"dbus_error_free"}},
            {reinterpret_cast<void**>(&m_error_is_set), {"dbus_error_is_set"}},
            {reinterpret_cast<void**>(&m_dbus_free), {"dbus_free"}},
            {reinterpret_cast<void**>(&m_bus_add_match), {"dbus_bus_add_match"}},
            {reinterpret_cast<void**>(&m_bus_remove_match), {"dbus_bus_remove_match"}},
            {reinterpret_cast<void**>(&m_conn_get_is_connected), {"dbus_connection_get_is_connected"}}
        },
        "dbus-1",
        force
    );

    if (ret < 0)
    {
        return ret;
    }

    // [patch:harden_loaders]
    // 关键函数指针缺失时直接失败,避免后续空指针
    if (!m_error_init || !m_error_free || !m_error_is_set
        || !m_bus_get || !m_conn_set_exit
        || !m_conn_get_fd || !m_conn_read_write || !m_conn_pop_message
        || !m_conn_get_is_connected || !m_conn_unref
        || !m_conn_send || !m_conn_send_with_reply
        || !m_msg_unref || !m_msg_new_signal || !m_msg_new_method_call
        || !m_msg_iter_init || !m_msg_iter_get_arg_type || !m_msg_iter_get_basic
        || !m_msg_iter_next || !m_msg_iter_recurse
        || !m_msg_iter_init_append || !m_msg_iter_append_basic
        || !m_msg_iter_open_container || !m_msg_iter_close_container
        || !m_bus_add_match || !m_bus_remove_match)
    {
        return -1;
    }

    DBusError error;
    m_error_init(&error);
    m_connection = m_bus_get(DBUS_BUS_SESSION, &error);
    if (m_error_is_set(&error) || !m_connection)
    {
        m_error_free(&error);
        return -1;
    }
    m_conn_set_exit(m_connection, 0);

    installNotifier();
    return 0;
}
void QDbus_Loader::installNotifier()
{
    int fd = -1;
    if (!m_conn_get_fd(m_connection, &fd))
    {
        return;
    }

    m_notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    m_notifier->setEnabled(false);//初始禁用,等待第一个订阅
    connect(m_notifier, &QSocketNotifier::activated, this, [this]()
    {
        dispatchPendingMessages();
    });
}
void QDbus_Loader::updateNotifierState()
{
    if (!m_notifier)
    {
        return;
    }

    bool shouldEnable = !m_subscriptions.isEmpty();
    m_notifier->setEnabled(shouldEnable);

    //如果禁用,重置空触发计数和定时器
    if (!shouldEnable)
    {
        m_emptyTriggerCount = 0;
        if (m_reenableTimer)
        {
            m_reenableTimer->stop();
            m_reenableTimer->deleteLater();
            m_reenableTimer = nullptr;
        }
    }
}
void QDbus_Loader::dispatchPendingMessages()
{
    if (!m_connection || !m_conn_read_write || !m_conn_get_is_connected)
    {
        return;
    }

    if (!m_conn_get_is_connected(m_connection))
    {
        if (m_notifier) m_notifier->setEnabled(false);
        m_emptyTriggerCount = 0;
        if (m_reenableTimer)
        {
            m_reenableTimer->stop();
            delete m_reenableTimer;
            m_reenableTimer = nullptr;
        }
        return;
    }

    if (!m_conn_read_write(m_connection, 0))
    {
        if (m_notifier)
        {
            m_notifier->setEnabled(false);
        }
        m_emptyTriggerCount = 0;
        if (m_reenableTimer)
        {
            m_reenableTimer->stop();
            delete m_reenableTimer;
            m_reenableTimer = nullptr;
        }
        return;
    }

    bool poppedAny = false;
    while (DBusMessage *msg = m_conn_pop_message(m_connection))
    {
        poppedAny = true;
        dispatchMessage(msg);
        m_msg_unref(msg);
    }

    if (poppedAny)
    {
        m_emptyTriggerCount = 0;
        if (m_reenableTimer)
        {
            m_reenableTimer->stop();
            delete m_reenableTimer;
            m_reenableTimer = nullptr;
        }
        if (m_notifier && !m_notifier->isEnabled())
        {
            m_notifier->setEnabled(true);
        }
    }
    else
    {
        m_emptyTriggerCount++;
        const int MAX_EMPTY_TRIGGERS = 10;//限流机制
        if (m_emptyTriggerCount > MAX_EMPTY_TRIGGERS)
        {
            if (m_notifier)
            {
                m_notifier->setEnabled(false);
            }

            if (!m_reenableTimer)
            {
                m_reenableTimer = new QTimer(this);
                m_reenableTimer->setSingleShot(true);
                connect(m_reenableTimer, &QTimer::timeout, this, [this]()
                {
                    if (m_notifier)
                    {
                        if (!m_subscriptions.isEmpty())
                        {
                            m_notifier->setEnabled(true);
                        }
                        else
                        {
                            m_notifier->setEnabled(false);
                        }
                    }
                    m_emptyTriggerCount = 0;
                    if (m_reenableTimer)
                    {
                        m_reenableTimer->deleteLater();
                        m_reenableTimer = nullptr;
                    }
                });
            }
            m_reenableTimer->start(100);
        }
    }
}
void QDbus_Loader::dispatchMessage(DBusMessage *msg)
{
    if (!msg)
    {
        return;
    }

    if (m_msg_get_type(msg) != DBUS_MESSAGE_TYPE_SIGNAL)
    {
        return;
    }

    QString path = QString::fromUtf8(m_msg_get_path(msg));
    QString interface = QString::fromUtf8(m_msg_get_interface(msg));
    QString member = QString::fromUtf8(m_msg_get_member(msg));

    QVariantList args = extractArgsFromMessage(msg);

    for (auto it = m_subscriptions.begin(); it != m_subscriptions.end(); ++it)
    {
        SignalSubscription *sub = it.value();
        if (sub->path == path && sub->interface == interface && sub->name == member)
        {
            if (sub->callback)
            {
                sub->callback(args);
            }
            else if (sub->receiver && sub->slot)
            {
                QMetaObject::invokeMethod(sub->receiver, sub->slot,
                                          Qt::DirectConnection,
                                          Q_ARG(QVariantList, args));
            }
        }
    }
}
QVariantList QDbus_Loader::extractArgsFromMessage(DBusMessage *msg)
{
    QVariantList result;
    if (!msg)
    {
        return result;
    }

    DBusMessageIter iter;
    if (!m_msg_iter_init(msg, &iter))
    {
        return result;
    }

    while (m_msg_iter_get_arg_type(&iter) != DBUS_TYPE_INVALID)
    {
        result.append(extractVariantFromIter(&iter));
        if (!m_msg_iter_next(&iter))
        {
            break;
        }
    }
    return result;
}
QVariant QDbus_Loader::extractVariantFromIter(DBusMessageIter *iter)
{
    int type = m_msg_iter_get_arg_type(iter);
    switch (type)
    {
    case DBUS_TYPE_BYTE:
    {
        unsigned char v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant::fromValue(v);
    }
    case DBUS_TYPE_BOOLEAN:
    {
        dbus_bool_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<bool>(v));
    }
    case DBUS_TYPE_INT16:
    {
        dbus_int16_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<int>(v));
    }
    case DBUS_TYPE_UINT16:
    {
        dbus_uint16_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<uint>(v));
    }
    case DBUS_TYPE_INT32:
    {
        dbus_int32_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<int>(v));
    }
    case DBUS_TYPE_UINT32:
    {
        dbus_uint32_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<uint>(v));
    }
    case DBUS_TYPE_INT64:
    {
        dbus_int64_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<qlonglong>(v));
    }
    case DBUS_TYPE_UINT64:
    {
        dbus_uint64_t v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(static_cast<qulonglong>(v));
    }
    case DBUS_TYPE_DOUBLE:
    {
        double v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(v);
    }
    case DBUS_TYPE_STRING:
    {
        const char *v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(QString::fromUtf8(v));
    }
    case DBUS_TYPE_OBJECT_PATH:
    {
        const char *v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(QString::fromUtf8(v));
    }
    case DBUS_TYPE_SIGNATURE:
    {
        const char *v;
        m_msg_iter_get_basic(iter, &v);
        return QVariant(QString::fromUtf8(v));
    }
    case DBUS_TYPE_ARRAY:
    {
        DBusMessageIter sub;
        m_msg_iter_recurse(iter, &sub);
        int elementType = m_msg_iter_get_arg_type(&sub);

        if (elementType == DBUS_TYPE_DICT_ENTRY)
        {
            QVariantMap map;
            while (m_msg_iter_get_arg_type(&sub) != DBUS_TYPE_INVALID)
            {
                DBusMessageIter entryIter;
                m_msg_iter_recurse(&sub, &entryIter);

                if (m_msg_iter_get_arg_type(&entryIter) == DBUS_TYPE_STRING)
                {
                    const char *key;
                    m_msg_iter_get_basic(&entryIter, &key);
                    if (m_msg_iter_next(&entryIter))
                    {
                        QVariant value = extractVariantFromIter(&entryIter);
                        map.insert(QString::fromUtf8(key), value);
                    }
                }
                m_msg_iter_next(&sub);
            }
            return map;
        }
        else
        {
            QVariantList list;
            while (m_msg_iter_get_arg_type(&sub) != DBUS_TYPE_INVALID)
            {
                list.append(extractVariantFromIter(&sub));
                m_msg_iter_next(&sub);
            }
            return list;
        }
    }
    case DBUS_TYPE_VARIANT:
    {
        DBusMessageIter sub;
        m_msg_iter_recurse(iter, &sub);
        return extractVariantFromIter(&sub);
    }
    case DBUS_TYPE_STRUCT:
    {
        QVariantList fields;
        DBusMessageIter sub;
        m_msg_iter_recurse(iter, &sub);
        while (m_msg_iter_get_arg_type(&sub) != DBUS_TYPE_INVALID)
        {
            fields.append(extractVariantFromIter(&sub));
            m_msg_iter_next(&sub);
        }
        return fields;
    }
    case DBUS_TYPE_DICT_ENTRY:
    {
        return QVariant();
    }
    default:
        return QVariant();
    }
}
bool QDbus_Loader::emitSignal(const QString &path, const QString &interface,
                              const QString &name, const QVariantList &args)
{
    if (!isLoaded())
    {
        return false;
    }
    DBusMessage *msg = m_msg_new_signal(path.toUtf8().constData(),
                                        interface.toUtf8().constData(),
                                        name.toUtf8().constData());
    if (!msg)
    {
        return false;
    }
    if (!appendArgsToMessage(msg, args))
    {
        m_msg_unref(msg);
        return false;
    }
    dbus_uint32_t serial = 0;
    bool ok = m_conn_send(m_connection, msg, &serial);
    m_msg_unref(msg);
    return ok;
}
bool QDbus_Loader::emitTargetedSignal(const QString &service, const QString &path,
                                      const QString &interface, const QString &name,
                                      const QVariantList &args)
{
    if (!isLoaded())
    {
        return false;
    }
    DBusMessage *msg = m_msg_new_signal(path.toUtf8().constData(),
                                        interface.toUtf8().constData(),
                                        name.toUtf8().constData());
    if (!msg)
    {
        return false;
    }
    // 设置目标服务
    if (!m_msg_set_destination(msg, service.toUtf8().constData()))
    {
        m_msg_unref(msg);
        return false;
    }
    if (!appendArgsToMessage(msg, args))
    {
        m_msg_unref(msg);
        return false;
    }
    dbus_uint32_t serial = 0;
    bool ok = m_conn_send(m_connection, msg, &serial);
    m_msg_unref(msg);
    return ok;
}
QVariantList QDbus_Loader::callMethod(const QString &service, const QString &path,
                                      const QString &interface, const QString &method,
                                      const QVariantList &args)
{
    if (!isLoaded())
    {
        return QVariantList();
    }
    DBusMessage *msg = m_msg_new_method_call(service.toUtf8().constData(),
                                             path.toUtf8().constData(),
                                             interface.toUtf8().constData(),
                                             method.toUtf8().constData());
    if (!msg)
    {
        return QVariantList();
    }
    if (!appendArgsToMessage(msg, args))
    {
        m_msg_unref(msg);
        return QVariantList();
    }
    DBusError error;
    m_error_init(&error);
    DBusMessage *reply = m_conn_send_with_reply(m_connection, msg, 1500, &error);
    m_msg_unref(msg);

    if (!reply)
    {
        if (m_error_is_set(&error))
        {
            m_error_free(&error);
        }
        return QVariantList();
    }
    if (m_msg_is_error(reply, DBUS_ERROR_FAILED))
    {
        m_msg_unref(reply);
        return QVariantList();
    }
    QVariantList result = extractArgsFromMessage(reply);
    m_msg_unref(reply);
    return result;
}
bool QDbus_Loader::appendArgsToMessage(DBusMessage *msg, const QVariantList &args)
{
    if (!msg)
    {
        return false;
    }

    DBusMessageIter iter;
    m_msg_iter_init_append(msg, &iter);
    for (const QVariant &arg : args)
    {
        if (!appendVariantToIter(&iter, arg))
        {
            return false;
        }
    }
    return true;
}
bool QDbus_Loader::appendVariantToIter(DBusMessageIter *iter, const QVariant &var)
{
    // 无效 QVariant → DBUS_TYPE_VARIANT<string>("")
    // 用于 dbusmenu 的 Event(id, eventId, data, timestamp),data 是 v 类型
    if (!var.isValid() || var.type() == QVariant::Invalid)
    {
        DBusMessageIter variantIter;
        if (!m_msg_iter_open_container(iter, DBUS_TYPE_VARIANT,
                                       DBUS_TYPE_STRING_AS_STRING, &variantIter))
        {
            return false;
        }
        const char *emptyStr = "";
        if (!m_msg_iter_append_basic(&variantIter, DBUS_TYPE_STRING, &emptyStr))
        {
            return false;
        }
        return m_msg_iter_close_container(iter, &variantIter);
    }

    switch (var.type())
    {
    case QVariant::Bool:
    {
        dbus_bool_t v = var.toBool() ? 1 : 0;
        return m_msg_iter_append_basic(iter, DBUS_TYPE_BOOLEAN, &v);
    }
    case QVariant::Int:
    {
        dbus_int32_t v = var.toInt();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_INT32, &v);
    }
    case QVariant::UInt:
    {
        dbus_uint32_t v = var.toUInt();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_UINT32, &v);
    }
    case QVariant::LongLong:
    {
        dbus_int64_t v = var.toLongLong();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_INT64, &v);
    }
    case QVariant::ULongLong:
    {
        dbus_uint64_t v = var.toULongLong();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_UINT64, &v);
    }
    case QVariant::Double:
    {
        double v = var.toDouble();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_DOUBLE, &v);
    }
    case QVariant::String:
    {
        QByteArray utf8 = var.toString().toUtf8();
        const char *v = utf8.constData();
        return m_msg_iter_append_basic(iter, DBUS_TYPE_STRING, &v);
    }
    case QVariant::StringList:
    {
        QStringList list = var.toStringList();
        DBusMessageIter arrayIter;
        if (!m_msg_iter_open_container(iter, DBUS_TYPE_ARRAY,
                                       DBUS_TYPE_STRING_AS_STRING, &arrayIter))
        {
            return false;
        }
        for (const QString &str : list)
        {
            QByteArray utf8 = str.toUtf8();
            const char *cstr = utf8.constData();
            if (!m_msg_iter_append_basic(&arrayIter, DBUS_TYPE_STRING, &cstr))
            {
                return false;
            }
        }
        return m_msg_iter_close_container(iter, &arrayIter);
    }
    case QVariant::List:
    {
        QVariantList list = var.toList();

        // 空列表 → av(空 variant 数组)
        // 用于 org.gtk.Actions.Activate 的第二个参数
        if (list.isEmpty())
        {
            DBusMessageIter arrayIter;
            if (!m_msg_iter_open_container(iter, DBUS_TYPE_ARRAY,
                                           DBUS_TYPE_VARIANT_AS_STRING, &arrayIter))
            {
                return false;
            }
            return m_msg_iter_close_container(iter, &arrayIter);
        }

        // 非空列表 → au(uint32 数组)
        // 用于 org.gtk.Menus.Start(groups)
        DBusMessageIter arrayIter;
        if (!m_msg_iter_open_container(iter, DBUS_TYPE_ARRAY,
                                       DBUS_TYPE_UINT32_AS_STRING, &arrayIter))
        {
            return false;
        }
        for (const QVariant &v : list)
        {
            dbus_uint32_t uv = static_cast<dbus_uint32_t>(v.toUInt());
            if (!m_msg_iter_append_basic(&arrayIter, DBUS_TYPE_UINT32, &uv))
            {
                return false;
            }
        }
        return m_msg_iter_close_container(iter, &arrayIter);
    }
    case QVariant::Map:
    {
        // 空 a{sv}
        // 用于 org.gtk.Actions.Activate 的第三个参数
        QVariantMap map = var.toMap();
        if (!map.isEmpty())
        {
            return false;
        }
        DBusMessageIter dictIter;
        const char *dictSig = DBUS_DICT_ENTRY_BEGIN_CHAR_AS_STRING
                              DBUS_TYPE_STRING_AS_STRING
                              DBUS_TYPE_VARIANT_AS_STRING
                              DBUS_DICT_ENTRY_END_CHAR_AS_STRING;
        if (!m_msg_iter_open_container(iter, DBUS_TYPE_ARRAY, dictSig, &dictIter))
        {
            return false;
        }
        return m_msg_iter_close_container(iter, &dictIter);
    }
    default:
        return false;
    }
}
bool QDbus_Loader::connectSignal(const QString &service, const QString &path,
                                 const QString &interface, const QString &name,
                                 SignalCallback callback)
{
    if (!isLoaded())
    {
        return false;
    }
    QString matchRule = QString("type='signal',interface='%1',path='%2',member='%3'")
                            .arg(interface, path, name);
    if (!service.isEmpty())
    {
        matchRule += QString(",sender='%1'").arg(service);
    }
    return addMatch(matchRule, callback, nullptr, nullptr);
}
bool QDbus_Loader::connectSignalToSlot(const QString &service, const QString &path,
                                       const QString &interface, const QString &name,
                                       QObject *receiver, const char *slot)
{
    if (!isLoaded())
    {
        return false;
    }
    QString matchRule = QString("type='signal',interface='%1',path='%2',member='%3'")
                            .arg(interface, path, name);
    if (!service.isEmpty())
    {
        matchRule += QString(",sender='%1'").arg(service);
    }
    return addMatch(matchRule, nullptr, receiver, slot);
}
bool QDbus_Loader::addMatch(const QString &matchRule, SignalCallback callback,
                            QObject *receiver, const char *slot)
{
    if (!m_connection || !m_conn_get_is_connected || !m_conn_get_is_connected(m_connection))
    {
        return false;
    }

    if (m_subscriptions.contains(matchRule))
    {
        return false;
    }

    m_bus_add_match(m_connection, matchRule.toUtf8().constData(), nullptr);

    SignalSubscription *sub = new SignalSubscription;
    sub->matchRule = matchRule;
    sub->callback = callback;
    sub->receiver = receiver;
    sub->slot = slot;

    QRegularExpression re("interface='([^']*)',path='([^']*)',member='([^']*)'");
    QRegularExpressionMatch match = re.match(matchRule);
    if (match.hasMatch())
    {
        sub->interface = match.captured(1);
        sub->path = match.captured(2);
        sub->name = match.captured(3);
    }

    m_subscriptions.insert(matchRule, sub);
    updateNotifierState();
    return true;
}
bool QDbus_Loader::disconnectSignal(const QString &service, const QString &path,
                                    const QString &interface, const QString &name)
{
    QString matchRule = QString("type='signal',interface='%1',path='%2',member='%3'")
                            .arg(interface, path, name);
    if (!service.isEmpty())
    {
        matchRule += QString(",sender='%1'").arg(service);
    }
    return removeMatch(matchRule);
}
bool QDbus_Loader::disconnectSignalFromSlot(const QString &service, const QString &path,
                                            const QString &interface, const QString &name,
                                            QObject *receiver, const char *slot)
{
    QString matchRule = QString("type='signal',interface='%1',path='%2',member='%3'")
                            .arg(interface, path, name);
    if (!service.isEmpty())
    {
        matchRule += QString(",sender='%1'").arg(service);
    }

    auto it = m_subscriptions.find(matchRule);
    if (it == m_subscriptions.end())
    {
        return false;
    }
    SignalSubscription *sub = it.value();
    if (sub->receiver == receiver && sub->slot == slot)
    {
        return removeMatch(matchRule);
    }
    return false;
}
bool QDbus_Loader::removeMatch(const QString &matchRule)
{
    auto it = m_subscriptions.find(matchRule);
    if (it == m_subscriptions.end())
    {
        return false;
    }
    DBusError error;
    m_error_init(&error);
    m_bus_remove_match(m_connection, matchRule.toUtf8().constData(), &error);
    if (m_error_is_set(&error))
    {
        m_error_free(&error);
        return false;
    }
    delete it.value();
    m_subscriptions.erase(it);
    updateNotifierState();
    return true;
}


QString QDbus_Loader::getGlobalMenuLayoutJson_for_Raw_GlobalMenu_Manager(const QString &service,
                                                                        const QString &path,
                                                                        int parentId)
{
    if (!isLoaded())
    {
        return QString();
    }

    QSet<int> visitedIds;
    QJsonObject root = buildMenuItemJson(service, path, parentId, visitedIds);
    QJsonDocument doc(root);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
}
QJsonObject QDbus_Loader::buildMenuItemJson(const QString &service, const QString &path,
                                            int menuId, QSet<int> &visitedIds)
{
    QJsonObject node;
    node["id"] = menuId;

    QVariantList args;
    args << menuId << 1 << QStringList();
    QVariantList result = callMethod(service, path, "com.canonical.dbusmenu", "GetLayout", args);
    if (result.size() < 2)
    {
        return node;
    }

    QVariantList childrenRaw = result[1].toList();

    QJsonObject properties;
    QJsonArray childrenJson;
    for (const QVariant &itemVar : childrenRaw)
    {
        QVariantList item = itemVar.toList();
        if (item.size() < 2)
        {
            continue;
        }
        int childId = item[0].toInt();
        QVariantMap props = item[1].toMap();

        if (childId == menuId)
        {
            for (auto it = props.begin(); it != props.end(); ++it)
            {
                properties[it.key()] = QJsonValue::fromVariant(it.value());
            }
            if (props.contains("children-display") && props["children-display"].toString() == "submenu")
            {
                if (!visitedIds.contains(childId))
                {
                    visitedIds.insert(childId);
                    QJsonObject childNode = buildMenuItemJson(service, path, childId, visitedIds);
                    QJsonArray childChildren = childNode["children"].toArray();
                    childrenJson = childChildren;
                }
            }
        }
        else
        {
            QJsonObject childObj;
            childObj["id"] = childId;
            QJsonObject childProps;
            for (auto it = props.begin(); it != props.end(); ++it)
            {
                childProps[it.key()] = QJsonValue::fromVariant(it.value());
            }
            childObj["properties"] = childProps;
            childObj["children"] = QJsonArray();

            bool exists = false;
            for (int i = 0; i < childrenJson.size(); ++i)
            {
                if (childrenJson[i].toObject()["id"].toInt() == childId)
                {
                    exists = true;
                    break;
                }
            }
            if (!exists)
            {
                childrenJson.append(childObj);
            }
        }
    }

    for (int i = 0; i < childrenJson.size(); ++i)
    {
        QJsonObject child = childrenJson[i].toObject();
        int childId = child["id"].toInt();
        QJsonObject childProps = child["properties"].toObject();
        if (childProps.contains("children-display") && childProps["children-display"].toString() == "submenu")
        {
            if (!visitedIds.contains(childId))
            {
                visitedIds.insert(childId);
                QJsonObject childFull = buildMenuItemJson(service, path, childId, visitedIds);
                child["children"] = childFull["children"];
                childrenJson[i] = child;
            }
        }
    }

    node["properties"] = properties;
    node["children"] = childrenJson;
    return node;
}
bool QDbus_Loader::connectLayoutUpdatedSignal_for_Raw_GlobalMenu_Manager(const QString &service,
                                                                        const QString &path,
                                                                        QObject *receiver,
                                                                        const char *slot)
{
    return connectSignalToSlot(service, path, "com.canonical.dbusmenu", "LayoutUpdated", receiver, slot);
}
bool QDbus_Loader::disconnectLayoutUpdatedSignal_for_Raw_GlobalMenu_Manager(const QString &service,
                                                                           const QString &path,
                                                                           QObject *receiver,
                                                                           const char *slot)
{
    return disconnectSignalFromSlot(service, path, "com.canonical.dbusmenu", "LayoutUpdated", receiver, slot);
}
