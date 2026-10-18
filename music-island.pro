QT += core gui widgets
CONFIG += plugin c++11 hide_symbols
TEMPLATE = lib
TARGET = Music-Island

HEADERS += \
    interfaces/easy_desktop_class.h \
    interfaces/dde-dock/v1.2.3/constants.h \
    interfaces/dde-dock/v1.2.3/pluginproxyinterface.h \
    interfaces/dde-dock/v1.2.3/pluginsiteminterface.h \
    core/tools/trans/trans_action.h \
    core/tools/trans/trans_sender.h \
    core/nostylecontrol/no_style_combobox.h \
    core/dialog/time_dialog.h \
    core/dialog/single_int_dialog.h \
    core/libraryload/global_loader.h \
    core/libraryload/multimedia_loader.h \
    core/libraryload/ffmpeg_loader.h \
    core/libraryload/pulse_loader.h \
    core/libraryload/alsa_loader.h \
    core/libraryload/qnetwork_loader.h \
    core/libraryload/qdbus_loader.h \
    core/libraryload/compile_header/ffmpeg_abi.h \
    core/libraryload/compile_header/ffmpeg_internal_types.h \
    core/libraryload/compile_header/ffmpeg_player.h \
    core/libraryload/compile_header/ffmpeg_audio_decoder.h \
    core/libraryload/compile_header/ffmpeg_video_item.h \
    utils/readable_mapped.h \
    xpointer_loader.h \
    musicplayer.h \
    musicplatform.h \
    platform_netease.h \
    informationwidget.h \
    informationpopup.h \
    media_widgetaction_button.h \
    informationlyric.h \
    informationgetmusic.h \
    musicisland_loader_dialog.h \
    showkeyplugin.h \
    interfaces/loader/alsa_loader_interface.h \
    interfaces/loader/ffmpeg_loader_interface.h \
    interfaces/loader/global_loader_interface.h \
    interfaces/loader/multimedia_loader_interface.h \
    interfaces/loader/pulse_loader_interface.h \
    interfaces/loader/qdbus_loader_interface.h \
    interfaces/loader/qnetwork_loader_interface.h

SOURCES += \
    interfaces/easy_desktop_class.cpp \
    interfaces/dde-dock/v1.2.3/pluginsiteminterface.cpp \
    core/tools/trans/trans_action.cpp \
    core/tools/trans/trans_sender.cpp \
    core/nostylecontrol/no_style_combobox.cpp \
    core/dialog/time_dialog.cpp \
    core/dialog/single_int_dialog.cpp \
    core/libraryload/global_loader.cpp \
    core/libraryload/multimedia_loader.cpp \
    core/libraryload/ffmpeg_loader.cpp \
    core/libraryload/pulse_loader.cpp \
    core/libraryload/alsa_loader.cpp \
    core/libraryload/qnetwork_loader.cpp \
    core/libraryload/qdbus_loader.cpp \
    core/libraryload/compile_header/ffmpeg_abi.cpp \
    core/libraryload/compile_header/ffmpeg_video_item.cpp \
    xpointer_loader.cpp \
    musicplayer.cpp \
    platform_netease.cpp \
    informationwidget.cpp \
    informationpopup.cpp \
    informationlyric.cpp \
    informationgetmusic.cpp \
    musicisland_loader_dialog.cpp \
    showkeyplugin.cpp

DISTFILES += music-island.json
RESOURCES += music-island.qrc

TRANSLATIONS += translations/Original.ts
TRANSLATIONS += translations/Literary_Chinese.ts
TRANSLATIONS += translations/Qute_Language.ts
