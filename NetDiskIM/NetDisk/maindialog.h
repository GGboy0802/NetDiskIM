#ifndef MAINDIALOG_H
#define MAINDIALOG_H
#include<QCloseEvent>
#include <QDialog>
#include<QMenu>
#include"common.h"
#include"mytablewidgetitem.h"
#include"chatwidget.h"
QT_BEGIN_NAMESPACE
namespace Ui { class MainDialog; }
QT_END_NAMESPACE

class CKernel;

class MainDialog : public QDialog
{
    Q_OBJECT
signals:
    void SIG_close();
    //什么路径的文件上传到什么目录下
    void SIG_uploadFile(QString path,QString dir);

    void SIG_uploadFolder(QString path,QString dir);
    //什么文件id，什么目录下的文件 下载
    void SIG_downloadFile(int fileid,QString dir);
    //什么文件id，什么目录下的文件夹 下载
    void SIG_downloadFolder(int fileid,QString dir);
    //什么路径下创建什么名字的文件夹
    void SIG_addFolder( QString name,QString dir);
    //改变路径
    void SIG_changeDir(QString dir);
    //分享 什么目录下的文件列表
    void SIG_shareFile(QVector<int> fileidArray,QString dir);
    //获取什么分享码的文件 添加到什么目录
    void SIG_getShareByLink(int code,QString dir);
    //删除 什么目录下的文件列表(文件id，数组)
    void SIG_deleteFile(QVector<int> fileidArray,QString dir);
    //播放视频 传入文件名和网盘目录
    void SIG_playVideo(QString fileName,QString dir);
    //设置上传暂停 0 开始 1 暂停
    void SIG_setUploadPause(int timestamp,int isPause);
    //设置下载暂停 0 开始 1 暂停
    void SIG_setDownloadPause(int timestamp,int isPause);

    //聊天相关信号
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

    //群离线消息
    void SIG_getGroupOfflineMsg();

    //聊天文件传输信号
    void SIG_sendChatFileMsg(int toid, QString content);
    void SIG_sendGroupChatFileMsg(int groupid, QString content);
    void SIG_saveChatFile(int fileId, int fromUserId, QString saveDir);
    void SIG_getDirList(QString dir);

    //聊天历史记录信号
    void SIG_getChatHistory(int friendid, int page);

public:
    MainDialog(QWidget *parent = nullptr);
    ~MainDialog();


    //关闭事件  重新构建虚函数来实现关闭事件
    void closeEvent(QCloseEvent*event);

private slots:
    void slot_setInfo(QString name);

    void on_pb_file_clicked();

    void on_pb_transmit_clicked();

    void on_pb_share_clicked();

    void on_pb_chat_clicked();

    void on_pb_addFile_clicked();

    void slot_addFolder(bool flag);
    void slot_uploadFile(bool flag);
    void slot_uploadFolder(bool flag);

    void slot_downloadFile(bool flag);

    void slot_shareFile(bool flag);

    void slot_deleteFile(bool flag);

    void slot_getShare(bool flag);

    void slot_uploadPause(bool flag);

    void slot_uploadResume(bool flag);

    void slot_downloadPause(bool flag);

    void slot_downloadResume(bool flag);

    void slot_insertUploadFile(FileInfo & info);

    void slot_insertDownloadFile(FileInfo & info);

    void slot_insertUploadComplete(FileInfo & info);

    void slot_insertDownloadComplete(FileInfo & info);

    void slot_insertShareFileInfo( QString name, int size, QString time,int shareLink );

    void slot_updateUploadFileProgress(int timestamp,int pos);

    void slot_updateDownloadFileProgress(int timestamp,int pos);

    void slot_deleteUploadFileByRow(int row);

    void slot_deleteDownloadFileByRow(int row);

    void slot_insertFileInfo(FileInfo& info);

    void on_table_file_cellClicked(int row, int column);

    void on_table_file_customContextMenuRequested(const QPoint &pos);

    void slot_openPath(bool flag);

    void slot_deleteAllFileInfo();

    void slot_deleteAllShareInfo();

    void on_table_file_cellDoubleClicked(int row, int column);

    void on_pb_prev_clicked();

    void on_table_upload_cellClicked(int row, int column);

    void on_table_download_cellClicked(int row, int column);

    bool slot_getDownloadFileInfoByTimestamp(int timestamp,FileInfo& info);

    bool slot_getUploadFileInfoByTimestamp(int timestamp,FileInfo& info);

    //聊天相关槽函数
    void slot_setFriendList(QList<FriendInfo> friends);
    void slot_addFriendResult(int result, int friendid, QString friendName);
    void slot_searchUserResult(int result, QList<QPair<int,QString>> users);
    void slot_recvChatMsg(int fromid, QString fromName, QString content, QString time);
    void slot_recvOfflineMessages(QList<ChatMessage> messages);
    void slot_chatMsgSendFailed(int toid, QString msg);
    void slot_groupChatMsgSendFailed(int groupid, QString msg);

    //群聊相关槽函数
    void slot_setGroupList(QList<GroupInfo> groups);
    void slot_recvGroupChatMsg(int groupid, int fromid, QString fromName, QString content, QString time);
    void slot_setGroupMembers(int groupid, QList<GroupMemberInfo> members);

private:
    Ui::MainDialog *ui;

    QMenu m_menuAddFile;
    QMenu m_menuFileInfo;

    QMenu m_menuUpload;
    QMenu m_menuDownload;

    ChatWidget* m_chatWidget;

    friend class CKernel;
};
#endif // MAINDIALOG_H
