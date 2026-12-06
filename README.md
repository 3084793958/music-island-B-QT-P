# music-island-B-QT-P
music-island但是QT插件

# 注意事项
### 使用GPL3.0

## 使用方法:
将so文件复制到 

/usr/lib/dde-dock/plugins(dde-dock)(由于dde-dock高度限制，InformationWidget会显示不全) 

~/.local/lib/dde-top-panel/plugins(dde-top-panel)

### music-island将创建文件夹(~/.local/lib/music-island-c++p)，用于存放储存数据与下载音乐,会在config中放loader和翻译的数据
### music-island不会自动存储,请自行存储
## 谨慎使用删除文件，数据无价
### music-island.json仅用于使dde-dock/dde-top-panel认为兼容(不可缺少)
# 截图
![p1.png](show/p1.png)

![E_new_p2.png](show/E_new_p2.png)


## 2023/7/4更新
1.itemWidget 右键菜单增加

2.新增data2.txt储存字体、颜色数据

3.设置后像这样

4.修复itemPopupApplet播放方式UI bug

## 2023/7/9更新
修复bug

增加歌词支持|爬虫时会爬取歌词

itemPopupApplet 拓展

设置字体颜色与itemWidget原理相同

在data2.txt中储存歌词字体颜色数据

## 2023/7/11更新
### 系统更新deepin20.8->deepin20.9|QT5.15.6->QT5.15.8
1.修改lyric_main内容

2.对itemPopupApplet UI进行修改

3.针对dde-dock顶头与lyric_main的歌词显示不明显

4.针对插件的使用与禁用

## 2023/7/12更新
修复爬虫bug&修改QListView与修改QPushButton外观
## 2023/7/13更新
在InformationLyric中添加 时长/总时长

对itemPopupApplet UI进行修改

首先声明，这不是由music-island引起的

针对dde-dock作出如下修改

修改为：在右键时无法触发InformationWidget中的按钮

## 2023/8/12更新
1.修改判断方式，下载不再出现VIP音乐

2.增加试听功能
#### 在按下下载、输入字符后，显示界面

{

1.滑动条类似itemPopupApplet的滑动条

2.播放:try_to_listen.play();

3.暂停:try_to_listen.pause();

4.选中:下载音乐与歌词，成功后提示"pass"

5.取消:啥也没做

6.上:上一页(放心，不可能出现-1页)

7.下:下一页(若空，显示页码(多数情况是响应问题，等一等))

}
## 2023/8/27更新
1.对informationgetmusic增加仅下载音乐功能

2.对itemPopupApplet增加配置歌词功能

3.增加等待执行,不储存

4.增加QTimer进行更新歌词,间隔10s,不会储存

5.将播放速度进行更改


{

原:qreal(int/100)

改:qreal(float/100)

}


6.修复下载后停止播放变成播放的bug

## 2025/6/2更新
### 修复无法爬去id过长的歌曲的bug

我本以为int就够用了,没想到网易云单曲能超21亿

表现:无法爬取id大于2147483647的歌曲(例如2699124989)

解决过程:

我使用QJsonObject来储存歌曲信息

//本来想用toLong()来解决的,但不知道为什么,QT没有这个函数

对于超出int最大值(2147483647)的value,QJsonObject会以double储存

但double是双位浮点型,不适合以后的运算,故将其转为long储存

使用static_cast<long>()强制转换
## 2025/8/6更新
### 修复部分歌曲无法获取歌词的问题

歌词url由"http://music.163.com/api/song/lyric?id="改为"http://music.163.com/api/song/media?id="

新url结构与旧url结构不同

//旧url为{lrc{lyric{}}},新url为{lyric{}}

## 2026/1/18
### 引出dbus
QDBusMessage dbus_signal1 = QDBusMessage::createSignal("/music/island","music.island","lyric1");

QDBusMessage dbus_signal2 = QDBusMessage::createSignal("/music/island","music.island","lyric2");

## 2026/10/18 重构更新

### 架构与加载器升级
*   **全动态加载 (Loader)**：移除了对 `QtMultimedia`、`QtNetwork`、`QtDBus`、`libX11` 的硬链接依赖，全面接入 `Easy_Desktop` 提供的 `Multimedia_Loader` / `QNetwork_Loader` / `Dbus_Loader`。
*   **接口兼容**：完全适配 `Easy_Desktop` 新版 `PluginsItemInterface`，支持 `init_V_0_0_3` 动态获取宿主 Loader。若在 `dde-dock` 或 `dde-top-panel` 下运行，则自动降级使用插件内置的 Loader。
*   **动态库路径配置**：新增 UI 设置，可通过配置文件 `~/.config/music-island/loader.ini` 自定义各底层库的加载路径（修复了 XPointer 无法自定义路径的问题）。
*   **核心播放器**：用 `MusicPlayer` 封装替代了 `QMediaPlayer`，彻底改用 FFmpeg 解码，支持无损音频。
*   **全局鼠标监听**：废弃了易崩溃的 XRecord，改用 `XQueryPointer` 轮询获取全局点击。
*   **翻译模块**：接入 Easy_Desktop 的 `Trans_Sender` 体系，支持通过宿主的动态翻译模块加载 `.qm` 文件实时刷新 UI。

### UI 与布局大修
*   **彻底移除绝对定位**：全面改用 `QHBoxLayout` 和 `QVBoxLayout`，解决了所有文字挤压、重叠、越界的问题。
*   **尺寸固定**：Popup 和试听界面尺寸统一固定为 `675 x 350`，左侧进度条面板固定为 `260 x 240`。
*   **进度条重构**：摒弃了基于全局鼠标按下的 `QS_music_long_move` 机制，改用原生 `sliderPressed` / `sliderReleased` 信号。修复了拖动进度条松手后会跳回原处的 bug。
*   **新增音调（Pitch）控制**：新增音调滑块，支持变调，并持久化保存。
*   **按钮美化**：音量、进度条、速度、音调的文本标签重新设计为 `Media_WidgetAction_Button`，支持悬停变色、点击弹窗（`Time_Dialog` / `Single_Int_Dialog`）精确输入数值。
*   **默认配色**：将默认文字颜色调整为黑色，将默认歌词背景调整为半透明，修复了设置颜色后重启失效的问题。


## 更新日志2026-12-06

### 搜索联想弹窗
- 入口：Popup 菜单「下载」按钮的关键词输入框，由 `QInputDialog::getText` 换成独立的 `Search_Suggest_Dialog`。
- 弹窗为非模态，定位在按钮正下方，不阻塞主界面。
- 停止输入 **5 秒**后自动请求联想，最多展示 **10** 条；候选经无样式下拉框弹出，选中或回车即回填关键词并触发搜索。
- **8px** 圆角：窗口透明（`WA_TranslucentBackground`）+ `paintEvent` 自绘圆角底，底色取 `QPalette::Window`，跟随主题。
- 新增 `search_suggest_dialog.h`、`search_suggest_dialog.cpp`；`no_style_combobox.h` 的 `showPopup()` 由 `protected` 提升为 `public`。

### 下载进度对话框
- 下载由 `system("wget …")` 改为 `QProcess` 托管，新增 `Download_Progress_Dialog`（非模态）。
- 窗口内显示**已用时间**（1 秒刷新，格式 `HH:MM:SS`），并提供「取消下载」按钮。
- 取消：结束进程、等待 3 秒、删除半成品文件并发出失败信号；直接关窗走同一路径。
- 完成校验：进程正常退出、退出码 0，且文件存在、大小 ≥ **10240** 字节。
- 新增 `download_progress_dialog.h`、`download_progress_dialog.cpp`。

### 打开文件所在位置
- 列表右键菜单新增「打开文件所在位置」，主菜单新增「打开文件所在位置设置」。
- 默认命令 `dde-file-manager --show-item %F`，`%F` 为文件路径占位符；命令不含 `%F` 时路径追加到末尾。
- 路径先做 bash 单引号转义，再经 `/bin/bash -c` 以 detached 方式执行。
- 命令可配置，存于 `~/.config/music-island/loader.ini` 的 `[file_manager] open_location_command`，留空回退默认值。

### 翻译文件设置
- 主菜单新增「翻译文件设置」，新增 `Trans_Settings_Dialog`（模态）。
- 可列举内置 `.qm`、加载外部 `.qm`；应用时先卸载旧翻译再 `installTranslator`，随后触发全局文本刷新。
- 自定义路径存于 `loader.ini` 的 `[trans] custom_qm`。
- Easy_Desktop 托管环境下改为弹提示，引导至宿主的翻译设置。

## 优化与重构

### 歌词模块重构
- 容器：两个平行 `QList`（`lyric_text` / `lyric_time`）合并为单个 `QVector<QPair<qint64, QString>>`。
- 解析：补回原先被丢弃的**毫秒**（`.34` → `340ms`），整文件解析后按时间戳升序排序。
- 定时器：歌词定时器由 **100ms** 调整为 **50ms**，且仅在「已加载 + 歌词非空 + 正在播放」时运行。
- 定位：行号改为二分查找，随播放位置**双向**增减（修复原先只增不减造成的歌词超前）。
- 装载：歌词只在切歌 / 初次装载时解析一次，位置回调不再重复读盘。

## 问题修复

### 播放中「读取」后播放器失效
- 现象：播放中点「读取」，按钮仍显示播放却无声，只有切歌才恢复。
- 原因：`load()` 只做停止与卸载媒体，未重新装载，读取后播放器处于「无媒体」状态。
- 修复：读取后重新装载当前曲目并强制置为**停止态**，再按播放即正常发声。

### 读取后歌词空白
- 现象：读取完成后歌词区空白，切歌后才显示。
- 原因：歌词标签仅由歌词定时器刷新，而定时器只在播放中运行；读取后停在停止态，界面停留在清空后的状态。
- 修复：抽出 `refreshLyricDisplay()`，在定时器不运行的停止 / 暂停态、以及读档定位后各刷新一次。

### 试听暂停后继续播放回到开头
- 现象：试听暂停后再点播放，曲目从头开始。
- 原因：「播放」按钮每次都重新装载媒体，播放位置被归零。
- 修复：同一首且已装载时直接续播，不再 `setMedia`；已播完则先归零再播；换曲、换列表自动重置行号状态。

### 网易云试听与下载被拦截
- 现象：试听 / 下载时常失败，需先用浏览器访问一次才暂时可用。
- 原因：试听由 FFmpeg 后端打开音频直链、下载由 `wget` 拉取，均为裸请求，缺少 `Referer` 与浏览器 `User-Agent`，触发防盗链。
- 修复：两处统一补上 `Referer: https://music.163.com/` 与浏览器 `User-Agent`；试听在 `avformat_open_input` 的打开字典加 `headers`，下载为 wget 追加对应参数。

