#ifndef CLOGIC_H
#define CLOGIC_H

#include"TCPKernel.h"

class CLogic
{
public:
    CLogic( TcpKernel* pkernel )
    {
        m_pKernel = pkernel;
        m_sql = pkernel->m_sql;
        m_tcp = pkernel->m_tcp;
    }
public:
    //设置协议映射
    void setNetPackMap();

    int getNumber(){
        return 1000000000;
    }
    /************** 发送数据*********************/
    void SendData( sock_fd clientfd, char*szbuf, int nlen )
    {
        m_pKernel->SendData( clientfd ,szbuf , nlen );
    }
    /************** 网络处理 *********************/
    //注册
    void RegisterRq(sock_fd clientfd, char*szbuf, int nlen);
    //登录
    void LoginRq(sock_fd clientfd, char*szbuf, int nlen);
    //上传文件请求
    void UploadFileRq(sock_fd clientfd, char*szbuf, int nlen);
    //上传文件块请求
    void FileContentRq(sock_fd clientfd, char*szbuf, int nlen);
    //获取文件信息请求
    void GetFileInfoRq(sock_fd clientfd, char*szbuf, int nlen);
    //下载文件请求
    void DownloadFileRq(sock_fd clientfd, char*szbuf, int nlen);
    //下载文件夹请求
    void DownloadFolderRq(sock_fd clientfd, char*szbuf, int nlen);
    //文件头回复
    void FileHeaderRs(sock_fd clientfd, char*szbuf, int nlen);
    //处理文件内容回复
    void FileContentRs(sock_fd clientfd, char*szbuf, int nlen);
    //处理新建文件夹请求
    void AddFolderRq(sock_fd clientfd, char*szbuf, int nlen);
    //处理分享文件请求
    void ShareFileRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取个人分享的所有文件信息
    void MyShareRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取分享添加到目录
    void GetShareRq(sock_fd clientfd, char *szbuf, int nlen);

    void GetShareByFile( int userid, int fileid , string dir , string name , string time );

    void GetShareByFolder( int userid, int fileid , string dir , string name , string time ,int fromuserid,string fromdir);
    //处理删除文件请求
    void DeleteFileRq(sock_fd clientfd, char *szbuf, int nlen);
    /*******************************************/
    //分享一个文件
    void ShareItem( int userid, int fileid , string dir , string time , int link );
    //下载文件夹
    void DownloadFolder(int userid,int &timestamp,sock_fd clientfd,list<string>&lstRes);
    //下载文件
    void DownloadFile(int userid,int &timestamp ,sock_fd clientfd , list<string>&lstRes);
    void DeleteOneItem(int userid, int fileid, string dir);
    void DeleteFile(int userid, int fileid, string dir, string path);
    void DeleteFolder(int userid, int fileid, string dir, string name);
    void ContinueDownloadRq(sock_fd clientfd, char *szbuf, int nlen);
    void ContinueUploadRq(sock_fd clientfd, char *szbuf, int nlen);
    void GetUploadPosRq(sock_fd clientfd, char *szbuf, int nlen);

    /************** 聊天功能 *********************/
    //获取好友列表
    void GetFriendListRq(sock_fd clientfd, char *szbuf, int nlen);
    //搜索用户
    void SearchUserRq(sock_fd clientfd, char *szbuf, int nlen);
    //添加好友
    void AddFriendRq(sock_fd clientfd, char *szbuf, int nlen);
    //聊天消息
    void ChatMsgRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取离线消息
    void GetOfflineMsgRq(sock_fd clientfd, char *szbuf, int nlen);
    //好友上线通知（由登录流程调用，非协议映射）
    void NotifyFriendOnline(int userid, const string& name);
    //好友下线通知（由断开连接流程调用，非协议映射）
    void NotifyFriendOffline(int userid);
    //处理连接断开（由TcpKernel调用）
    void DealDisconnect(sock_fd clientfd);

    /************** 群聊功能 *********************/
    //创建群
    void CreateGroupRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取群列表
    void GetGroupListRq(sock_fd clientfd, char *szbuf, int nlen);
    //添加群成员
    void AddGroupMemberRq(sock_fd clientfd, char *szbuf, int nlen);
    //群聊消息
    void GroupChatMsgRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取群成员列表
    void GetGroupMembersRq(sock_fd clientfd, char *szbuf, int nlen);
    //退群
    void LeaveGroupRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取群离线消息
    void GetGroupOfflineMsgRq(sock_fd clientfd, char *szbuf, int nlen);

    /************** 聊天文件传输功能 *********************/
    //保存共享文件到我的网盘
    void ChatFileSaveRq(sock_fd clientfd, char *szbuf, int nlen);
    //获取网盘目录结构
    void GetDirListRq(sock_fd clientfd, char *szbuf, int nlen);

    /************** 聊天历史记录功能 *********************/
    //获取聊天历史记录（分页）
    void GetChatHistoryRq(sock_fd clientfd, char *szbuf, int nlen);

    //辅助：发送JSON数据（4字节长度+PackType+JSON字符串）
    void SendJsonData(sock_fd clientfd, int packType, const string& jsonStr);
    //辅助：从JSON字符串中提取字段值
    string JsonGetString(const string& json, const string& key);
    int JsonGetInt(const string& json, const string& key);

private:

    TcpKernel* m_pKernel;
    CMysql * m_sql;
    Block_Epoll_Net * m_tcp;

    MyMap<int,UserInfo*>m_mapIDToUserInfo;
    //clientfd -> userid 映射，用于断开连接时查找用户
    MyMap<int,int>m_mapSockToUserID;

    //key user*1000000000+timstamp value文件信息
    MyMap<int64_t,FileInfo*>m_mapTimestampToFileInfo;
};

#endif // CLOGIC_H
