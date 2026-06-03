# NetDiskIM 聊天界面 BUG 修复总结

> 修复日期：2026年5月31日  
> 涉及模块：客户端聊天界面（ChatWidget）、服务端逻辑层（CLogic）、网络层（Block_Epoll_Net）

---

## 一、问题总览

| # | 问题描述 | 影响范围 | 修复轮次 |
|---|---------|---------|---------|
| 1 | 消息气泡文字未完全显示 | 客户端 UI | 第一轮 + 第二轮 |
| 2 | 好友在线状态不能实时更新 | 客户端 + 服务端 | 第一轮 |
| 3 | 气泡上方没有显示时间 | 客户端 UI | 第一轮 |
| 4 | 好友列表与聊天区域分隔线不可拖动 | 客户端 UI | 第二轮 |

---

## 二、问题 1：消息气泡文字未完全显示

### 2.1 问题描述

聊天消息气泡（尤其是绿色「自己发送」的气泡）中的文字被截断，无法完整显示。无论文字长短，均可能出现右侧或底部文字被裁剪的情况。

### 2.2 根因分析

1. **`BubbleWidget` 缺少 `sizePolicy` 设置**：Qt 布局系统默认 `sizePolicy` 为 `QSizePolicy::Preferred`，当布局空间不足时，布局系统会将控件压缩到小于 `sizeHint()` 返回的尺寸，导致文字被裁剪。
2. **`sizeHint()` 中最大文本宽度计算使用了硬编码值**：原始代码使用 `parentWidth = 500` 作为默认值，在某些窗口尺寸下不够准确。

### 2.3 修改内容

#### 文件：`NetDiskIM/NetDisk/chatwidget.cpp`

**修改 1：BubbleWidget 构造函数添加 sizePolicy**

```cpp
// 修改前
BubbleWidget::BubbleWidget(const QString &text, BubbleSide side, QWidget *parent)
    : QWidget(parent), m_text(text), m_side(side), m_padding(12)
{
    setMinimumWidth(60);
}

// 修改后
BubbleWidget::BubbleWidget(const QString &text, BubbleSide side, QWidget *parent)
    : QWidget(parent), m_text(text), m_side(side), m_padding(12)
{
    setMinimumWidth(60);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);  // 新增
}
```

**逻辑说明**：`QSizePolicy::Minimum` 告诉布局系统，`sizeHint()` 是控件的最小尺寸，布局不能将控件压缩到比该值更小。这确保了气泡始终有足够的空间完整显示文字。

**修改 2：sizeHint() 动态计算父控件宽度**（第一轮已修复，此处记录）

```cpp
QSize BubbleWidget::sizeHint() const
{
    QFont font;
    font.setPointSize(10);
    QFontMetrics fm(font);
    // 使用父控件宽度减去边距来计算最大文本宽度
    int parentWidth = 500;
    if(parentWidget()){
        parentWidth = parentWidget()->width();
    }
    int maxTextW = parentWidth - m_padding * 2 - 6 - 36 - 16 * 2 - 8 * 2 - 10;
    if(maxTextW < 80) maxTextW = 300;
    // ... 后续计算
}
```

**逻辑说明**：`maxTextW` 的计算公式中各参数含义：
- `m_padding * 2`：气泡内左右边距（12×2=24）
- `6`：小三角占用宽度
- `36`：头像宽度
- `16 * 2`：rowLayout 的左右 margins（16×2=32）
- `8 * 2`：rowLayout 的 spacing（8×2=16）
- `10`：额外安全边距

**修改 3：paintEvent 文字对齐方式修正**（第一轮已修复）

```cpp
// 修改前：文字垂直居中，可能导致多行文字显示不全
painter.drawText(textRect, Qt::TextWordWrap | Qt::AlignVCenter, m_text);

// 修改后：文字从顶部开始排列
painter.drawText(textRect, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, m_text);
```

---

## 三、问题 2：好友在线状态不能实时更新

### 3.1 问题描述

当好友上线或下线时，客户端无法实时感知状态变化，必须重新点击聊天按钮才能看到好友在线状态的更新。

### 3.2 根因分析

1. **服务端缺少上线/下线通知机制**：用户登录成功后，服务端没有主动通知其在线好友；用户断开连接时，也没有通知其好友下线。
2. **服务端缺少断开连接的回调机制**：网络层（`Block_Epoll_Net`）检测到连接断开后，没有通知业务层，导致无法清理用户信息。
3. **客户端缺少处理上线/下线通知的协议槽函数**。

### 3.3 整体架构设计

```
用户A登录成功
    │
    ▼
服务端 CLogic::LoginRq()
    ├── 写入 m_mapIDToUserInfo (userid → UserInfo*)
    ├── 写入 m_mapSockToUserID (clientfd → userid)    ← 新增映射
    └── 调用 NotifyFriendOnline(userid, name)         ← 新增
            │
            ▼
        查询 A 的好友列表
            │
            ▼
        遍历好友，若在线则发送 _DEF_PACK_FRIEND_ONLINE_NOTIFY
            │
            ▼
        客户端 CKernel::slot_dealFriendOnlineNotify()
            │
            ▼
        ChatWidget::updateFriendOnlineStatus(friendid, true)
            ├── 更新 m_mapFriendInfo 中的 online 字段
            ├── 更新好友列表中的在线状态圆点颜色
            └── 若当前正在查看该好友聊天，更新标题栏状态


用户B断开连接
    │
    ▼
网络层 Block_Epoll_Net::recv_task() 检测到 read() <= 0
    │
    ▼
调用 m_disconnect_callback(ev->fd)                   ← 新增回调
    │
    ▼
TcpKernel::DealDisconnect(clientfd)                  ← 新增
    │
    ▼
CLogic::DealDisconnect(clientfd)                     ← 新增
    ├── 通过 m_mapSockToUserID 查找 userid
    ├── 调用 NotifyFriendOffline(userid)
    ├── 清理 m_mapIDToUserInfo
    └── 清理 m_mapSockToUserID
            │
            ▼
        遍历好友，若在线则发送 _DEF_PACK_FRIEND_OFFLINE_NOTIFY
            │
            ▼
        客户端 CKernel::slot_dealFriendOfflineNotify()
            │
            ▼
        ChatWidget::updateFriendOnlineStatus(friendid, false)
```

### 3.4 修改内容

#### 3.4.1 协议定义（客户端 + 服务端）

**文件**：`NetDiskIM/NetDisk/netapi/net/packdef.h` 和 `NetDiskServer/NetDisk/include/packdef.h`

```cpp
// 好友上线通知（服务端 → 客户端）
#define _DEF_PACK_FRIEND_ONLINE_NOTIFY  (_DEF_PACK_BASE + 43)
// 好友下线通知（服务端 → 客户端）
#define _DEF_PACK_FRIEND_OFFLINE_NOTIFY (_DEF_PACK_BASE + 44)
```

**JSON 格式**：
- 上线通知：`{"userid": 5, "name": "张三"}`
- 下线通知：`{"userid": 5}`

---

#### 3.4.2 服务端：网络层断开连接回调

**文件**：`NetDiskServer/NetDisk/include/block_epoll_net.h`

```cpp
class Block_Epoll_Net {
public:
    // 新增：设置断开连接回调
    void SetDisconnectCallback(void (*disconnect_callback)(int));
    
private:
    // 新增：断开连接回调函数指针
    void (*m_disconnect_callback)(int);
    
    // MyMap 新增：根据值查找键
    // （最终方案未使用此方法，改用 m_mapSockToUserID 代替）
};
```

**文件**：`NetDiskServer/NetDisk/src/block_epoll_net.cpp`

```cpp
// 新增：设置断开连接回调
void Block_Epoll_Net::SetDisconnectCallback(void (*disconnect_callback)(int))
{
    m_disconnect_callback = disconnect_callback;
}

// 修改：InitNet 中初始化回调为 nullptr
bool Block_Epoll_Net::InitNet(int port, void (*recv_callback)(int, char*, int))
{
    m_recv_callback = recv_callback;
    m_disconnect_callback = nullptr;  // 新增
    // ... 其余不变
}

// 修改：recv_task 中连接断开时调用回调
void* Block_Epoll_Net::recv_task(void* arg)
{
    // ... 接收数据失败时 ...
    
    ev->eventdel();
    // 新增：通知业务层连接断开
    if(pthis->m_disconnect_callback){
        pthis->m_disconnect_callback(ev->fd);
    }
    close(ev->fd);
    // ... 其余不变
}
```

**逻辑说明**：`recv_task` 是静态线程函数，当 `read()` 返回 <=0 时表示连接断开。在 `close(ev->fd)` 之前调用回调，让业务层有机会根据 fd 查找用户并执行清理逻辑。

---

#### 3.4.3 服务端：TCP 内核层

**文件**：`NetDiskServer/NetDisk/include/TCPKernel.h`

```cpp
class TcpKernel {
public:
    // 新增：处理连接断开（静态方法，作为回调函数）
    static void DealDisconnect(sock_fd clientfd);
};
```

**文件**：`NetDiskServer/NetDisk/src/TCPKernel.cpp`

```cpp
int TcpKernel::Open(int port)
{
    // ... 原有初始化代码 ...
    
    // 新增：注册断开连接回调
    m_tcp->SetDisconnectCallback(&TcpKernel::DealDisconnect);
    
    return TRUE;
}

// 新增：处理连接断开
void TcpKernel::DealDisconnect(sock_fd clientfd)
{
    // 委托给逻辑层处理
    TcpKernel::GetInstance()->m_logic->DealDisconnect(clientfd);
}
```

**逻辑说明**：`DealDisconnect` 必须是静态函数（因为作为 C 风格回调函数传递），通过单例 `GetInstance()` 获取 `m_logic` 指针，将调用委托给业务逻辑层。

---

#### 3.4.4 服务端：业务逻辑层

**文件**：`NetDiskServer/NetDisk/include/clogic.h`

```cpp
class CLogic {
public:
    // 新增方法
    void NotifyFriendOnline(int userid, const string& name);
    void NotifyFriendOffline(int userid);
    void DealDisconnect(sock_fd clientfd);

private:
    // 新增：clientfd → userid 映射
    MyMap<int,int> m_mapSockToUserID;
};
```

**文件**：`NetDiskServer/NetDisk/src/clogic.cpp`

**修改 1：LoginRq 中新增映射和通知**

```cpp
void CLogic::LoginRq(sock_fd clientfd, char* szbuf, int nlen)
{
    // ... 原有登录验证逻辑 ...
    
    if(/* 密码一致 */){
        rs.result = login_success;
        rs.userid = id;
        strcpy(rs.name, strName.c_str());
        
        // ... 原有 m_mapIDToUserInfo 写入 ...
        
        // 新增：建立 clientfd → userid 映射
        m_mapSockToUserID.insert(clientfd, id);
        
        // 新增：通知在线好友该用户已上线
        NotifyFriendOnline(id, strName);
    }
    
    SendData(clientfd, (char*)&rs, sizeof(rs));
}
```

**修改 2：新增 NotifyFriendOnline**

```cpp
void CLogic::NotifyFriendOnline(int userid, const string& name)
{
    // 查找该用户的所有好友
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT f_friendid FROM t_friend WHERE u_id = %d;", userid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    
    string notifyJson = "{\"userid\":" + to_string(userid) + ",\"name\":\"" + name + "\"}";
    
    for(auto it = lst.begin(); it != lst.end(); ++it){
        int friendid = stoi(*it);
        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(friendid, pInfo) && pInfo != nullptr){
            // 好友在线，发送上线通知
            SendJsonData(pInfo->cliented, _DEF_PACK_FRIEND_ONLINE_NOTIFY, notifyJson);
        }
    }
}
```

**修改 3：新增 NotifyFriendOffline**

```cpp
void CLogic::NotifyFriendOffline(int userid)
{
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT f_friendid FROM t_friend WHERE u_id = %d;", userid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    
    string notifyJson = "{\"userid\":" + to_string(userid) + "}";
    
    for(auto it = lst.begin(); it != lst.end(); ++it){
        int friendid = stoi(*it);
        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(friendid, pInfo) && pInfo != nullptr){
            SendJsonData(pInfo->cliented, _DEF_PACK_FRIEND_OFFLINE_NOTIFY, notifyJson);
        }
    }
}
```

**修改 4：新增 DealDisconnect**

```cpp
void CLogic::DealDisconnect(sock_fd clientfd)
{
    int userid = -1;
    if(m_mapSockToUserID.find(clientfd, userid) && userid >= 0){
        // 通知在线好友下线
        NotifyFriendOffline(userid);
        // 清理用户信息
        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(userid, pInfo) && pInfo != nullptr){
            cout << "user offline:" << userid << " " << pInfo->name << endl;
            delete pInfo;
            m_mapIDToUserInfo.erase(userid);
        }
        m_mapSockToUserID.erase(clientfd);
    }
}
```

**逻辑说明**：
- `m_mapSockToUserID` 是 **clientfd → userid** 的映射，在 `LoginRq` 中建立，在 `DealDisconnect` 中使用。这是为了解决断开连接时只知道 `clientfd`、需要查找 `userid` 的问题。
- 初始方案尝试直接遍历 `m_mapIDToUserInfo.m_map` 查找，但因为 `m_map` 是 `MyMap` 的私有成员无法访问，所以改用新增的 `m_mapSockToUserID` 映射。

---

#### 3.4.5 客户端：协议槽注册与实现

**文件**：`NetDiskIM/NetDisk/ckernel.h`

```cpp
class CKernel : public QObject {
private slots:
    // 新增
    void slot_dealFriendOnlineNotify(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealFriendOfflineNotify(unsigned int lSendIP, char *buf, int nlen);
};
```

**文件**：`NetDiskIM/NetDisk/ckernel.cpp`

**修改 1：注册协议映射**

```cpp
void CKernel::setNetPackMap()
{
    // ... 原有映射 ...
    
    // 新增
    NetMap(_DEF_PACK_FRIEND_ONLINE_NOTIFY) = &CKernel::slot_dealFriendOnlineNotify;
    NetMap(_DEF_PACK_FRIEND_OFFLINE_NOTIFY) = &CKernel::slot_dealFriendOfflineNotify;
}
```

**修改 2：实现槽函数**

```cpp
void CKernel::slot_dealFriendOnlineNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();
    
    int userid = json["userid"].toInt();
    m_mainDialog->m_chatWidget->updateFriendOnlineStatus(userid, true);
}

void CKernel::slot_dealFriendOfflineNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();
    
    int userid = json["userid"].toInt();
    m_mainDialog->m_chatWidget->updateFriendOnlineStatus(userid, false);
}
```

---

#### 3.4.6 客户端：ChatWidget 状态更新

**文件**：`NetDiskIM/NetDisk/chatwidget.h`

```cpp
class ChatWidget : public QWidget {
public:
    // 新增
    void updateFriendOnlineStatus(int friendid, bool online);
};
```

**文件**：`NetDiskIM/NetDisk/chatwidget.cpp`

```cpp
void ChatWidget::updateFriendOnlineStatus(int friendid, bool online)
{
    // 1. 更新内存中的好友信息
    if(m_mapFriendInfo.contains(friendid)){
        m_mapFriendInfo[friendid].online = online;
    }
    
    // 2. 更新好友列表中的在线状态圆点
    for(int i = 0; i < m_friendList->count(); ++i){
        QListWidgetItem* item = m_friendList->item(i);
        if(item->data(Qt::UserRole).toInt() == friendid){
            QWidget* w = m_friendList->itemWidget(item);
            if(w){
                QList<QLabel*> labels = w->findChildren<QLabel*>();
                for(QLabel* lb : labels){
                    QString style = lb->styleSheet();
                    if(style.contains("border-radius: 4px")){
                        if(online){
                            lb->setStyleSheet("background-color: #07C160; border-radius: 4px; border: none;");
                        } else {
                            lb->setStyleSheet("background-color: #666666; border-radius: 4px; border: none;");
                        }
                        break;
                    }
                }
            }
            break;
        }
    }
    
    // 3. 如果当前正在查看该好友的聊天，更新标题栏状态
    if(m_currentChatFriendId == friendid){
        m_lb_chatStatus->setText(online ? "在线" : "离线");
        m_lb_chatStatus->setStyleSheet(
            online ? "color: #07C160; font-size: 12px;" : "color: #999999; font-size: 12px;"
        );
    }
}
```

**逻辑说明**：该函数更新三个位置的状态：
1. **内存数据** `m_mapFriendInfo`：确保后续切换聊天时能读取到正确状态
2. **好友列表圆点**：通过遍历 `QListWidget` 的 item，找到对应好友的自定义 widget，再通过 `findChildren<QLabel*>` 查找包含 `border-radius: 4px` 样式的圆点标签，修改其背景色
3. **聊天标题栏**：仅当当前正在与该好友聊天时才更新

---

## 四、问题 3：气泡上方没有显示时间

### 4.1 问题描述

聊天消息的时间标签显示在气泡下方，应该显示在气泡上方（与微信一致）。

### 4.2 修改内容

**文件**：`NetDiskIM/NetDisk/chatwidget.cpp` — `MessageRow` 构造函数

```cpp
// 修改前：timeRow 在 rowLayout 之后添加 → 时间在气泡下方
colLayout->addLayout(rowLayout);     // 先添加消息行
colLayout->addLayout(timeRow);       // 再添加时间 → 显示在下方

// 修改后：timeRow 在 rowLayout 之前添加 → 时间在气泡上方
colLayout->addLayout(timeRow);       // 先添加时间 → 显示在上方
colLayout->addLayout(rowLayout);     // 再添加消息行
```

同时修复了 `rowLayout` 的创建方式：

```cpp
// 修改前：rowLayout 成为 MessageRow 的主布局，无法再添加到 colLayout
QHBoxLayout* rowLayout = new QHBoxLayout(this);

// 修改后：rowLayout 不指定父对象，可以被添加到 colLayout
QHBoxLayout* rowLayout = new QHBoxLayout;
```

**逻辑说明**：`new QHBoxLayout(this)` 会将 `rowLayout` 设为 `this`（MessageRow）的主布局，而一个 QWidget 只能有一个主布局。之后尝试将 `rowLayout` 添加到 `colLayout` 会导致冲突。改为 `new QHBoxLayout` 后，`rowLayout` 成为独立布局，可以正常添加到 `colLayout` 中。

---

## 五、问题 4：好友列表与聊天区域分隔线不可拖动

### 5.1 问题描述

左侧好友列表与右侧聊天区域之间的分隔线（QSplitter handle）无法像微信一样左右拖动调整宽度。

### 5.2 根因分析

1. **左侧面板宽度被 `setFixedWidth(260)` 固定**：`setFixedWidth` 同时设置了最小和最大宽度，QSplitter 无法调整。
2. **Splitter handle 宽度为 1px**：太窄无法被鼠标抓取。
3. **Splitter 没有保存为成员变量**：无法在后续代码中访问。

### 5.3 修改内容

**文件**：`NetDiskIM/NetDisk/chatwidget.h`

```cpp
class ChatWidget : public QWidget {
private:
    // 新增
    QSplitter* m_splitter;
};
```

**文件**：`NetDiskIM/NetDisk/chatwidget.cpp` — `setupUI()`

**修改 1：左侧面板宽度约束**

```cpp
// 修改前
m_leftPanel->setFixedWidth(260);

// 修改后
m_leftPanel->setMinimumWidth(180);   // 最小宽度 180px
m_leftPanel->setMaximumWidth(400);   // 最大宽度 400px
```

**修改 2：QSplitter 配置**

```cpp
// 修改前
QSplitter* splitter = new QSplitter(Qt::Horizontal);
splitter->setHandleWidth(1);
splitter->setStyleSheet("QSplitter::handle { background: #E0E0E0; }");
// ...
mainLayout->addWidget(splitter);

// 修改后
m_splitter = new QSplitter(Qt::Horizontal);
m_splitter->setHandleWidth(4);       // 加宽到 4px，方便抓取
m_splitter->setStyleSheet(
    "QSplitter::handle { background: #E0E0E0; }"
    "QSplitter::handle:hover { background: #07C160; }"  // 悬停变绿
);
m_splitter->addWidget(m_leftPanel);
m_splitter->addWidget(m_placeholder);
m_splitter->addWidget(m_rightPanel);
m_splitter->setStretchFactor(0, 0);  // 左侧面板不随窗口拉伸
m_splitter->setStretchFactor(1, 0);  // 占位页面不随窗口拉伸
m_splitter->setStretchFactor(2, 1);  // 右侧聊天区域随窗口拉伸
m_splitter->setSizes(QList<int>{260, 0, 1000});  // 设置初始尺寸比例
// ...
mainLayout->addWidget(m_splitter);
```

**逻辑说明**：
- `setHandleWidth(4)`：将分隔线从 1px 加宽到 4px，用户更容易点击拖动
- `handle:hover { background: #07C160 }`：鼠标悬停时分隔线变为微信绿色，提供视觉反馈
- `setStretchFactor`：控制窗口拉伸时各区域的伸缩行为。右侧聊天区域 `stretch=1` 会随窗口拉伸，左侧面板 `stretch=0` 保持不变
- `setSizes({260, 0, 1000})`：设置初始宽度比例，左侧 260px、占位 0px（隐藏）、右侧占剩余空间

---

## 六、修改文件清单

### 客户端（NetDiskIM）

| 文件路径 | 修改内容 |
|---------|---------|
| `NetDiskIM/NetDisk/chatwidget.h` | 新增 `updateFriendOnlineStatus()` 声明、`m_splitter` 成员变量 |
| `NetDiskIM/NetDisk/chatwidget.cpp` | BubbleWidget 添加 sizePolicy、sizeHint 动态宽度、paintEvent 文字对齐修正、MessageRow 布局修复（时间位置+rowLayout）、updateFriendOnlineStatus 实现、QSplitter 可拖动配置 |
| `NetDiskIM/NetDisk/ckernel.h` | 新增 `slot_dealFriendOnlineNotify`、`slot_dealFriendOfflineNotify` 槽声明 |
| `NetDiskIM/NetDisk/ckernel.cpp` | 注册新协议映射、实现上线/下线通知槽函数 |
| `NetDiskIM/NetDisk/netapi/net/packdef.h` | 新增 `_DEF_PACK_FRIEND_ONLINE_NOTIFY`(43)、`_DEF_PACK_FRIEND_OFFLINE_NOTIFY`(44) |

### 服务端（NetDiskServer）

| 文件路径 | 修改内容 |
|---------|---------|
| `NetDiskServer/NetDisk/include/packdef.h` | 新增 `_DEF_PACK_FRIEND_ONLINE_NOTIFY`(43)、`_DEF_PACK_FRIEND_OFFLINE_NOTIFY`(44) |
| `NetDiskServer/NetDisk/include/clogic.h` | 新增 `NotifyFriendOnline`、`NotifyFriendOffline`、`DealDisconnect` 方法声明、`m_mapSockToUserID` 成员 |
| `NetDiskServer/NetDisk/src/clogic.cpp` | LoginRq 中添加映射和通知调用、实现 NotifyFriendOnline、NotifyFriendOffline、DealDisconnect |
| `NetDiskServer/NetDisk/include/block_epoll_net.h` | 新增 `SetDisconnectCallback` 方法、`m_disconnect_callback` 成员、MyMap `findByValue` 方法 |
| `NetDiskServer/NetDisk/src/block_epoll_net.cpp` | 实现 `SetDisconnectCallback`、InitNet 中初始化回调、recv_task 中调用断开回调 |
| `NetDiskServer/NetDisk/include/TCPKernel.h` | 新增 `static void DealDisconnect(sock_fd)` 声明 |
| `NetDiskServer/NetDisk/src/TCPKernel.cpp` | 注册断开回调、实现 DealDisconnect |

---

## 七、数据流时序图

### 7.1 好友上线通知流程

```
用户A(clientfd=5)          服务器                         用户B(clientfd=8)
     │                       │                                │
     │── LoginRq ──────────>│                                │
     │                       │── 验证密码成功                   │
     │                       │── m_mapIDToUserInfo[1] = info  │
     │                       │── m_mapSockToUserID[5] = 1     │
     │                       │── NotifyFriendOnline(1,"A")    │
     │                       │   ├── 查好友表 → B(id=2)       │
     │                       │   ├── m_mapIDToUserInfo.find(2)│
     │                       │   │   → 找到(clientfd=8)       │
     │                       │   └── SendJsonData(8,          │
     │                       │        ONLINE_NOTIFY,          │
     │                       │        {"userid":1,"name":"A"})│
     │                       │────────────────────────────────>│
     │<── LoginRs ──────────│                                │
     │                       │                         更新好友列表圆点
     │                       │                         更新标题栏状态
```

### 7.2 好友下线通知流程

```
用户A(clientfd=5)          服务器                         用户B(clientfd=8)
     │                       │                                │
     │── 连接断开 ─────────>│                                │
     │    (read <= 0)        │── m_disconnect_callback(5)     │
     │                       │── DealDisconnect(5)            │
     │                       │   ├── m_mapSockToUserID[5]=1   │
     │                       │   ├── NotifyFriendOffline(1)   │
     │                       │   │   ├── 查好友表 → B(id=2)   │
     │                       │   │   └── SendJsonData(8,      │
     │                       │   │        OFFLINE_NOTIFY,      │
     │                       │   │        {"userid":1})        │
     │                       │   │────────────────────────────>│
     │                       │   ├── delete pInfo             │
     │                       │   ├── m_mapIDToUserInfo.erase(1)│
     │                       │   └── m_mapSockToUserID.erase(5)│
     │                       │                         更新好友列表圆点
     │                       │                         更新标题栏状态
```

---

## 八、踩坑记录

### 8.1 MyMap 私有成员访问问题

**问题**：初始方案在 `DealDisconnect` 中尝试直接遍历 `m_mapIDToUserInfo.m_map` 来通过 `clientfd` 查找 `userid`，但 `m_map` 是 `MyMap` 的私有成员，无法直接访问。

**解决方案**：新增 `m_mapSockToUserID`（clientfd → userid）映射，在 `LoginRq` 中建立映射，在 `DealDisconnect` 中通过 `m_mapSockToUserID.find(clientfd, userid)` 查找。这样既避免了访问私有成员，也提高了查找效率（O(1) vs O(n)）。

### 8.2 QHBoxLayout 父对象冲突

**问题**：`MessageRow` 构造函数中 `new QHBoxLayout(this)` 将 rowLayout 设为 widget 的主布局，之后尝试将其添加到 colLayout 导致布局冲突。

**解决方案**：改为 `new QHBoxLayout`（不指定父对象），rowLayout 成为独立布局对象，可以正常通过 `colLayout->addLayout(rowLayout)` 添加。

### 8.3 BubbleWidget 布局压缩

**问题**：即使修正了 `sizeHint()` 计算，气泡文字仍然可能被裁剪，因为 Qt 默认的 `sizePolicy` 为 `Preferred`，允许布局系统压缩控件。

**解决方案**：添加 `setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum)`，明确告诉布局系统 `sizeHint()` 是最小尺寸，不允许压缩。
