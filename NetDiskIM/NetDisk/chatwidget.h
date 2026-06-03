#ifndef CHATWIDGET_H
#define CHATWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QMap>
#include <QInputDialog>
#include <QMessageBox>
#include <QScrollBar>
#include <QDateTime>
#include <QSplitter>
#include <QLineEdit>
#include <QPaintEvent>
#include "common.h"
#include <QPainter>
#include <QPixmap>
#include <QPainterPath>
#include <QScrollArea>
#include <QResizeEvent>
#include <QTimer>
#include <QTabWidget>
#include <QDialog>
#include <QGridLayout>
#include <QMenu>
#include <QTreeWidget>
#include <QTreeWidgetItem>

//好友信息结构体
struct FriendInfo {
    int id = 0;
    QString name;
    bool online = false;
};

//群信息结构体
struct GroupInfo {
    int groupid = 0;
    QString groupname;
    int creatorid = 0;
};

//群成员信息结构体
struct GroupMemberInfo {
    int userid = 0;
    QString username;
    int role = 0; // 0=成员, 1=管理员, 2=创建者
};

//消息类型枚举
enum ChatMsgType {
    MSG_TEXT = 0,    //纯文本消息
    MSG_FILE = 1     //网盘文件消息
};

//聊天消息结构体
struct ChatMessage {
    int fromId = 0;
    QString fromName;
    QString content;
    QString time;
    bool isMine = false;
    bool isGroupMsg = false;     //是否是群聊消息
    int groupId = -1;            //群聊消息所属群ID（私聊时为-1）
    int msgType = MSG_TEXT;      //消息类型：0=文本，1=网盘文件

    //文件消息附加信息（msgType==MSG_FILE时有效）
    int fileId = 0;              //网盘文件ID
    QString fileName;            //文件名
    int fileSize = 0;            //文件大小
    QString fileDir;             //文件所在网盘目录
    int fileFromUserId = 0;      //文件所属用户ID（用于接收方保存时验证权限）

    //将文件消息信息序列化为content字符串（用于存储和传输）
    QString toContentJson() const;
    //从content字符串解析文件消息信息
    static ChatMessage fromContentJson(const ChatMessage& baseMsg);
};

//圆形头像标签
class AvatarLabel : public QWidget
{
    Q_OBJECT
public:
    explicit AvatarLabel(QWidget *parent = nullptr);
    void setAvatar(const QPixmap &pixmap);
    void setColor(const QColor &color);
    void setInitial(const QString &text);
    QSize sizeHint() const override { return QSize(36, 36); }
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QPixmap m_pixmap;
    QColor m_color;
    QString m_initial;
    bool m_useColor;
};

//消息气泡控件 —— 自绘圆角矩形气泡 + 文字
class BubbleWidget : public QWidget
{
    Q_OBJECT
public:
    enum BubbleSide { Left, Right };

    explicit BubbleWidget(const QString &text, BubbleSide side, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    void setText(const QString &text);
protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
private:
    QString m_text;
    BubbleSide m_side;
    int m_padding;
    //缓存文字换行后的尺寸
    QSize calcTextSize() const;
};

//单条消息行控件：头像 + 气泡 + 时间
class MessageRow : public QWidget
{
    Q_OBJECT
public:
    explicit MessageRow(bool isMine, const QString &text, const QString &time,
                        const QColor &avatarColor, const QString &avatarInitial,
                        QWidget *parent = nullptr);
    explicit MessageRow(bool isMine, const ChatMessage &msg, const QString &time,
                        const QColor &avatarColor, const QString &avatarInitial,
                        QWidget *parent = nullptr);
private:
    BubbleWidget* m_bubble;
    QWidget* m_fileBubble;
};

class ChatWidget : public QWidget
{
    Q_OBJECT
signals:
    void SIG_sendChatMsg(int toid, QString content);
    void SIG_getFriendList();
    void SIG_searchUser(QString keyword);
    void SIG_addFriend(int friendid);
    void SIG_getOfflineMsg();

    //群聊相关信号
    void SIG_createGroup(QString groupname);
    void SIG_getGroupList();
    void SIG_addGroupMember(int groupid, int memberid);
    void SIG_sendGroupChatMsg(int groupid, QString content);
    void SIG_getGroupMembers(int groupid);
    void SIG_leaveGroup(int groupid);

    //聊天文件传输信号
    void SIG_sendChatFileMsg(int toid, QString content);         //私聊发送文件消息
    void SIG_sendGroupChatFileMsg(int groupid, QString content); //群聊发送文件消息
    void SIG_saveChatFile(int fileId, int fromUserId, QString saveDir); //保存网盘文件到我的网盘
    void SIG_getDirList(QString dir);                            //获取网盘目录结构

    //聊天历史记录信号
    void SIG_getChatHistory(int friendid, int page);            //请求服务端历史记录

public:
    explicit ChatWidget(QWidget *parent = nullptr);
    ~ChatWidget();

    void setUserId(int id);
    void setFriendList(const QList<FriendInfo>& friends);
    void addFriendToList(const FriendInfo& info);
    void recvChatMsg(int fromid, const QString& fromName, const QString& content, const QString& time);
    void recvOfflineMessages(const QList<ChatMessage>& messages);
    void setAllChatHistory(const QMap<int, QList<ChatMessage>>& history);
    void updateFriendOnlineStatus(int friendid, bool online);

    //群聊相关方法
    void setGroupList(const QList<GroupInfo>& groups);
    void addGroupToList(const GroupInfo& info);
    void recvGroupChatMsg(int groupid, int fromid, const QString& fromName, const QString& content, const QString& time);
    void setGroupMembers(int groupid, const QList<GroupMemberInfo>& members);
    void removeGroupFromList(int groupid);
    void setAllGroupChatHistory(const QMap<int, QList<ChatMessage>>& history);

    //聊天文件传输相关方法
    void setCloudFileList(const QList<FileInfo>& files);  //设置网盘文件列表（用于文件选择对话框）
    void setDirListResult(const QString& dir, const QStringList& dirs); //设置目录列表结果

    //聊天历史记录相关方法
    void prependChatHistory(int friendid, const QList<ChatMessage>& messages, bool hasMore); //将服务端历史记录插入到聊天顶部
    //聊天消息发送失败处理
    void chatMsgSendFailed(int id, bool isGroup, const QString& msg);

private slots:
    void on_pb_addFriend_clicked();
    void on_pb_send_clicked();
    void on_friendList_itemClicked(QListWidgetItem* item);
    void on_friendList_itemDoubleClicked(QListWidgetItem* item);

    //群聊相关槽函数
    void on_pb_createGroup_clicked();
    void on_pb_addGroupMember_clicked();
    void on_pb_leaveGroup_clicked();
    void on_groupList_itemClicked(QListWidgetItem* item);
    void on_pb_groupInfo_clicked();

    //聊天文件传输相关槽函数
    void on_pb_sendFile_clicked();
    void on_sendCloudFile();           //从网盘选择文件发送
    void on_saveFileToCloud(const ChatMessage& msg); //保存文件到网盘

private:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void setupUI();
    void switchToChat(int friendid, const QString& friendName);
    void switchToGroupChat(int groupid, const QString& groupname);
    void displayChatHistory(int friendid);
    void displayGroupChatHistory(int groupid);
    void addMessageRow(const ChatMessage& msg);
    void appendMessage(int friendid, const ChatMessage& msg);
    void updateFriendItem(int friendid, const QString& lastMsg);
    void updateGroupItem(int groupid, const QString& lastMsg);
    void scrollToBottom();
    QColor generateColor(int id);
    QString getLastMessage(int friendid);
    QString getLastGroupMessage(int groupid);
    void refreshGroupInfoPanel();       //刷新群成员面板
    void showGroupInfoPanel(bool show); //显示/隐藏群成员面板

private:
    int m_userId;
    int m_currentChatFriendId;
    int m_currentChatGroupId;    //当前聊天群ID，-1表示私聊
    bool m_isGroupChat;           //当前是否是群聊模式

    //左侧：好友列表区域
    QWidget* m_leftPanel;
    QLineEdit* m_le_search;
    QListWidget* m_friendList;
    QPushButton* m_pb_addFriend;

    //左侧：群列表区域
    QWidget* m_groupPanel;
    QListWidget* m_groupList;
    QPushButton* m_pb_createGroup;

    //左侧Tab栏
    QTabWidget* m_leftTab;

    //右侧：聊天区域
    QWidget* m_rightPanel;
    QLabel* m_lb_chatTitle;
    QLabel* m_lb_chatStatus;
    QScrollArea* m_scrollArea;          //聊天记录滚动区域
    QWidget* m_scrollContent;           //滚动区域内容容器
    QVBoxLayout* m_msgLayout;           //消息列表布局
    QTextEdit* m_te_input;
    QPushButton* m_pb_send;
    QPushButton* m_pb_sendFile;

    //群成员信息面板（仿微信右侧滑出）
    QPushButton* m_pb_groupInfo;              //标题栏右侧"..."按钮
    QWidget* m_groupInfoPanel;                //群成员信息面板
    QScrollArea* m_groupMemberScroll;         //成员滚动区域
    QWidget* m_groupMemberGridWidget;         //成员网格容器
    QGridLayout* m_groupMemberGridLayout;     //成员网格布局
    bool m_groupInfoPanelVisible;

    //无聊天时的占位页面
    QWidget* m_placeholder;

    //分隔条
    QSplitter* m_splitter;

    //数据
    QMap<int, FriendInfo> m_mapFriendInfo;
    QMap<int, QList<ChatMessage>> m_mapChatHistory;
    QMap<int, QColor> m_mapAvatarColor;

    //群聊数据
    QMap<int, GroupInfo> m_mapGroupInfo;
    QMap<int, QList<ChatMessage>> m_mapGroupChatHistory;
    QMap<int, QList<GroupMemberInfo>> m_mapGroupMembers;
    QMap<int, QColor> m_mapGroupAvatarColor;

    //聊天文件传输数据
    QMenu* m_menuSendFile;               //发送文件菜单
    QDialog* m_cloudFileDialog;          //网盘文件选择对话框
    QTreeWidget* m_cloudFileTree;        //网盘文件树控件
    QList<FileInfo> m_cloudFileList;     //当前网盘文件列表
    QDialog* m_saveDirDialog;            //保存目录选择对话框
    QTreeWidget* m_saveDirTree;         //保存目录树控件
    QString m_currentCloudDir;           //当前网盘浏览目录
    ChatMessage m_pendingSaveFileMsg;     //待保存的文件消息
    QMap<QString, QStringList> m_dirListCache; //目录结构缓存

    //聊天历史记录数据
    QMap<int, int> m_mapChatHistoryPage;      //每个好友/群当前已请求的服务端页码
    QMap<int, bool> m_mapChatHasMore;          //每个好友/群服务端是否还有更多历史
    bool m_loadingHistory;                     //是否正在加载历史（防止重复请求）
};

#endif // CHATWIDGET_H
