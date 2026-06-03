# ChatWidget 聊天界面详细分析文档

## 一、文件概述

| 文件 | 路径 | 行数 |
|------|------|------|
| chatwidget.h | `NetDiskIM/NetDisk/chatwidget.h` | 164 行 |
| chatwidget.cpp | `NetDiskIM/NetDisk/chatwidget.cpp` | 726 行 |

聊天界面基于 **Qt Widgets** 框架，采用纯代码手写 UI（不使用 `.ui` 文件），通过自定义自绘控件实现了类微信风格的即时通讯聊天界面。

---

## 二、引入的 Qt 头文件及用途

| 头文件 | 用途 |
|--------|------|
| `<QWidget>` | 基础窗口控件基类 |
| `<QListWidget>` / `<QListWidgetItem>` | 好友列表控件及列表项 |
| `<QTextEdit>` | 多行文本输入框 |
| `<QPushButton>` | 按钮控件 |
| `<QVBoxLayout>` / `<QHBoxLayout>` | 垂直/水平布局管理器 |
| `<QLabel>` | 文本/图片标签 |
| `<QList>` / `<QMap>` | Qt 容器类 (列表/映射) |
| `<QInputDialog>` | 输入对话框（添加好友时弹出） |
| `<QMessageBox>` | 消息提示框 |
| `<QScrollBar>` | 滚动条控制 |
| `<QDateTime>` | 时间日期处理 |
| `<QSplitter>` | 可拖拽分割面板 |
| `<QLineEdit>` | 单行文本输入框（搜索框） |
| `<QPaintEvent>` / `<QPainter>` / `<QPainterPath>` | 自绘事件与绘制工具 |
| `<QPixmap>` | 图片资源 |
| `<QScrollArea>` | 滚动区域容器 |
| `<QResizeEvent>` | 尺寸调整事件 |
| `<QTimer>` | 定时器（延迟滚动用） |

---

## 三、数据结构定义

### 3.1 `FriendInfo` — 好友信息结构体

```cpp
struct FriendInfo {
    int id;         // 好友唯一ID
    QString name;   // 好友显示名称
    bool online;    // 是否在线 (true=在线/绿色圆点, false=离线/灰色圆点)
};
```

**使用场景：**
- `m_mapFriendInfo` 中存储所有好友信息
- `setFriendList()` 接收服务端下发的好友列表
- `addFriendToList()` 逐个添加到界面

### 3.2 `ChatMessage` — 聊天消息结构体

```cpp
struct ChatMessage {
    int fromId;         // 发送者ID (自己发的=m_userId, 对方发的=对方ID)
    QString fromName;   // 发送者名称 (自己="我", 对方=好友名称)
    QString content;    // 消息正文内容
    QString time;       // 消息时间戳字符串, 格式: "yyyy-MM-dd hh:mm:ss"
    bool isMine;        // 是否是我自己发的消息 (true=靠右绿色气泡, false=靠左白色气泡)
};
```

**使用场景：**
- 每条消息都封装为此结构体
- 存储在 `m_mapChatHistory[friendId]` 的 `QList` 中
- 传递给 `MessageRow` 用于渲染
- 通过 `recvChatMsg()` 接收服务端消息时构造
- 通过 `on_pb_send_clicked()` 发送消息时构造

---

## 四、自定义 UI 控件详解

### 4.1 `AvatarLabel` — 圆形头像控件

**继承关系：** `QWidget`  
**固定尺寸：** 36 × 36 像素  
**设计目的：** 替代传统方形头像，实现圆形裁剪效果

#### 4.1.1 成员变量

| 变量 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `m_pixmap` | `QPixmap` | 空 | 存储头像图片，如果为空则使用纯色模式 |
| `m_color` | `QColor` | `(100, 160, 220)` | 纯色背景颜色（浅蓝色） |
| `m_initial` | `QString` | 空 | 头像上显示的文字，通常是名字首字符（如 "张"） |
| `m_useColor` | `bool` | `true` | 标志位：`true`=使用纯色圆，`false`=使用图片 |

#### 4.1.2 成员函数详解

| 函数 | 参数 | 功能说明 |
|------|------|----------|
| `AvatarLabel(parent)` | `QWidget* parent` | 构造函数，调用 `setFixedSize(36, 36)` 固定头像大小为 36×36 |
| `setAvatar(pixmap)` | `const QPixmap&` | 设置图片头像，同时设置 `m_useColor = false`，切换到图片模式并刷新 |
| `setColor(color)` | `const QColor&` | 设置纯色背景颜色，同时设置 `m_useColor = true`，切换到纯色模式并刷新 |
| `setInitial(text)` | `const QString&` | 设置头像上显示的文字（首字符），调用 `update()` 触发重绘 |
| `paintEvent(event)` | `QPaintEvent*` | **核心绘制函数**，见下方详细说明 |
| `sizeHint()` | — | 返回固定建议尺寸 `QSize(36, 36)` |

#### 4.1.3 `paintEvent()` 绘制流程

```
1. 创建 QPainter，开启抗锯齿 (Antialiasing)
2. 取 width/height 中较小值作为直径 side
3. 计算居中绘制的矩形区域 QRect
4. 分支判断：
   ┌── 如果有图片 (!m_pixmap.isNull() && !m_useColor)
   │    ├─ 创建 QPainterPath，添加椭圆路径 addEllipse(rect)
   │    ├─ 设置裁剪路径 setClipPath(path)   ← 裁剪为圆形
   │    └─ 绘制图片 drawPixmap(rect, m_pixmap)
   │
   └── 否则（纯色模式）
        ├─ 设置画刷为 m_color，无边框
        ├─ 绘制实心圆 drawEllipse(rect)
        ├─ 如果有文字 (!m_initial.isEmpty())
        │   ├─ 设置画笔为白色 (Qt::white)
        │   ├─ 设置字体：14pt、粗体
        │   └─ 在圆内居中绘制文字 drawText(rect, AlignCenter, m_initial)
        └─ 结束
```

**关键技术点：**
- 使用 `QPainterPath::addEllipse()` + `setClipPath()` 实现圆形裁剪，这是 Qt 中圆形头像的标准做法
- 支持两种模式切换：图片模式 / 纯色+文字模式
- 每次属性变更都调用 `update()` 立即触发重绘

---

### 4.2 `BubbleWidget` — 消息气泡控件

**继承关系：** `QWidget`  
**最小宽度：** 60px  
**最大宽度：** 400px  
**设计目的：** 自绘聊天消息气泡，支持左/右两种朝向，带尖角指示

#### 4.2.1 枚举定义

```cpp
enum BubbleSide { Left, Right };
```

| 枚举值 | 含义 | 样式 |
|--------|------|------|
| `Left` | 对方消息 | 白色气泡 + 灰色边框 + 左上角三角形尖角 → |
| `Right` | 自己的消息 | 绿色气泡 + 右上角三角形尖角 → |

#### 4.2.2 成员变量

| 变量 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `m_text` | `QString` | 构造函数传入 | 气泡内显示的文本内容 |
| `m_side` | `BubbleSide` | 构造函数传入 | 气泡朝向（左/右） |
| `m_padding` | `int` | `12` | 文本与气泡边缘的内边距（像素） |

#### 4.2.3 成员函数详解

| 函数 | 参数 | 功能说明 |
|------|------|----------|
| `BubbleWidget(text, side, parent)` | `QString`, `BubbleSide`, `QWidget*` | 构造函数，保存文本和朝向，调用 `setMinimumWidth(60)` 和 `setMaximumWidth(400)` |
| `sizeHint()` | — | 返回推荐大小：`(min(文本宽度+padding×2, 400), 文本高度+padding×2)` |
| `setText(text)` | `const QString&` | 更新气泡文本，调用 `update()` 重绘和 `updateGeometry()` 通知布局重新计算 |
| `calcTextSize()` | — | 使用 `QFontMetrics` 计算文本在 400-12×2=376px 宽度内自动换行后的实际尺寸 |
| `paintEvent(event)` | `QPaintEvent*` | **核心绘制函数**，见下方详细说明 |
| `resizeEvent(event)` | `QResizeEvent*` | 重写尺寸变更事件，调用父类默认实现 |

#### 4.2.4 `paintEvent()` 绘制流程

```
1. 创建 QPainter，开启抗锯齿
2. 获取控件矩形区域 bubbleRect = rect()

3. 根据 m_side 分支绘制气泡背景：

   ┌── Right（自己的消息，绿色气泡）
   │    ├─ 画刷颜色：#07C160 (微信绿)
   │    ├─ 无边框 (Qt::NoPen)
   │    ├─ 绘制圆角矩形：bubbleRect.adjusted(0,0,-6,0)，圆角半径 8px
   │    │   （右侧缩进 6px，为尖角留空间）
   │    └─ 绘制右上角三角形尖角：
   │        QPolygon: (right-6,top+10) → (right,top+5) → (right-6,top+16)
   │
   └── Left（对方的消息，白色气泡）
        ├─ 画刷颜色：#FFFFFF (白色)
        ├─ 边框：1px #E0E0E0 灰色
        ├─ 绘制圆角矩形：bubbleRect.adjusted(6,0,0,0)，圆角半径 8px
        │   （左侧缩进 6px，为尖角留空间）
        └─ 绘制左上角三角形尖角：
            QPolygon: (left+6,top+10) → (left,top+5) → (left+6,top+16)

4. 绘制文字：

   ┌── Right：白色文字 (Qt::white)，左对齐 + 垂直居中
   └── Left：深灰色文字 (#333333)，左对齐 + 垂直居中

   文字区域偏移：
   - Right: textX = m_padding (12px)
   - Left:  textX = m_padding + 6 (18px，避开尖角区域)
   文字可用宽度：bubbleRect.width() - padding×2 - 6
```

**关键技术点：**
- 尖角是通过 `QPolygon` + `drawPolygon()` 绘制的三角形，与圆角矩形无缝衔接
- `adjusted(0,0,-6,0)` 和 `adjusted(6,0,0,0)` 让矩形主体偏移 6px，给尖角留出绘制空间
- 因尖角偏移，文字区域的起始位置也要相应调整
- 使用 `Qt::TextWordWrap` 支持文本自动换行

---

### 4.3 `MessageRow` — 单条消息行控件

**继承关系：** `QWidget`  
**设计目的：** 将头像、气泡、时间组合成一条完整的聊天消息行

#### 4.3.1 成员变量

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_bubble` | `BubbleWidget*` | 保存气泡控件的指针（当前未对外使用，预留扩展） |

#### 4.3.2 构造函数详解

```cpp
MessageRow(bool isMine, const QString &text, const QString &time,
           const QColor &avatarColor, const QString &avatarInitial,
           QWidget *parent)
```

**参数说明：**

| 参数 | 说明 |
|------|------|
| `isMine` | 是否是自己发的消息，决定气泡朝向和整体对齐方向 |
| `text` | 消息文本内容 |
| `time` | 消息时间字符串 |
| `avatarColor` | 头像背景颜色 |
| `avatarInitial` | 头像显示文字（名字首字符） |

#### 4.3.3 布局结构

```
整体布局: QVBoxLayout (colLayout)
├── QHBoxLayout (rowLayout) — 头像 + 气泡
│   ├── AvatarLabel (头像, 36×36)
│   ├── BubbleWidget (消息气泡)
│   └── QSpacerItem (stretch, 弹性空间)
└── QHBoxLayout (timeRow) — 时间标签
    ├── QLabel (时间, 灰色 #BBBBBB, 10px)
    └── QSpacerItem (stretch)
```

#### 4.3.4 自己消息 vs 对方消息 的布局差异

**自己的消息 (isMine = true)：**
```
┌──────────────────────────────────────────────┐
│                      [气泡 #07C160 绿色] [头像]│  ← rowLayout
│                             12:30            │  ← timeRow (右对齐)
└──────────────────────────────────────────────┘
```
- rowLayout：`addStretch()` → `addWidget(bubble)` → `addWidget(avatar)`
- timeRow：右边距 60px，`addStretch()` → `addWidget(lb_time)`

**对方的消息 (isMine = false)：**
```
┌──────────────────────────────────────────────┐
│ [头像] [气泡 #FFFFFF 白色]                    │  ← rowLayout
│ 12:30                                        │  ← timeRow (左对齐)
└──────────────────────────────────────────────┘
```
- rowLayout：`addWidget(avatar)` → `addWidget(bubble)` → `addStretch()`
- timeRow：左边距 52px，`addWidget(lb_time)` → `addStretch()`

**边距设计解析：**
- 自己的时间右边距 60px = 头像宽度36 + 气泡间距8 ≈ 对齐到气泡右边缘
- 对方的时间左边距 52px = 头像宽度36 + 气泡间距8 + 8 ≈ 对齐到气泡左边缘

---

## 五、`ChatWidget` 主类详解

**继承关系：** `QWidget`  
**文件行数：** `.h` 164行 / `.cpp` 726行  
**设计目的：** 聊天界面的主容器，管理好友列表和聊天区域的完整交互逻辑

### 5.1 信号 (Signals) — 对外通信接口

| 信号 | 参数 | 触发时机 | 接收方 |
|------|------|----------|--------|
| `SIG_sendChatMsg` | `int toid, QString content` | 点击发送按钮后 | 网络通信层，发送消息到服务器 |
| `SIG_getFriendList` | 无 | （已定义但当前未 connect） | 网络层，请求好友列表 |
| `SIG_searchUser` | `QString keyword` | 点击"+"按钮，输入搜索词后 | 网络层，按用户名搜索 |
| `SIG_addFriend` | `int friendid` | （已定义但当前未 connect） | 网络层，发送添加好友请求 |
| `SIG_getOfflineMsg` | 无 | （已定义但当前未 connect） | 网络层，请求离线消息 |

### 5.2 公共方法 — 外部调用接口

#### `setUserId(int id)`
- **功能：** 设置当前登录用户的 ID
- **调用时机：** 登录成功后，外部将用户 ID 传入
- **内部操作：** `m_userId = id`

#### `setFriendList(const QList<FriendInfo>& friends)`
- **功能：** 清空并重建整个好友列表
- **调用时机：** 首次获取好友列表 或 好友列表全量更新
- **内部操作：**
  1. `m_friendList->clear()` — 清空列表 UI
  2. `m_mapFriendInfo.clear()` — 清空好友数据
  3. 遍历传入的列表，调用 `addFriendToList(f)` 逐个添加

#### `addFriendToList(const FriendInfo& info)`
- **功能：** 将一个好友添加到左侧列表中
- **调用时机：** `setFriendList()` 中逐个调用，或单次新增好友时调用
- **内部操作（详细步骤）：**
  1. 将好友信息存入 `m_mapFriendInfo[info.id]`
  2. 检查 `m_mapAvatarColor`，如果该好友还没有头像颜色，调用 `generateColor(info.id)` 生成一个
  3. 创建一个自定义 `QWidget` 作为列表项，高度 64px，内部结构：

```
┌──────────────────────────────────────────────┐
│ [圆形头像 36×36]  [好友名称 14px粗体] [●在线] │
│                   [最后消息预览 12px灰色]      │
└──────────────────────────────────────────────┘
```

  4. 在线状态圆点：`#07C160`（绿色在线）/ `#666666`（灰色离线），8×8 圆形
  5. 消息预览标签设置 `property("friendId", info.id)` 用于后续更新时查找
  6. 创建 `QListWidgetItem`，通过 `setData(Qt::UserRole, info.id)` 绑定好友 ID
  7. 通过 `setItemWidget(item, itemWidget)` 将自定义 Widget 嵌入列表项

#### `recvChatMsg(int fromid, const QString& fromName, const QString& content, const QString& time)`
- **功能：** 接收一条来自服务端的实时消息
- **调用时机：** 网络层收到服务端推送的消息时
- **内部操作：**
  1. 构造 `ChatMessage`，`isMine = false`
  2. 调用 `appendMessage()` 存入聊天记录
  3. 调用 `updateFriendItem()` 更新左侧好友列表的消息预览
  4. **如果当前正在与该好友聊天**（`m_currentChatFriendId == fromid`）：
     - 调用 `addMessageRow(msg)` 立即在界面上显示
     - 调用 `scrollToBottom()` 自动滚到底部

#### `recvOfflineMessages(const QList<ChatMessage>& messages)`
- **功能：** 接收离线消息列表
- **调用时机：** 登录后服务端下发未读消息
- **去重逻辑：** 遍历每条离线消息，检查 `m_mapChatHistory` 中是否已存在相同的 `(fromId, time, content)` 组合，避免重复添加
- 处理完成后，如果当前正在查看聊天，刷新显示

#### `setAllChatHistory(const QMap<int, QList<ChatMessage>>& history)`
- **功能：** 加载完整的聊天历史记录
- **调用时机：** 从服务端或本地数据库加载历史记录时
- **内部操作：**
  1. 直接替换 `m_mapChatHistory`
  2. 遍历所有好友的聊天记录，取最后一条更新左侧预览
  3. 如果当前正在聊天，刷新聊天显示

### 5.3 私有槽函数

#### `on_pb_addFriend_clicked()`
- **触发：** 点击左侧面板的 "+" 按钮
- **流程：**
  1. 弹出 `QInputDialog::getText()` 对话框，标题"添加好友"，提示"输入用户名搜索:"
  2. 用户输入非空时，发出 `SIG_searchUser(keyword)` 信号
  3. 用户取消或输入为空时，不做任何操作

#### `on_pb_send_clicked()`
- **触发：** 点击"发送"按钮
- **流程：**
  1. 检查是否选中好友（`m_currentChatFriendId < 0`），未选则弹出提示"请先选择好友"
  2. 获取输入框文本 `m_te_input->toPlainText().trimmed()`
  3. 文本为空则直接返回
  4. 构造 `ChatMessage`：`fromId=m_userId`, `fromName="我"`, `time=当前时间`, `isMine=true`
  5. 调用 `appendMessage()` 存入聊天记录
  6. 调用 `addMessageRow()` 在界面显示
  7. 调用 `scrollToBottom()` 滚到底部
  8. 调用 `updateFriendItem()` 更新好友列表预览
  9. 发出 `SIG_sendChatMsg(m_currentChatFriendId, content)` 通知网络层发送
  10. 调用 `m_te_input->clear()` 清空输入框

#### `on_friendList_itemClicked(QListWidgetItem* item)`
- **触发：** 点击好友列表中的某一项
- **流程：**
  1. 通过 `item->data(Qt::UserRole).toInt()` 获取好友 ID
  2. 从 `m_mapFriendInfo` 中查找好友名称
  3. 调用 `switchToChat(friendid, friendName)` 切换聊天界面

#### `on_friendList_itemDoubleClicked(QListWidgetItem* item)`
- **触发：** 双击好友列表项
- **当前实现：** `Q_UNUSED(item)` — 空实现，预留扩展（如打开独立聊天窗口等）

### 5.4 私有辅助方法

#### `switchToChat(int friendid, const QString& friendName)`
- **功能：** 从占位页面切换到指定好友的聊天界面
- **操作步骤：**
  1. 设置 `m_currentChatFriendId = friendid`
  2. 隐藏 `m_placeholder`，显示 `m_rightPanel`
  3. 设置标题栏：`m_lb_chatTitle` 显示好友名
  4. 设置在线状态：
     - 在线：`m_lb_chatStatus` 文字"在线"，颜色 `#07C160`
     - 离线：`m_lb_chatStatus` 文字"离线"，颜色 `#999999`
  5. 调用 `displayChatHistory(friendid)` 加载聊天记录

#### `displayChatHistory(int friendid)`
- **功能：** 清空当前消息显示区，重新加载指定好友的所有历史消息
- **操作步骤：**
  1. 遍历 `m_msgLayout`，删除所有 widget 和子 layout（保留底部 stretch）
  2. 重新添加 `m_msgLayout->addStretch()`（底部弹簧）
  3. 如果 `m_mapChatHistory` 中有该好友的记录，遍历每条消息调用 `addMessageRow()`
  4. 调用 `scrollToBottom()` 滚到底部

#### `addMessageRow(const ChatMessage& msg)`
- **功能：** 创建一条 `MessageRow` 并插入到消息列表中
- **操作步骤：**
  1. 确定头像颜色和文字：
     - 自己的消息：颜色 `#576B95`（微信蓝），文字"我"
     - 对方的消息：颜色从 `m_mapAvatarColor` 取（基于好友 ID 生成），文字为 `fromName` 首字符
  2. `new MessageRow(msg.isMine, msg.content, msg.time, avatarColor, avatarInitial, m_scrollContent)`
  3. 在 stretch 之前插入：`m_msgLayout->insertWidget(stretchIndex, row)`（stretch 始终是最后一项）

#### `appendMessage(int friendid, const ChatMessage& msg)`
- **功能：** 将消息追加到聊天记录数据结构中
- **实现：** `m_mapChatHistory[friendid].push_back(msg)` — 直接追加到 QList 末尾

#### `updateFriendItem(int friendid, const QString& lastMsg)`
- **功能：** 更新左侧好友列表中某个好友的消息预览文字
- **查找逻辑：**
  1. 遍历 `m_friendList` 的所有项
  2. 匹配 `item->data(Qt::UserRole) == friendid`
  3. 找到后，在该项的 `itemWidget` 中通过 `findChildren<QLabel*>()` 查找 `property("friendId")` 匹配的 QLabel
  4. 截取消息前 20 字符（超过加 "..."），更新预览文字

#### `scrollToBottom()`
- **功能：** 将聊天记录滚动到最底部
- **实现细节：**
  - 使用 `QTimer::singleShot(50ms, ...)` 延迟执行
  - 延迟原因：让 Qt 先完成布局计算（`MessageRow` 的 `sizeHint` 等），否则 `maximum()` 可能不准确
  - 滚动到 `verticalScrollBar()->maximum()`（滚动条最大值 = 最底部）

#### `generateColor(int id)`
- **功能：** 根据好友 ID 生成一个独特的头像颜色
- **算法：** `hue = (id * 37 + 60) % 360`，饱和度 160，亮度 200
- **背景：** 使用 HSV 色彩空间，通过改变色相 (hue) 来保证不同好友颜色不同且视觉区分度高
- **为什么用 `*37+60`？** `37` 是与 360 互质的数（黄金角近似值），确保相邻 ID 的颜色分布均匀、不集中

#### `getLastMessage(int friendid)`
- **功能：** 获取与某好友的最后一条消息内容
- **返回值：** 有记录返回 `content`，无记录返回 `"暂无消息"`

### 5.5 成员变量汇总

#### 身份标识

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_userId` | `int` | 当前登录用户 ID |
| `m_currentChatFriendId` | `int` | 当前正在聊天的好友 ID，`-1` 表示未选中任何好友 |

#### 左侧面板（好友列表区）

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_leftPanel` | `QWidget*` | 左侧面板容器，固定宽度 **260px**，白色背景 |
| `m_le_search` | `QLineEdit*` | 搜索框，圆角 17px，placeholder "搜索好友..." |
| `m_friendList` | `QListWidget*` | 好友列表，自定义滚动条样式（4px 宽灰色） |
| `m_pb_addFriend` | `QPushButton*` | "**+**" 按钮，34×34 圆形，触发添加好友 |

#### 右侧面板（聊天区）

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_rightPanel` | `QWidget*` | 右侧聊天面板容器，`#F5F5F5` 背景 |
| `m_lb_chatTitle` | `QLabel*` | 聊天标题，15px 粗体，显示好友名称 |
| `m_lb_chatStatus` | `QLabel*` | 在线状态标签，12px（绿色"在线" / 灰色"离线"） |
| `m_scrollArea` | `QScrollArea*` | 聊天记录滚动区域 |
| `m_scrollContent` | `QWidget*` | 滚动区域内容容器 |
| `m_msgLayout` | `QVBoxLayout*` | 消息列表布局，每个子项是一条 `MessageRow` |
| `m_te_input` | `QTextEdit*` | 消息输入框，固定高度 50px |
| `m_pb_send` | `QPushButton*` | "发送" 按钮，80×32，微信绿色 `#07C160` |
| `m_pb_sendFile` | `QPushButton*` | "..." 按钮，28×28，预留文件发送功能 |

#### 占位页面

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_placeholder` | `QWidget*` | 未选好友时的占位页面，居中显示大"..." + "选择好友开始聊天" |

#### 数据存储

| 变量 | 类型 | 说明 |
|------|------|------|
| `m_mapFriendInfo` | `QMap<int, FriendInfo>` | 好友 ID → 好友信息的映射 |
| `m_mapChatHistory` | `QMap<int, QList<ChatMessage>>` | 好友 ID → 消息列表的映射 |
| `m_mapAvatarColor` | `QMap<int, QColor>` | 好友 ID → 头像颜色的映射 |

---

## 六、`setupUI()` 界面构建详解

`setupUI()` 是 ChatWidget 构造函数中调用的核心方法，负责创建并组装整个界面的所有控件。以下是逐步拆解：

### 6.1 整体布局容器

```cpp
QHBoxLayout* mainLayout = new QHBoxLayout(this);
// spacing = 0, margins = (0,0,0,0) — 无边距、无间距，完全填满
```

### 6.2 左侧面板构建 (260px 固定宽)

```
m_leftPanel (260px, #FFFFFF 背景)
├── searchPanel (56px, #F7F7F7)
│   ├── m_le_search (QLineEdit, 34px高, 圆角17px)
│   └── m_pb_addFriend (QPushButton "＋", 34×34, 圆形)
└── m_friendList (QListWidget, 自定义滚动条)
```

**搜索框样式：** 白色背景、`#E0E0E0` 边框、圆角 17px、placeholder 灰色  
**"+"按钮样式：** 白色背景、圆形、hover 时变浅灰 `#F0F0F0`

**好友列表样式细节：**
- 项目内边距：`10px 12px`
- 项目间分隔：`1px solid #F0F0F0`
- hover 背景：`#F5F5F5`
- 选中背景：`#E8E8E8`
- 垂直滚动条：宽 4px，滑块灰色 `#CCCCCC` 圆角 2px

### 6.3 右侧面板构建

#### 标题栏 (56px)

```
titleBar (56px, #F0F0F0, 底边 1px #E0E0E0)
├── m_lb_chatTitle (15px 粗体 #333333)
├── m_lb_chatStatus (12px #999999)
└── stretch (弹性空间)
```

#### 聊天记录区

```
m_scrollArea (QScrollArea, stretch=1, 占满剩余空间)
└── m_scrollContent (#F5F5F5)
    └── m_msgLayout (QVBoxLayout, spacing=0, 上下边距10px)
        ├── MessageRow 1
        ├── MessageRow 2
        ├── ...
        └── stretch (底部弹簧 ← 始终保持为最后一项)
```

**滚动条样式：** 背景 `#F5F5F5`，宽 4px，滑块 `#CCCCCC` 圆角 2px  
**底部 stretch 的作用：** 当消息不足一屏时，弹簧将消息推到顶部；当消息超过一屏时，弹簧被压缩到最小，消息自然从顶部排列

#### 分割线

```cpp
QFrame* separator; // 1px 高, #E0E0E0, 分隔聊天记录和输入区
```

#### 输入区域 (140px)

```
inputPanel (140px, #FFFFFF 背景)
├── toolBar (28px)
│   ├── m_pb_sendFile (QPushButton "…", 28×28, 文件发送按钮)
│   └── stretch
├── m_te_input (QTextEdit, 50px, placeholder "输入消息，Enter发送...")
└── sendLayout (右对齐)
    └── m_pb_send (QPushButton "发送", 80×32, #07C160 绿色)
```

**输入框样式：** 白色背景、`#E0E0E0` 边框、圆角 6px、内边距 `8px 12px`  
**发送按钮样式：** 微信绿 `#07C160`、hover `#06AD56`、pressed `#059A4C`

### 6.4 占位页面

```
m_placeholder (#F5F5F5 背景)
└── QVBoxLayout (居中)
    ├── QLabel "…" (72px, #CCCCCC)  ← 装饰用省略号
    └── QLabel "选择好友开始聊天" (16px, #BBBBBB)
```

### 6.5 QSplitter 组合

```cpp
QSplitter* splitter = new QSplitter(Qt::Horizontal);
splitter->addWidget(m_leftPanel);    // index 0, stretch factor = 0 (固定260px)
splitter->addWidget(m_placeholder);  // index 1, stretch factor = 0 (被隐藏时不可见)
splitter->addWidget(m_rightPanel);   // index 2, stretch factor = 1 (自动伸缩)
// 初始状态：m_rightPanel->hide()，占位页可见
```

**设计意图：** 将占位页放在中间位置，初始显示占位页；当用户点击好友后，隐藏占位页、显示右侧面板，实现页面切换效果。

### 6.6 信号连接

```cpp
connect(m_friendList, &QListWidget::itemClicked, this, &ChatWidget::on_friendList_itemClicked);
connect(m_pb_addFriend, &QPushButton::clicked, this, &ChatWidget::on_pb_addFriend_clicked);
connect(m_pb_send, &QPushButton::clicked, this, &ChatWidget::on_pb_send_clicked);
```

> **注意：** `m_le_search` 搜索框、`m_pb_sendFile` 文件按钮当前未连接任何信号，属于预留扩展功能。

---

## 七、完整数据流图

### 7.1 发送消息流程

```
用户输入文字 → 点击"发送"按钮
  │
  ▼
on_pb_send_clicked()
  ├─ 检查是否选中好友 (m_currentChatFriendId >= 0)
  ├─ 获取输入文本 trimmed
  ├─ 构造 ChatMessage { fromId=m_userId, fromName="我", time=当前时间, isMine=true }
  ├─ appendMessage() → 存入 m_mapChatHistory[friendid]
  ├─ addMessageRow() → 创建 MessageRow 插入界面
  ├─ scrollToBottom() → 延迟50ms滚到底部
  ├─ updateFriendItem() → 更新左侧好友列表消息预览
  ├─ emit SIG_sendChatMsg(friendid, content) → 通知网络层发送
  └─ m_te_input->clear() → 清空输入框
```

### 7.2 接收消息流程

```
网络层收到消息
  │
  ▼
recvChatMsg(fromid, fromName, content, time)
  ├─ 构造 ChatMessage { isMine=false }
  ├─ appendMessage() → 存入 m_mapChatHistory[fromid]
  ├─ updateFriendItem() → 更新左侧好友列表消息预览
  └─ 如果 m_currentChatFriendId == fromid (正在聊天中)
       ├─ addMessageRow() → 立即显示在界面上
       └─ scrollToBottom() → 自动滚到底部
```

### 7.3 切换好友流程

```
点击好友列表项
  │
  ▼
on_friendList_itemClicked(item)
  ├─ 从 item->data(Qt::UserRole) 获取 friendId
  └─ switchToChat(friendid, friendName)
       ├─ 设置 m_currentChatFriendId
       ├─ 隐藏 m_placeholder, 显示 m_rightPanel
       ├─ 更新标题栏 (名称 + 在线状态)
       └─ displayChatHistory(friendid)
            ├─ 清空 m_msgLayout 中所有现有消息
            ├─ 重新添加 stretch
            └─ 遍历 m_mapChatHistory[friendid], 逐个 addMessageRow()
```

### 7.4 添加好友流程

```
点击"+"按钮
  │
  ▼
on_pb_addFriend_clicked()
  ├─ QInputDialog::getText("添加好友", "输入用户名搜索:")
  └─ 用户输入非空 → emit SIG_searchUser(keyword)
```

---

## 八、设计模式与架构特点

| 特点 | 说明 |
|------|------|
| **MVC 变体** | ChatWidget 充当 View + Controller，数据存储在 `m_mapChatHistory` 等成员变量中（Model） |
| **信号-槽解耦** | 通过 `SIG_*` 信号与外部通信，界面逻辑与网络逻辑完全分离 |
| **自绘控件** | `AvatarLabel` 和 `BubbleWidget` 均通过 `paintEvent()` 自绘，不使用图片资源，减小依赖 |
| **ID 驱动配色** | 头像颜色通过 `generateColor(id)` 基于 ID 的数学运算生成，确保同一好友颜色始终一致 |
| **延迟滚动** | 使用 `QTimer::singleShot(50ms)` 确保布局完成后再滚动，避免滚动位置不准确 |
| **底部弹簧技巧** | 在 `m_msgLayout` 末尾始终保持一个 stretch，让消息从顶部开始排列 |
| **QSplitter 三区域切换** | 利用中间占位页的显示/隐藏实现页面切换，比 StackedWidget 更轻量 |

---

## 九、未完成/预留的功能

| 功能 | 状态 | 位置 |
|------|------|------|
| 搜索好友 | 搜索框 UI 已创建，但未连接信号 | `m_le_search` |
| 文件发送 | 按钮已创建，但未实现功能 | `m_pb_sendFile` |
| 双击好友 | 槽函数为空实现 | `on_friendList_itemDoubleClicked` |
| 请求好友列表 | 信号已定义但未连接 | `SIG_getFriendList` |
| 添加好友确认 | 信号已定义但未连接 | `SIG_addFriend` |
| 请求离线消息 | 信号已定义但未连接 | `SIG_getOfflineMsg` |
| 头像图片 | 框架支持 `setAvatar(pixmap)`，但当前只使用纯色+文字模式 | `AvatarLabel` |

---

## 十、文件依赖关系

```
chatwidget.h
├── 依赖 Qt 头文件: QWidget, QListWidget, QTextEdit, QPushButton, QVBoxLayout,
│   QHBoxLayout, QLabel, QList, QMap, QInputDialog, QMessageBox, QScrollBar,
│   QDateTime, QSplitter, QLineEdit, QPaintEvent, QPainter, QPixmap,
│   QPainterPath, QScrollArea, QResizeEvent, QTimer
└── 被依赖: mainwindow 或其他外层窗口通过 #include "chatwidget.h" 使用

chatwidget.cpp
└── 依赖 chatwidget.h
```

---

> **文档版本：** v1.0  
> **最后更新：** 2026-05-30  
> **分析文件：** `NetDiskIM/NetDisk/chatwidget.h` + `NetDiskIM/NetDisk/chatwidget.cpp`