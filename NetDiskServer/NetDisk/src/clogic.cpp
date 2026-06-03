#include "clogic.h"
#include <ctime>
#include <cstdio>

//获取当前时间字符串
static string getCurrentTime()
{
    time_t now = time(nullptr);
    struct tm* tm_info = localtime(&now);
    char buf[64] = "";
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);
    return string(buf);
}

void CLogic::setNetPackMap()
{
    NetPackMap(_DEF_PACK_REGISTER_RQ)    = &CLogic::RegisterRq;
    NetPackMap(_DEF_PACK_LOGIN_RQ)       = &CLogic::LoginRq;
    NetPackMap(_DEF_PACK_UPLOAD_FILE_RQ)       = &CLogic::UploadFileRq;
    NetPackMap(_DEF_PACK_FILE_CONTENT_RQ)       = &CLogic::FileContentRq;
    NetPackMap(_DEF_PACK_GET_FILE_INFO_RQ)       = &CLogic::GetFileInfoRq;
    NetPackMap(_DEF_PACK_DOWNLOAD_FILE_RQ)       = &CLogic::DownloadFileRq;
    NetPackMap(_DEF_PACK_DOWNLOAD_FOLDER_RQ)       = &CLogic::DownloadFolderRq;
    NetPackMap(_DEF_PACK_FILE_HEADER_RS)       = &CLogic::FileHeaderRs;
    NetPackMap(_DEF_PACK_FILE_CONTENT_RS)       = &CLogic::FileContentRs;
    NetPackMap(_DEF_PACK_ADD_FOLDER_RQ)       = &CLogic::AddFolderRq;
    NetPackMap(_DEF_PACK_SHARE_FILE_RQ)       = &CLogic::ShareFileRq;
    NetPackMap(_DEF_PACK_MY_SHARE_RQ)       = &CLogic::MyShareRq;
    NetPackMap(_DEF_PACK_DOWNLOAD_FOLDER_RQ)       = &CLogic::DownloadFolderRq;
    NetPackMap(_DEF_PACK_DELETE_FILE_RQ)       = &CLogic::DeleteFileRq;
    NetPackMap(_DEF_PACK_GET_SHARE_RQ)       = &CLogic::GetShareRq;
    NetPackMap(_DEF_PACK_CONTINUE_DOWNLOAD_RQ)       = &CLogic::ContinueDownloadRq;
    NetPackMap(_DEF_PACK_CONTINUE_UPLOAD_RQ)       = &CLogic::ContinueUploadRq;
    NetPackMap(_DEF_PACK_GETUPLOADPOS_RQ)       = &CLogic::GetUploadPosRq;
    //聊天协议映射
    NetPackMap(_DEF_PACK_GET_FRIEND_LIST_RQ)   = &CLogic::GetFriendListRq;
    NetPackMap(_DEF_PACK_SEARCH_USER_RQ)       = &CLogic::SearchUserRq;
    NetPackMap(_DEF_PACK_ADD_FRIEND_RQ)        = &CLogic::AddFriendRq;
    NetPackMap(_DEF_PACK_CHAT_MSG_RQ)          = &CLogic::ChatMsgRq;
    NetPackMap(_DEF_PACK_GET_OFFLINE_MSG_RQ)   = &CLogic::GetOfflineMsgRq;
    //群聊协议映射
    NetPackMap(_DEF_PACK_CREATE_GROUP_RQ)      = &CLogic::CreateGroupRq;
    NetPackMap(_DEF_PACK_GET_GROUP_LIST_RQ)    = &CLogic::GetGroupListRq;
    NetPackMap(_DEF_PACK_ADD_GROUP_MEMBER_RQ)  = &CLogic::AddGroupMemberRq;
    NetPackMap(_DEF_PACK_GROUP_CHAT_MSG_RQ)    = &CLogic::GroupChatMsgRq;
    NetPackMap(_DEF_PACK_GET_GROUP_MEMBERS_RQ) = &CLogic::GetGroupMembersRq;
    NetPackMap(_DEF_PACK_LEAVE_GROUP_RQ)       = &CLogic::LeaveGroupRq;
    NetPackMap(_DEF_PACK_GET_GROUP_OFFLINE_MSG_RQ) = &CLogic::GetGroupOfflineMsgRq;
    //聊天文件传输协议映射
    NetPackMap(_DEF_PACK_CHAT_FILE_SAVE_RQ)       = &CLogic::ChatFileSaveRq;
    NetPackMap(_DEF_PACK_GET_DIR_LIST_RQ)          = &CLogic::GetDirListRq;
    //聊天历史记录协议映射
    NetPackMap(_DEF_PACK_GET_CHAT_HISTORY_RQ)     = &CLogic::GetChatHistoryRq;
}

#define _DEF_COUT_FUNC_    cout << "clientfd:"<< clientfd << __func__ << endl;

#define DEF_PATH "/home/wangguan/NetDisk/"
//注册
void CLogic::RegisterRq(sock_fd clientfd,char* szbuf,int nlen)
{
    //cout << "clientfd:"<< clientfd << __func__ << endl;
    _DEF_COUT_FUNC_

            //拆包 tel password name
            STRU_REGISTER_RQ *rq=(STRU_REGISTER_RQ *)szbuf;
    STRU_REGISTER_RS rs;
    //根据tel 查看手机号是否存在
    char sqlstr[1000]="";
    sprintf(sqlstr,"select u_tel from t_user where u_tel = '%s';",rq->tel );
    list<string>lstRes;
    bool res=m_sql->SelectMysql(sqlstr,1,lstRes);
    if(!res)
        std::cout<<"select fail："<<sqlstr<<std::endl;
    if(lstRes.size()!=0){
        //存在 返回
        rs.result=tel_is_exist;
    }else{
        //不存在 查看 查看昵称是否存在
        sprintf(sqlstr,"select u_tel from t_user where u_name = '%s';",rq->name );
        list<string>lstRes;
        bool res=m_sql->SelectMysql(sqlstr,1,lstRes);
        if(!res)
            std::cout<<"select fail："<<sqlstr<<std::endl;
        if(lstRes.size()!=0){
            //存在 返回
            rs.result=name_is_exist;
        }else{
            //不存在
            rs.result=register_success;
            //注册成功，写入信息
            sprintf(sqlstr,"insert into t_user(u_tel,u_password ,u_name)value ('%s','%s','%s');",
                    rq->tel,rq->password,rq->name);
            m_sql->UpdataMysql(sqlstr);
            //取出id
            sprintf(sqlstr,"select u_id from t_user where u_tel = '%s' and u_password = '%s';",rq->tel,rq->password );
            lstRes.clear();
            bool res=m_sql->SelectMysql(sqlstr,1,lstRes);
            if(!res)
                std::cout<<"select fail："<<sqlstr<<std::endl;
            if(lstRes.size()!=0){
                int id=stoi(lstRes.front());
                lstRes.pop_front();
                //网盘：创建该人对应的目录 id 命名
                //默认路径
                char pathbuf[_MAX_PATH]="";
                sprintf(pathbuf,"%s%d/",DEF_PATH,id);

                //创建路径
                umask(0);//设置权限掩码
                mkdir(pathbuf,0777);//创建目录
            }


        }
    }

    SendData(clientfd,(char*)&rs,sizeof(rs));
}

//登录
void CLogic::LoginRq(sock_fd clientfd ,char* szbuf,int nlen)
{
    //cout << "clientfd:"<< clientfd << __func__ << endl;
    _DEF_COUT_FUNC_
            //拆包 tel password
            STRU_LOGIN_RQ *rq=(STRU_LOGIN_RQ *)szbuf;
    STRU_LOGIN_RS rs;

    //查密码   根据tel查 id password name
    char sqlstr[1000]="";
    sprintf(sqlstr,"select u_id,u_password,u_name from t_user where u_tel = '%s';",rq->tel);
    list<string>lstRes;
    bool res=m_sql->SelectMysql(sqlstr,3,lstRes);
    if(!res)
        std::cout<<"select fail："<<sqlstr<<std::endl;
    if(lstRes.size()==0){
        //没有
        rs.result=tel_not_exist;
    }else{
        //有
        int id=stoi(lstRes.front());
        lstRes.pop_front();
        string strPassword=lstRes.front();
        lstRes.pop_front();
        string strName=lstRes.front();
        lstRes.pop_front();
        //密码是否一致
        if(strcmp(strPassword.c_str(),rq->password)!=0){
            //不一致 返回
            rs.result=password_error;
        }else{
            //一致
            //检查账号是否已在线（单点登录：一个账号只允许一个程序登入）
            UserInfo* pExistInfo = nullptr;
            if(m_mapIDToUserInfo.find(id, pExistInfo)){
                //账号已在线，拒绝登录
                rs.result = account_online;
                rs.userid = 0;
            }else{
                rs.result=login_success;

                rs.userid=id;
                strcpy(rs.name,strName.c_str());

                //创建用户身份结构
                UserInfo*info=new UserInfo;

                //赋值
                info->name=strName;
                info->userid=id;
                info->cliented=clientfd;

                //写入map
                m_mapIDToUserInfo.insert(id,info);
                //建立clientfd -> userid映射
                m_mapSockToUserID.insert(clientfd, id);

                //通知在线好友：该用户已上线
                NotifyFriendOnline(id, strName);
            }

        }
    }
    SendData( clientfd , (char*)&rs , sizeof (rs) );
}
//处理上传文件头协议
void CLogic::UploadFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_UPLOAD_FILE_RQ *rq=(STRU_UPLOAD_FILE_RQ *)szbuf;

    //是否为秒传todo
    {
        //判断这个文件是否已经上传过
        //根据 md5  state = 1 查数据库 得到id
        //(如果 state 是0 怎么处理? 客户端 给拒绝 或者挂起这个请求 )
        char sqlbuf[1000] = "";
        sprintf( sqlbuf , "select f_id from t_file where f_MD5 = '%s' and f_state = 1;" , rq->md5 );
        list<string> lstRes;
        bool res = m_sql->SelectMysql( sqlbuf , 1 , lstRes );
        if( !res ){
            cout << "select fail:" << sqlbuf << endl; return;
        }
        if( lstRes.size() > 0 ){//已上传 查到了
            int fileid = stoi( lstRes.front() ); lstRes.pop_front();

            //写入用户文件关系 由于有触发器 文件引用计数自动+1
            sprintf( sqlbuf , "insert into t_user_file ( u_id , f_id , f_dir , f_name , f_uploadtime ) values( %d , %d , '%s' , '%s' , '%s' );" , rq->userid , fileid , rq->dir , rq->fileName , rq->time  );

            res = m_sql->UpdataMysql( sqlbuf );
            if( !res ){
                printf( "update fail:%s\n" , sqlbuf );
            }
            //写回复包 客户端收到之后 就更新列表
            STRU_QUICK_UPLOAD_RS rs;
            rs.result = 1;
            rs.timestamp = rq->timestamp;
            rs.userid = rq->userid;
            //发送
            SendData( clientfd , (char*)&rs , sizeof(rs) );
            //返回
            return;
        }
    }
    //不是秒传
    //文件信息创建 打开文件
    FileInfo* info=new FileInfo;
    char strpath[1000]="";
    sprintf(strpath,"%s%d%s%s",DEF_PATH,rq->userid,rq->dir,rq->md5);
    info->absolutePath=strpath; //_DEF_PATH+userid+dir+name-md5
    info->dir=rq->dir;
    info->md5=rq->md5;
    info->name=rq->fileName;
    info->size=rq->size;
    info->time=rq->time;
    info->type=rq->type;

    //使用linux下的 文件io open
    info->fileFd=open(strpath,O_CREAT|O_WRONLY|O_TRUNC,0777);
    if(info->fileFd<0){
        std::cout<<"file open fail"<<std::endl;
    }
    //map存储文件信息
    int64_t user_time=rq->userid*getNumber()+rq->timestamp;
    m_mapTimestampToFileInfo.insert(user_time,info);
    //数据库记录

    //插入文件信息（引用技术0,状态0-》上传完成结束后为1）
    char sqlbuf[1000]="";
    sprintf(sqlbuf,"insert into t_file ( f_size , f_path , f_MD5 , f_count , f_state , f_type )                                                                     values ( %d , '%s' ,'%s' , 0 , 0 , 'file' );",rq->size,strpath,rq->md5);
    bool res=m_sql->UpdataMysql(sqlbuf);
    if(!res){
        printf("update fail:%s\n",sqlbuf);
    }
    //查文件id
    sprintf(sqlbuf,"select f_id from t_file where f_path ='%s' and f_MD5='%s'",strpath,rq->md5);
    list<string>lstRes;
    res=m_sql->SelectMysql(sqlbuf,1,lstRes);
    if(!res){
        printf("Select fail:%s\n",sqlbuf);
    }
    if(lstRes.size()>0){
        info->fid=stoi(lstRes.front());
    }
    lstRes.clear();
    //插入用户文件关系（由于触发器 引用计数-》1）
    sprintf(sqlbuf,"insert into t_user_file ( u_id , f_id , f_dir , f_name , f_uploadtime ) values( %d , %d , '%s' , '%s' , '%s' );",rq->userid,info->fid,rq->dir,rq->fileName,rq->time);
    res=m_sql->UpdataMysql(sqlbuf);
    if(!res){
        printf("update fail:%s\n",sqlbuf);
    }
    //发送写回包
    STRU_UPLOAD_FILE_RS rs;
    rs.fileid=info->fid;
    rs.result=1;
    rs.userid=rq->userid;
    rs.timestamp=rq->timestamp;

    SendData(clientfd,(char*)&rs,sizeof(rs));
}
//处理上传文件内容
void CLogic::FileContentRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_
    //拆包
    STRU_FILE_CONTENT_RQ* rq=(STRU_FILE_CONTENT_RQ*)szbuf;
    //获取文件信息
    int64_t user_time =rq->userid*getNumber()+rq->timestamp;
    FileInfo* info=nullptr;
    if(!m_mapTimestampToFileInfo.find(user_time,info)){
        cout<<"file not found"<<endl;
        return ;
    }
    STRU_FILE_CONTENT_RS rs;
    //写入
    int len=write(info->fileFd,rq->content,rq->len);
    if(len!=rq->len){
        //失败 跳回到读取之前
        rs.result=0;
        lseek(info->fileFd,-1*len,SEEK_CUR);
    }else{
        //成功 更新位置
        rs.result=1;
        info->pos+=len;
        //看是否到达末尾
        if(info->pos>=info->size){
            //是 关闭文件
            close(info->fileFd);
            //回收节点
            m_mapTimestampToFileInfo.erase(user_time);
            delete info;
            info=nullptr;
            //更新数据库 把文件信息打状态更新为1,表示已完成
            char sqlbuf[1000]="";
            sprintf(sqlbuf,"update t_file set f_state = 1 where f_id = %d;",rq->fileid);
            bool res=m_sql->UpdataMysql(sqlbuf);
            if(!res){
                printf("update fail:%s\n",sqlbuf);
            }
        }
    }
    rs.len=rq->len;
    rs.fileid=rq->fileid;
    rs.timestamp=rq->timestamp;
    rs.userid=rq->userid;
    //返回结果
    SendData(clientfd,(char*)&rs,sizeof(rs));
}
//发送文件列表信息
void CLogic::GetFileInfoRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_

    //拆包
    STRU_GET_FILE_INFO_RQ * rq = (STRU_GET_FILE_INFO_RQ *)szbuf;

    //根据 id dir 查表(视图) 获取文件信息
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "select f_id , f_name , f_size , f_uploadtime , f_type from user_file_info where u_id = %d and f_dir = '%s' and f_state = 1;" , rq->userid , rq->dir );

    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 5 , lstRes );
    if(!res ){
        cout << "select fail:"<<sqlbuf <<endl;
        return;
    }
    if( lstRes.size() == 0 ) return;
    int count = lstRes.size() / 5;

    //写回复包
    int packlen =  sizeof(STRU_GET_FILE_INFO_RS) + count*sizeof(STRU_FILE_INFO);
    STRU_GET_FILE_INFO_RS * rs = (STRU_GET_FILE_INFO_RS *)malloc( packlen );

    rs->init();
    rs->count = count;
    strcpy( rs->dir , rq->dir );
    //rs->fileInfo

    for( int i = 0 ; i < count ; ++i)
    {
        int f_id = stoi( lstRes.front() ); lstRes.pop_front();
        string name = lstRes.front() ; lstRes.pop_front();
        int f_size = stoi( lstRes.front() ); lstRes.pop_front();
        string time = lstRes.front() ; lstRes.pop_front();
        string f_type = lstRes.front() ; lstRes.pop_front();

        rs->fileInfo[i].fileid = f_id;
        strcpy( rs->fileInfo[i].fileType , f_type.c_str() ) ;
        strcpy( rs->fileInfo[i].name , name.c_str() );
        strcpy( rs->fileInfo[i].time , time.c_str() );
        rs->fileInfo[i].size = f_size;
    }

    //发送
    SendData( clientfd , (char*)rs , packlen );
    //回收
    free( rs );

}
//处理下载文件请求，发送文件头请求
void CLogic::DownloadFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_DOWNLOAD_FILE_RQ* rq=(STRU_DOWNLOAD_FILE_RQ*)szbuf;

    //查数据库 查什么? f_name , f_path , f_MD5 , f_size
    char sqlbuf[1000] = "";
    sprintf( sqlbuf ,"select f_name , f_path , f_MD5 , f_size from user_file_info where u_id = %d and f_dir = '%s' and f_id = %d", rq->userid , rq->dir , rq->fileid );
    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 4 , lstRes );
    if( !res ){
        cout << "select fail:"<< sqlbuf << endl;
        return;
    }
    //如果没有 返回
    if( lstRes .size() == 0 ) return;

    string strName = lstRes.front(); lstRes.pop_front();
    string strPath = lstRes.front(); lstRes.pop_front();
    string strMD5 = lstRes.front(); lstRes.pop_front();
    int size = stoi( lstRes.front() ); lstRes.pop_front();

    //有 写文件信息
    FileInfo * info = new FileInfo;
    info->absolutePath = strPath;
    info->dir = rq->dir;
    info->fid = rq->fileid;

    info->md5 = strMD5;
    info->name = strName;
    info->size = size ;
    info->type = "file";

    info->fileFd = open( info->absolutePath.c_str() , O_RDONLY );
    if( info->fileFd <= 0 ){
        cout << "file open fail" <<endl;
        return;
    }

    //key求出来
    int64_t user_time = rq->userid* getNumber() + rq->timestamp;
    //存到map里面
    m_mapTimestampToFileInfo.insert( user_time , info);


    //发送文件头请求
    STRU_FILE_HEADER_RQ headrq;
    strcpy( headrq.dir , rq->dir ) ;
    headrq.fileid = rq->fileid ;
    strcpy( headrq.fileName , info->name.c_str() ) ;
    strcpy( headrq.md5, info->md5.c_str() ) ;
    strcpy( headrq.fileType , "file" );
    headrq.size = info->size;
    headrq.timestamp = rq->timestamp ;

    SendData( clientfd , (char*)&headrq , sizeof(headrq) );
}
//处理下载文件夹请求
void CLogic::DownloadFolderRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_DOWNLOAD_FOLDER_RQ* rq = (STRU_DOWNLOAD_FOLDER_RQ*)szbuf;
    //    rq->dir;
    //    rq->fileid;

    //查数据库表 拿到信息 查的属性：
    //f_id , f_name , f_path , f_MD5 , f_size , f_dir , f_type
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "select f_type,f_id , f_name , f_path , f_MD5 , f_size , f_dir from user_file_info where u_id = %d and f_dir = '%s' and f_id = %d;" , rq->userid , rq->dir , rq->fileid );
    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 7 , lstRes);
    if( !res ){
        cout << "select fail:"<<sqlbuf <<endl;
        return;
    }
    if(lstRes.size()==0)return ;
    string type = lstRes.front();lstRes.pop_front();
    int timestamp=rq->timestamp;
    //下载文件夹
    DownloadFolder( rq->userid , rq->timestamp , clientfd , lstRes );

}

void CLogic::DownloadFolder(int userid,int& timestamp,sock_fd clientfd,list<string>&lstRes){
    int fileid=stoi(lstRes.front());lstRes.pop_front();
    string strName = lstRes.front(); lstRes.pop_front();
    string strPath = lstRes.front(); lstRes.pop_front();
    string strMD5 = lstRes.front(); lstRes.pop_front();
    int size = stoi( lstRes.front() ); lstRes.pop_front();
    string dir=lstRes.front();lstRes.pop_front();

    //发送创建文件夹请求
    STRU_FOLDER_HEADER_RQ rq;
    rq.timestamp = ++timestamp; // 时间戳处理
    strcpy( rq.dir , dir.c_str() );
    rq.fileid = fileid;
    strcpy( rq.fileName , strName.c_str() );
    SendData( clientfd , (char*)&rq , sizeof( rq ) );

    //拼接路径
    string newdir = dir + strName + "/";
    //查询 newdir  userid 所有文件信息(包含type)  列表 3个文件  21项
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "select f_type, f_id , f_name , f_path , f_MD5 , f_size , f_dir from user_file_info where u_id = %d and f_dir = '%s';" , userid , newdir.c_str()  );
    list<string> newlstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 7 , newlstRes);
    if( !res ){
        cout << "select fail:"<<sqlbuf <<endl;
        return;
    }
    while( newlstRes.size() != 0 ) {
        string type = newlstRes.front(); newlstRes.pop_front();
        if( type == "file"){
            //如果是文件 下载文件流程
            DownloadFile( userid , timestamp , clientfd, newlstRes );
        }else{
            //如果是文件夹 递归
            DownloadFolder( userid , timestamp , clientfd, newlstRes );
        }
    }
}

void CLogic::DownloadFile(int userid,int& timestamp ,sock_fd clientfd , list<string>&lstRes){
    int fileid=stoi(lstRes.front());lstRes.pop_front();
    string strName = lstRes.front(); lstRes.pop_front();
    string strPath = lstRes.front(); lstRes.pop_front();
    string strMD5 = lstRes.front(); lstRes.pop_front();
    int size = stoi( lstRes.front() ); lstRes.pop_front();
    string dir=lstRes.front();lstRes.pop_front();

    //有 写文件信息
    FileInfo * info = new FileInfo;
    info->absolutePath = strPath;
    info->dir = dir;
    info->fid = fileid;

    info->md5 = strMD5;
    info->name = strName;
    info->size = size ;
    info->type = "file";

    info->fileFd = open( info->absolutePath.c_str() , O_RDONLY );
    if( info->fileFd <= 0 ){
        cout << "file open fail" <<endl;
        return;
    }

    //key求出来
    int64_t user_time = userid* getNumber() + (++timestamp);
    //存到map里面
    m_mapTimestampToFileInfo.insert( user_time , info);


    //发送文件头请求
    STRU_FILE_HEADER_RQ headrq;
    strcpy( headrq.dir , dir.c_str() ) ;
    headrq.fileid = fileid ;
    strcpy( headrq.fileName , info->name.c_str() ) ;
    strcpy( headrq.md5, info->md5.c_str() ) ;
    strcpy( headrq.fileType , "file" );
    headrq.size = info->size;
    headrq.timestamp = timestamp ;

    SendData( clientfd , (char*)&headrq , sizeof(headrq) );
}
//处理文件头回复、发送文件内容请求
void CLogic::FileHeaderRs(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_FILE_HEADER_RS* rs = (STRU_FILE_HEADER_RS*)szbuf;

    //拿到文件信息
    int64_t user_time = rs->userid*getNumber() + rs->timestamp;
    FileInfo* info = nullptr;
    if( !m_mapTimestampToFileInfo.find( user_time , info ) ) return;

    //发文件内容请求
    STRU_FILE_CONTENT_RQ rq;

    //读文件
    rq.len = read( info->fileFd , rq.content , _DEF_BUFFER );
    if(rq.len<0){
        perror("read file error");
        return ;
    }
    rq.fileid = rs->fileid ;
    rq.timestamp = rs->timestamp;
    rq.userid = rs->userid ;

    SendData( clientfd , (char*)&rq , sizeof(rq) );


}
//处理文件内容回复，继续发送文件内容请求
void CLogic::FileContentRs(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_FILE_CONTENT_RS * rs = (STRU_FILE_CONTENT_RS *)szbuf;

    //文件信息结构
    int64_t user_time = rs->userid * getNumber() + rs->timestamp;
    FileInfo* info = nullptr;
    if( !m_mapTimestampToFileInfo.find( user_time , info )) return;

    //判断是否成功
    if( rs->result != 1 ){
        //不成功 跳回去
        lseek( info->fileFd , -1*(rs->len) , SEEK_CUR );
    }else{
        //成功  pos +=len
        info->pos += rs->len;
        //判断是否结束
        if( info->pos >= info->size ){
            //是 关闭文件 回收 退出
            close( info->fileFd );
            m_mapTimestampToFileInfo.erase( user_time);
            delete info;
            info = nullptr;
            return;
        }
    }

    //写文件内容请求
    STRU_FILE_CONTENT_RQ rq;
    //读文件
    rq.len = read( info->fileFd , rq.content , _DEF_BUFFER );
    if( rq.len == 0 ) return;
    if( rq.len < 0 ){
        perror( "read fail");
        return;
    }
    rq.fileid = rs->fileid;
    rq.timestamp = rs->timestamp;
    rq.userid = rs->userid;

    //发送
    SendData( clientfd , (char*)&rq , sizeof(rq) );
}

//处理新建文件夹请求
void CLogic::AddFolderRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    STRU_ADD_FOLDER_RQ * rq = (STRU_ADD_FOLDER_RQ *)szbuf;

    //数据库写表 插入文件信息
    //f_size , f_path , f_count , f_MD5 , f_state ,f_type
    char pathbuf[1000] = "";
    sprintf(pathbuf , "%s%d%s%s", DEF_PATH , rq->userid , rq->dir , rq->fileName );
    // /root/id/dir/name

    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "insert into t_file ( f_size , f_path , f_count , f_MD5 , f_state , f_type ) values ( 0 , '%s', 0 , '?' , 1 , 'folder');", pathbuf );

    bool res = m_sql->UpdataMysql( sqlbuf );
    if(!res){
        cout << "update fail:"<<sqlbuf <<endl;
        return;
    }

    //查询 id
    sprintf( sqlbuf , "select f_id from t_file where f_path = '%s';", pathbuf);
    list<string> lstRes;
    res = m_sql->SelectMysql( sqlbuf , 1 , lstRes );
    if(!res){
        cout << "SelectMysql fail:"<<sqlbuf <<endl;
        return;
    }
    if( lstRes.size() == 0) return;

    int id = stoi( lstRes.front() ); lstRes.pop_front();

    //写入用户文件关系 -- 隐藏 触发器引用计数会+1
    //u_id , f_id ,f_dir ,f_name , f_uploadtime
    sprintf( sqlbuf , "insert into t_user_file ( u_id , f_id ,f_dir ,f_name , f_uploadtime ) values ( %d , %d , '%s' , '%s' , '%s');", rq->userid , id , rq->dir ,rq->fileName , rq->time );
    res = m_sql->UpdataMysql( sqlbuf );
    if(!res){
        cout << "update fail:"<<sqlbuf <<endl;
        return;
    }

    //创建目录
    umask(0);
    mkdir( pathbuf , 0777 );

    //回复
    STRU_ADD_FOLDER_RS rs;
    rs.result = 1;
    rs.timestamp = rq->timestamp;
    rs.userid = rq->userid;
    //发送
    SendData( clientfd , (char*)&rs , sizeof(rs) );

}
//处理分享文件请求
void CLogic::ShareFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_SHARE_FILE_RQ *rq = (STRU_SHARE_FILE_RQ *)szbuf;

    //随机生成分享链接
    //分享码规则  9位分享码
    int link = 0;
    do{
        link = 1 + random()%9 ;  // 随机出 1-9
        link *= 100000000;
        link += random() % 100000000;
        //去重  查链接是否已经存在
        char sqlbuf[1000] = "";
        sprintf( sqlbuf , "select s_link from t_user_file where s_link = %d;" , link );
        list<string> lstRes;
        bool res = m_sql->SelectMysql( sqlbuf , 1, lstRes ) ;
        if( !res ){
            cout << "select fail " << sqlbuf <<endl;return;
        }
        if( lstRes.size() > 0 ) {
            link = 0;
        }
    }while( link == 0 );

    //遍历 所有文件 ，将其分享链接设置
    int itemCount = rq->itemCount;
    for( int i = 0 ; i < itemCount ; ++i ){
        ShareItem( rq->userid , rq->fileidArray[i] , rq->dir , rq->shareTime , link );
    }

    //写回复
    STRU_SHARE_FILE_RS rs;
    rs.result = 1;
    SendData( clientfd , (char*)&rs , sizeof(rs) );
}

//获取个人分享的所有文件信息
void CLogic::MyShareRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_MY_SHARE_RQ * rq = (STRU_MY_SHARE_RQ *)szbuf;
    //rq->userid;
    //根据id 查询 获得分享文件列表
    //查的内容 f_name f_size s_linkTime s_link
    /*select f_name ,f_size, s_linkTime ,s_link from user_file_info where u_id = 6 and s_link is not null  and s_linkTime is not null;*/
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "select f_name ,f_size, s_linkTime ,s_link from user_file_info where u_id = %d and s_link is not null  and s_linkTime is not null;" , rq->userid );
    list<string> lst;
    bool res = m_sql->SelectMysql( sqlbuf , 4 , lst );
    if(!res ) {
        cout << "select fail:"<<sqlbuf <<endl; return;
    }

    int count = lst.size();
    if( (count/4 == 0 ) || ( count %4 != 0) ) return;
    count /= 4;

    //写回复
    int packlen = sizeof( STRU_MY_SHARE_RS ) + count* sizeof( STRU_MY_SHARE_FILE );
    STRU_MY_SHARE_RS *rs = (STRU_MY_SHARE_RS *)malloc(packlen);
    rs->init();
    rs->itemCount = count;
    for( int i = 0 ; i < count ; ++i){
        string name = lst.front(); lst.pop_front();
        int size = stoi( lst.front()); lst.pop_front();
        string time =lst.front(); lst.pop_front();
        int link = stoi(lst.front()); lst.pop_front();

        strcpy( rs->items[i].name , name.c_str() );
        rs->items[i].size = size;
        strcpy( rs->items[i].time , time.c_str() );
        rs->items[i].shareLink = link;
    }

    //发送
    SendData( clientfd , (char*)rs , packlen );
    free(rs);
}
//分享一个文件
void CLogic::ShareItem(int userid, int fileid, string dir, string time, int link)
{
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "update t_user_file set s_link = '%d' , s_linkTime = '%s' where u_id = %d and f_id = %d and f_dir = '%s';" , link , time.c_str() , userid , fileid , dir.c_str()  );

    bool res = m_sql->UpdataMysql( sqlbuf ) ;
    if( !res ){
        cout << "UpdataMysql fail " << sqlbuf <<endl;
        return;
    }
}

//获取分享添加到目录
void CLogic::GetShareRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_GET_SHARE_RQ * rq = (STRU_GET_SHARE_RQ *)szbuf;

    //根据分享码 查询到一系列文件
    //查询属性: f_id  f_name f_dir(分享人的) f_type u_id(分享人的)
    /*select f_id , f_name, f_dir , f_type ,u_id from user_file_info where s_link = 181315416;*/
    char sqlbuf[1000] = "";
    sprintf( sqlbuf, "select f_id , f_name , f_dir , f_type ,u_id from user_file_info where s_link = %d;", rq->shareLink );

    list<string> lst;
    bool res = m_sql->SelectMysql( sqlbuf, 5, lst );
    if(!res) {
        cout << "select fail : " << sqlbuf << endl;
        return;
    }

    STRU_GET_SHARE_RS rs;
    if( lst.size() == 0 ){
        rs.result = 0;
        SendData( clientfd , (char*)&rs , sizeof(rs));
        return;
    }

    rs.result = 1;
    if( lst.size() % 5 != 0 ) return;

    //遍历文件列表
    while( lst.size() != 0 ){
        int fileid = stoi( lst.front() ); lst.pop_front();
        string name = lst.front(); lst.pop_front();
        string fromdir = lst.front(); lst.pop_front();
        string type = lst.front(); lst.pop_front();
        int fromuserid = stoi( lst.front() ); lst.pop_front();

        if( type == "file" ){
            //如果是文件
            //插入信息到 用户文件关系表
            GetShareByFile(rq->userid,fileid,rq->dir,name,rq->time);
        } else {
            //是文件夹
                //插入信息到 用户文件关系表
                //拼接路径 获取人目录 /->/06/   分享人的目录 /->/06/
                //根据新路径 在分享人那边查询 文件夹下的文件
                //遍历列表 --> 递归
            GetShareByFolder(rq->userid,fileid,rq->dir,name,rq->time,fromuserid,fromdir);
        }
    }

    //写回复包
    strcpy( rs.dir , rq->dir );
    //发送
    SendData( clientfd , (char*)&rs , sizeof(rs) );
}

void CLogic::GetShareByFile( int userid, int fileid , string dir , string name , string time )
{
    cout<< __func__ << endl;
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "insert into t_user_file ( u_id , f_id , f_dir , f_name , f_uploadtime ) values( %d , %d , '%s' , '%s' , '%s' );", userid , fileid, dir.c_str() , name.c_str() , time.c_str() );

    bool res = m_sql->UpdataMysql( sqlbuf );
    if( !res ){
        printf( "update fail:%s\n" , sqlbuf );
    }
}

void CLogic::GetShareByFolder( int userid, int fileid , string dir , string name , string time ,int fromuserid,string fromdir)
{
    //是文件夹
        //插入信息到 用户文件关系表
        GetShareByFile(userid, fileid ,dir , name , time );
        //拼接路径
        //获取人目录 /->/06/
        string newdir = dir + name + "/";
        //分享人的目录 /->/06/
        string newfromdir = fromdir + name + "/";

        //根据新路径 在分享人那边查询 文件夹下的文件
        char sqlbuf[1000] = "";
        sprintf( sqlbuf, "select f_id , f_name , f_type from user_file_info where u_id = %d and f_dir = '%s';", fromuserid , newfromdir.c_str() );
        list<string> lst;
        bool res = m_sql->SelectMysql( sqlbuf , 3 , lst );
        if(!res) {
            cout << "select fail :" << sqlbuf << endl;
            return;
        }

        //遍历列表
        while( lst.size() != 0 ){
            int fileid = stoi( lst.front() ); lst.pop_front();
            string name = lst.front(); lst.pop_front();
            string type = lst.front(); lst.pop_front();

            if( type == "file" ){
                //是文件
                GetShareByFile( userid , fileid , newdir , name , time );
            } else {
                //是文件夹 ->递归
                GetShareByFolder( userid , fileid , newdir , name , time , fromuserid , newfromdir );
            }
        }
}

//处理删除文件请求
void CLogic::DeleteFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_DELETE_FILE_RQ * rq = (STRU_DELETE_FILE_RQ *)szbuf;
    //id列表
    for( int i = 0 ; i < rq->fileCount ; ++i ){
        int fileid = rq->fileidArray[i];
        //删除每一项
        DeleteOneItem( rq->userid , fileid , rq->dir );
    }
    //写回复
    STRU_DELETE_FILE_RS rs;
    rs.result = 1;
    strcpy( rs.dir , rq->dir );

    SendData( clientfd , (char*)&rs , sizeof(rs) );
}

//在数据库中查找相应信息
void CLogic::DeleteOneItem(int userid,int fileid,string dir){
    cout<<__func__<<endl;
    //删除文件需要 u_id f_dir f_id
    //需要知道到底是什么类型   type   name   path
    //再次查询 id 看能不能找到数据库记录 ，如果不能 ，删除本地文件
    char sqlbuf[1000] = "";
    sprintf( sqlbuf, "select f_type , f_name , f_path from user_file_info where u_id = %d and f_id = %d and f_dir = '%s';", userid , fileid , dir.c_str() );
    list<string> lst;
    bool res = m_sql->SelectMysql( sqlbuf , 3 , lst );
    if(!res)
    {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }
    if( lst.size() == 0 ) return;
    string type = lst.front(); lst.pop_front();
    string name = lst.front(); lst.pop_front();
    string path = lst.front(); lst.pop_front();
    if( type == "file" ){
        DeleteFile( userid , fileid , dir , path );
    }else{
        DeleteFolder( userid , fileid , dir , name );
    }
}

//在数据库中删除文件数据,在liunx中删除文件
void CLogic::DeleteFile(int userid,int fileid,string dir,string path){
    cout<<__func__<<endl;
    //删除用户文件对应的关系
    char sqlbuf[1000] = "";
    sprintf( sqlbuf, "delete from t_user_file where u_id = %d and f_id = %d and f_dir = '%s';", userid, fileid, dir.c_str() );
    bool res = m_sql->UpdataMysql( sqlbuf );
    if(!res)
    {
        cout << "delete fail:" << sqlbuf << endl;
        return;
    }

    //再次查询 id 看能不能找到数据库记录，如果不能，删除本地文件
    sprintf( sqlbuf, "select f_id from t_file where f_id = %d", fileid );

    list<string> lst;
    res = m_sql->SelectMysql( sqlbuf, 1, lst );
    if(!res)
    {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }

    if( lst.size() == 0 ){
        unlink( path.c_str() ); // 文件io 删除文件
    }
}

//在数据库中删除文件数据，在linux中删除文件夹
void CLogic::DeleteFolder(int userid,int fileid,string dir,string name){
    cout<<__func__<<endl;
    //删除用户文件对应的关系 u_id f_dir f_id
    char sqlbuf[1000] = "";
    sprintf( sqlbuf, "delete from t_user_file where u_id = %d and f_id = %d and f_dir = '%s';", userid, fileid, dir.c_str() );
    bool res = m_sql->UpdataMysql( sqlbuf );
    if(!res)
    {
        cout << "delete fail:" << sqlbuf << endl;
        return;
    }

    //拼接新路径
    string newdir = dir + name + "/";

    //查表 根据路径查表 得到列表 f_type f_id name path
    sprintf( sqlbuf, "select f_type, f_id, f_name, f_path from user_file_info where u_id = %d and f_dir = '%s';", userid, newdir.c_str() );
    list<string> lst;
    res = m_sql->SelectMysql( sqlbuf, 4, lst );
    if(!res)
    {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }

    while( lst.size() != 0 )
    {
        //循环
        string type = lst.front(); lst.pop_front();
        int fileid = stoi( lst.front() ); lst.pop_front();
        string name = lst.front(); lst.pop_front();
        string path = lst.front(); lst.pop_front();

        if( type == "file" )
            //如果是文件
            DeleteFile( userid, fileid, newdir, path );
        else
            //如果是文件夹
            DeleteFolder( userid, fileid, newdir, name );
    }
}

//处理下载续传请求
void CLogic::ContinueDownloadRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_CONTINUE_DOWNLOAD_RQ * rq = (STRU_CONTINUE_DOWNLOAD_RQ *)szbuf;

    //看是否存在 文件信息
    int64_t user_time = rq->userid*getNumber() + rq->timestamp;
    FileInfo * info = nullptr;
    if( !m_mapTimestampToFileInfo.find(user_time , info) )
    {
        //没有 创建文件信息 --由查表而来 添加到map
        info = new FileInfo;
        ////查数据库 查什么? f_name , f_path , f_MD5 , f_size
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select f_name , f_path , f_MD5 , f_size from user_file_info where u_id = %d and f_dir = '%s' and f_id = %d", rq->userid , rq->dir , rq->fileid);
        list<string> lstRes;
        bool res = m_sql->SelectMysql( sqlbuf , 4 , lstRes );
        if( !res ){
            cout << "select fail:" << sqlbuf << endl;
            return;
        }

        //如果没有信息 返回
        if( lstRes.size() == 0 ) return;

        string strName = lstRes.front(); lstRes.pop_front();
        string strPath = lstRes.front(); lstRes.pop_front();
        string strMD5 = lstRes.front(); lstRes.pop_front();
        int size = stoi( lstRes.front() ); lstRes.pop_front();

        ////有 写文件信息
        info->absolutePath = strPath;
        info->dir = rq->dir;
        info->fid = rq->fileid;
        info->md5 = strMD5;
        info->name = strName;
        info->size = size ;
        info->type = "file";

        info->fileFd = open( info->absolutePath.c_str() , O_RDONLY );
        if( info->fileFd <= 0 ){
            cout << "file open fail" <<endl;
            return;
        }

        m_mapTimestampToFileInfo.insert( user_time , info );
    }

    //现在有信息了
    //文件指针跳转 pos位置 同步pos
    lseek( info->fileFd , rq->pos , SEEK_SET ); //SET是起始位置
    info->pos = rq->pos;

    //读文件块 发送文件块请求
    STRU_FILE_CONTENT_RQ contentRq;
    contentRq.fileid = rq->fileid;
    contentRq.timestamp = rq->timestamp;
    contentRq.userid = rq->userid;
    contentRq.len = read( info->fileFd , contentRq.content , _DEF_BUFFER );
    SendData( clientfd , (char*)&contentRq , sizeof(contentRq) );
}

//处理上传续传请求
void CLogic::ContinueUploadRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_CONTINUE_UPLOAD_RQ* rq = (STRU_CONTINUE_UPLOAD_RQ*)szbuf;

    int64_t user_time = rq->userid*getNumber() + rq->timestamp;
    //需要看map中是否存在
    FileInfo* info = nullptr;
    if( !m_mapTimestampToFileInfo.find( user_time , info ) )
    {//不存在 创建
        info = new FileInfo;
        info->dir = rq->dir;
        info->fid = rq->fileid;
        info->type = "file";

        //查表 获取信息 查4列 分别是 f_path, f_md5, f_name, f_size
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select f_name, f_path, f_size, f_MD5 from user_file_info where u_id = %d and f_id = %d and f_dir='%s' and f_state = 0;" , rq->userid , rq->fileid , rq->dir);
        list<string> lst;
        bool res = m_sql->SelectMysql(sqlbuf , 4 , lst);
        if( !res ){
            cout << "select fail:"<<sqlbuf <<endl;return;
        }
        if( lst.size() == 0 ) return;
        info->name = lst.front();lst.pop_front();
        info->absolutePath = lst.front();lst.pop_front();
        info->size = stoi( lst.front());lst.pop_front();
        info->md5 = lst.front();lst.pop_front();

        //给info赋值 然后打开文件 info 加到map中
        info->fileFd = open( info->absolutePath.c_str() , O_WRONLY);
        if( info->fileFd <= 0 ){
            cout << "file open fail:" << errno << endl;
            return;
        }
        m_mapTimestampToFileInfo.insert( user_time , info );
    }
    //现在已经有这个信息了 lseek 跳转并读取文件当前写的位置(文件末尾) 更新pos
    info->pos = lseek( info->fileFd , 0 , SEEK_END );

    //写回复 返回
    STRU_CONTINUE_UPLOAD_RS rs;
    rs.fileid = rq->fileid;
    rs.pos = info->pos;
    rs.timestamp = rq->timestamp;

    SendData( clientfd , (char*)&rs , sizeof(rs) );
}

//发送上传文件pos
void CLogic::GetUploadPosRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_GETUPLOADPOS_RQ *rq=(STRU_GETUPLOADPOS_RQ*)szbuf;
    char strpath[1000]="";
    sprintf(strpath,"%s%d%s%s",DEF_PATH,rq->userid,rq->dir,rq->f_md5);
    int fd = open( strpath , O_RDONLY);
    STRU_GETUPLOADPOS_RS rs;
    rs.pos=lseek(fd , 0 , SEEK_END );
    rs.fileid=rq->fileid;
    rs.timestamp=rq->timestamp;
    SendData( clientfd , (char*)&rs , sizeof(rs) );
}

/************** 聊天功能实现 *********************/

//辅助：从JSON字符串中提取字符串字段值（简单实现）
string CLogic::JsonGetString(const string& json, const string& key)
{
    //查找 "key":"value" 模式
    string pattern = "\"" + key + "\":\"";
    size_t pos = json.find(pattern);
    if(pos == string::npos) return "";
    pos += pattern.length();
    size_t endPos = json.find("\"", pos);
    if(endPos == string::npos) return "";
    return json.substr(pos, endPos - pos);
}

//辅助：从JSON字符串中提取整数字段值
int CLogic::JsonGetInt(const string& json, const string& key)
{
    //查找 "key":value 模式 (value为数字)
    string pattern = "\"" + key + "\":";
    size_t pos = json.find(pattern);
    if(pos == string::npos) return 0;
    pos += pattern.length();
    //跳过空格
    while(pos < json.length() && json[pos] == ' ') pos++;
    string numStr;
    while(pos < json.length() && (json[pos] >= '0' && json[pos] <= '9' || json[pos] == '-')){
        numStr += json[pos];
        pos++;
    }
    if(numStr.empty()) return 0;
    return stoi(numStr);
}

//辅助：发送JSON数据包（PackType + JSON字符串）
void CLogic::SendJsonData(sock_fd clientfd, int packType, const string& jsonStr)
{
    int jsonLen = jsonStr.length();
    int totalLen = sizeof(PackType) + jsonLen;
    char* buf = new char[totalLen];
    *(PackType*)buf = packType;
    memcpy(buf + sizeof(PackType), jsonStr.c_str(), jsonLen);
    SendData(clientfd, buf, totalLen);
    delete[] buf;
}

//获取好友列表
//请求JSON: {"userid":1}
//回复JSON: {"result":1,"friends":[{"id":2,"name":"xxx","online":1},...]}
void CLogic::GetFriendListRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //szbuf中前4字节是PackType，后面是JSON字符串
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");

    char sqlbuf[1000] = "";
    //查好友表，获取好友id
    sprintf(sqlbuf, "SELECT f_friendid FROM t_friend WHERE u_id = %d;", userid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 1, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_GET_FRIEND_LIST_RS, "{\"result\":0}");
        return;
    }

    //构建好友列表JSON
    string rsJson = "{\"result\":1,\"friends\":[";
    bool first = true;
    for(auto it = lst.begin(); it != lst.end(); ++it){
        int friendid = stoi(*it);
        //查好友名字
        sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", friendid);
        list<string> nameLst;
        m_sql->SelectMysql(sqlbuf, 1, nameLst);
        string friendName = nameLst.empty() ? "unknown" : nameLst.front();

        //判断是否在线
        UserInfo* pInfo = nullptr;
        int online = 0;
        if(m_mapIDToUserInfo.find(friendid, pInfo) && pInfo != nullptr){
            online = 1;
        }

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"id\":" + to_string(friendid) + ",\"name\":\"" + friendName + "\",\"online\":" + to_string(online) + "}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_FRIEND_LIST_RS, rsJson);
}

//搜索用户（用于添加好友）
//请求JSON: {"userid":1,"keyword":"xxx"}
//回复JSON: {"result":1,"users":[{"id":3,"name":"yyy"},...]}
void CLogic::SearchUserRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    string keyword = JsonGetString(jsonStr, "keyword");

    char sqlbuf[1000] = "";
    //按名字模糊搜索，排除自己
    sprintf(sqlbuf, "SELECT u_id, u_name FROM t_user WHERE u_name LIKE '%%%s%%' AND u_id != %d;", keyword.c_str(), userid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 2, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_SEARCH_USER_RS, "{\"result\":0}");
        return;
    }

    string rsJson = "{\"result\":1,\"users\":[";
    int count = lst.size() / 2;
    bool first = true;
    for(int i = 0; i < count; ++i){
        int uid = stoi(lst.front()); lst.pop_front();
        string uname = lst.front(); lst.pop_front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"id\":" + to_string(uid) + ",\"name\":\"" + uname + "\"}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_SEARCH_USER_RS, rsJson);
}

//添加好友
//请求JSON: {"userid":1,"friendid":2}
//回复JSON: {"result":1,"friendid":2,"friendname":"xxx"}
void CLogic::AddFriendRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    int friendid = JsonGetInt(jsonStr, "friendid");

    //检查是否已经是好友
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT f_friendid FROM t_friend WHERE u_id = %d AND f_friendid = %d;", userid, friendid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(lst.size() > 0){
        SendJsonData(clientfd, _DEF_PACK_ADD_FRIEND_RS, "{\"result\":0,\"msg\":\"already friends\"}");
        return;
    }

    //双向添加好友关系
    sprintf(sqlbuf, "INSERT INTO t_friend(u_id, f_friendid) VALUES(%d, %d);", userid, friendid);
    bool res = m_sql->UpdataMysql(sqlbuf);
    if(!res){
        SendJsonData(clientfd, _DEF_PACK_ADD_FRIEND_RS, "{\"result\":0,\"msg\":\"add failed\"}");
        return;
    }
    sprintf(sqlbuf, "INSERT INTO t_friend(u_id, f_friendid) VALUES(%d, %d);", friendid, userid);
    m_sql->UpdataMysql(sqlbuf);

    //获取好友名字
    sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", friendid);
    lst.clear();
    m_sql->SelectMysql(sqlbuf, 1, lst);
    string friendName = lst.empty() ? "unknown" : lst.front();

    string rsJson = "{\"result\":1,\"friendid\":" + to_string(friendid) + ",\"friendname\":\"" + friendName + "\"}";
    SendJsonData(clientfd, _DEF_PACK_ADD_FRIEND_RS, rsJson);

    //如果对方在线，也通知对方
    UserInfo* pInfo = nullptr;
    if(m_mapIDToUserInfo.find(friendid, pInfo) && pInfo != nullptr){
        //获取自己的名字
        sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", userid);
        lst.clear();
        m_sql->SelectMysql(sqlbuf, 1, lst);
        string myName = lst.empty() ? "unknown" : lst.front();

        string notifyJson = "{\"result\":1,\"friendid\":" + to_string(userid) + ",\"friendname\":\"" + myName + "\"}";
        SendJsonData(pInfo->cliented, _DEF_PACK_ADD_FRIEND_RS, notifyJson);
    }
}

//聊天消息
//请求JSON: {"fromid":1,"toid":2,"content":"hello","time":"2025-01-01 12:00:00"}
//  content为普通文本或文件消息格式：[FILE]fileId|fileName|fileSize|fileDir|fileFromUserId
//回复JSON: {"result":1,"toid":2} (发送确认)
//  文件消息验证失败时: {"result":0,"toid":2,"msg":"file not found"}
//通知JSON: {"fromid":1,"fromname":"xxx","content":"hello","time":"2025-01-01 12:00:00","isfile":0} (推送给对方)
//  文件消息时 isfile=1
void CLogic::ChatMsgRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int fromid = JsonGetInt(jsonStr, "fromid");
    int toid = JsonGetInt(jsonStr, "toid");
    string content = JsonGetString(jsonStr, "content");
    string time = JsonGetString(jsonStr, "time");

    //检查是否为文件消息
    bool isFileMsg = (content.size() > 6 && content.substr(0, 6) == "[FILE]");
    if(isFileMsg){
        //解析文件消息：[FILE]fileId|fileName|fileSize|fileDir|fileFromUserId
        string fileData = content.substr(6);
        int pos1 = fileData.find('|');
        if(pos1 != string::npos){
            int fileId = stoi(fileData.substr(0, pos1));
            //验证文件是否存在且属于发送者
            char sqlbuf[1000] = "";
            sprintf(sqlbuf, "SELECT f_id FROM t_file WHERE f_id = %d AND f_state = 1;", fileId);
            list<string> lst;
            bool res = m_sql->SelectMysql(sqlbuf, 1, lst);
            if(!res || lst.empty()){
                //文件不存在或已删除，拒绝发送
                string rsJson = "{\"result\":0,\"toid\":" + to_string(toid) + ",\"msg\":\"file not found\"}";
                SendJsonData(clientfd, _DEF_PACK_CHAT_MSG_RS, rsJson);
                return;
            }
        }
    }

    //获取发送者名字
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fromid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    string fromName = lst.empty() ? "unknown" : lst.front();

    //查找接收者是否在线
    UserInfo* pInfo = nullptr;
    bool isOnline = m_mapIDToUserInfo.find(toid, pInfo) && pInfo != nullptr;

    //无论对方是否在线，都存入聊天记录表（用于历史消息查询）
    sprintf(sqlbuf, "INSERT INTO t_chat_msg(from_id, to_id, m_content, m_time, is_group) VALUES(%d, %d, '%s', '%s', 0);",
            fromid, toid, content.c_str(), time.c_str());
    m_sql->UpdataMysql(sqlbuf);

    if(isOnline){
        //在线：直接推送消息给对方，附带 isfile 标识
        string notifyJson = "{\"fromid\":" + to_string(fromid) + ",\"fromname\":\"" + fromName + "\",\"content\":\"" + content + "\",\"time\":\"" + time + "\",\"isfile\":" + string(isFileMsg ? "1" : "0") + "}";
        SendJsonData(pInfo->cliented, _DEF_PACK_CHAT_MSG_NOTIFY, notifyJson);
    } else {
        //离线：存入离线消息表
        sprintf(sqlbuf, "INSERT INTO t_offline_msg(from_id, to_id, m_content, m_time) VALUES(%d, %d, '%s', '%s');",
                fromid, toid, content.c_str(), time.c_str());
        m_sql->UpdataMysql(sqlbuf);
    }

    //回复发送者：发送成功
    string rsJson = "{\"result\":1,\"toid\":" + to_string(toid) + "}";
    SendJsonData(clientfd, _DEF_PACK_CHAT_MSG_RS, rsJson);
}

//获取离线消息
//请求JSON: {"userid":1}
//回复JSON: {"result":1,"messages":[{"fromid":2,"fromname":"xxx","content":"hello","time":"2025-01-01 12:00:00"},...]}
void CLogic::GetOfflineMsgRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");

    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT from_id, m_content, m_time FROM t_offline_msg WHERE to_id = %d ORDER BY m_time ASC;", userid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 3, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_GET_OFFLINE_MSG_RS, "{\"result\":0}");
        return;
    }

    string rsJson = "{\"result\":1,\"messages\":[";
    int count = lst.size() / 3;
    bool first = true;
    for(int i = 0; i < count; ++i){
        int fromid = stoi(lst.front()); lst.pop_front();
        string content = lst.front(); lst.pop_front();
        string time = lst.front(); lst.pop_front();

        //获取发送者名字
        sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fromid);
        list<string> nameLst;
        m_sql->SelectMysql(sqlbuf, 1, nameLst);
        string fromName = nameLst.empty() ? "unknown" : nameLst.front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"fromid\":" + to_string(fromid) + ",\"fromname\":\"" + fromName + "\",\"content\":\"" + content + "\",\"time\":\"" + time + "\"}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_OFFLINE_MSG_RS, rsJson);

    //删除已读取的离线消息
    sprintf(sqlbuf, "DELETE FROM t_offline_msg WHERE to_id = %d;", userid);
    m_sql->UpdataMysql(sqlbuf);
}

//好友上线通知：登录成功后调用，通知该用户的所有在线好友
void CLogic::NotifyFriendOnline(int userid, const string& name)
{
    //查找该用户的所有好友
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT f_friendid FROM t_friend WHERE u_id = %d;", userid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);

    string notifyJson = "{\"userid\":" + to_string(userid) + ",\"name\":\"" + name + "\"}";

    for(auto it = lst.begin(); it != lst.end(); ++it){
        int friendid = stoi(*it);
        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(friendid, pInfo) && pInfo != nullptr){
            //好友在线，发送上线通知
            SendJsonData(pInfo->cliented, _DEF_PACK_FRIEND_ONLINE_NOTIFY, notifyJson);
        }
    }
}

//好友下线通知：断开连接时调用，通知该用户的所有在线好友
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

//处理连接断开：根据clientfd查找用户，通知好友下线，清理用户信息
void CLogic::DealDisconnect(sock_fd clientfd)
{
    int userid = -1;
    if(m_mapSockToUserID.find(clientfd, userid) && userid >= 0){
        //通知在线好友下线
        NotifyFriendOffline(userid);
        //清理用户信息
        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(userid, pInfo) && pInfo != nullptr){
            cout << "user offline:" << userid << " " << pInfo->name << endl;
            delete pInfo;
            m_mapIDToUserInfo.erase(userid);
        }
        m_mapSockToUserID.erase(clientfd);
    }
}

/************** 群聊功能实现 *********************/

//创建群
//请求JSON: {"userid":1,"groupname":"xxx"}
//回复JSON: {"result":1,"groupid":1,"groupname":"xxx"}
void CLogic::CreateGroupRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    string groupname = JsonGetString(jsonStr, "groupname");
    string time = JsonGetString(jsonStr, "time");

    //创建群
    char sqlbuf[2000] = "";
    sprintf(sqlbuf, "INSERT INTO t_group(g_name, g_creator_id, g_create_time) VALUES('%s', %d, '%s');",
            groupname.c_str(), userid, time.c_str());
    bool res = m_sql->UpdataMysql(sqlbuf);
    if(!res){
        SendJsonData(clientfd, _DEF_PACK_CREATE_GROUP_RS, "{\"result\":0,\"msg\":\"create group failed\"}");
        return;
    }

    //获取自增群ID
    sprintf(sqlbuf, "SELECT LAST_INSERT_ID();");
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(lst.empty()){
        SendJsonData(clientfd, _DEF_PACK_CREATE_GROUP_RS, "{\"result\":0,\"msg\":\"get group id failed\"}");
        return;
    }
    int groupid = stoi(lst.front());

    //将创建者加入群成员（角色2=创建者）
    sprintf(sqlbuf, "INSERT INTO t_group_member(g_id, u_id, g_role) VALUES(%d, %d, 2);", groupid, userid);
    m_sql->UpdataMysql(sqlbuf);

    string rsJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + ",\"groupname\":\"" + groupname + "\"}";
    SendJsonData(clientfd, _DEF_PACK_CREATE_GROUP_RS, rsJson);
}

//获取群列表
//请求JSON: {"userid":1}
//回复JSON: {"result":1,"groups":[{"groupid":1,"groupname":"xxx","creatorid":1},...]}
void CLogic::GetGroupListRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");

    //查询该用户加入的所有群
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT t_group.g_id, t_group.g_name, t_group.g_creator_id "
            "FROM t_group INNER JOIN t_group_member ON t_group.g_id = t_group_member.g_id "
            "WHERE t_group_member.u_id = %d;", userid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 3, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_GET_GROUP_LIST_RS, "{\"result\":0}");
        return;
    }

    string rsJson = "{\"result\":1,\"groups\":[";
    int count = lst.size() / 3;
    bool first = true;
    for(int i = 0; i < count; ++i){
        int groupid = stoi(lst.front()); lst.pop_front();
        string groupname = lst.front(); lst.pop_front();
        int creatorid = stoi(lst.front()); lst.pop_front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"groupid\":" + to_string(groupid) + ",\"groupname\":\"" + groupname + "\",\"creatorid\":" + to_string(creatorid) + "}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_GROUP_LIST_RS, rsJson);
}

//添加群成员
//请求JSON: {"userid":1,"groupid":1,"memberid":2}
//回复JSON: {"result":1,"groupid":1,"memberid":2,"membername":"xxx"}
void CLogic::AddGroupMemberRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    int groupid = JsonGetInt(jsonStr, "groupid");
    int memberid = JsonGetInt(jsonStr, "memberid");

    //检查是否已在群中
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT u_id FROM t_group_member WHERE g_id = %d AND u_id = %d;", groupid, memberid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(lst.size() > 0){
        SendJsonData(clientfd, _DEF_PACK_ADD_GROUP_MEMBER_RS, "{\"result\":0,\"msg\":\"already in group\"}");
        return;
    }

    //添加成员
    sprintf(sqlbuf, "INSERT INTO t_group_member(g_id, u_id, g_role) VALUES(%d, %d, 0);", groupid, memberid);
    bool res = m_sql->UpdataMysql(sqlbuf);
    if(!res){
        SendJsonData(clientfd, _DEF_PACK_ADD_GROUP_MEMBER_RS, "{\"result\":0,\"msg\":\"add member failed\"}");
        return;
    }

    //获取被添加成员的名字
    sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", memberid);
    lst.clear();
    m_sql->SelectMysql(sqlbuf, 1, lst);
    string memberName = lst.empty() ? "unknown" : lst.front();

    //获取群名
    sprintf(sqlbuf, "SELECT g_name FROM t_group WHERE g_id = %d;", groupid);
    lst.clear();
    m_sql->SelectMysql(sqlbuf, 1, lst);
    string groupname = lst.empty() ? "unknown" : lst.front();

    //回复请求者
    string rsJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + ",\"memberid\":" + to_string(memberid) + ",\"membername\":\"" + memberName + "\",\"groupname\":\"" + groupname + "\"}";
    SendJsonData(clientfd, _DEF_PACK_ADD_GROUP_MEMBER_RS, rsJson);

    //如果被添加的人在线，通知他
    UserInfo* pInfo = nullptr;
    if(m_mapIDToUserInfo.find(memberid, pInfo) && pInfo != nullptr){
        string notifyJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + ",\"memberid\":" + to_string(memberid) + ",\"membername\":\"" + memberName + "\",\"groupname\":\"" + groupname + "\"}";
        SendJsonData(pInfo->cliented, _DEF_PACK_ADD_GROUP_MEMBER_RS, notifyJson);
    }
}

//群聊消息
//请求JSON: {"fromid":1,"groupid":1,"content":"hello","time":"2025-01-01 12:00:00"}
//  content为普通文本或文件消息格式：[FILE]fileId|fileName|fileSize|fileDir|fileFromUserId
//回复JSON: {"result":1,"groupid":1} (发送确认)
//  文件消息验证失败时: {"result":0,"groupid":1,"msg":"file not found"}
//通知JSON: {"fromid":1,"fromname":"xxx","groupid":1,"content":"hello","time":"...","isfile":0}
//  文件消息时 isfile=1
void CLogic::GroupChatMsgRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int fromid = JsonGetInt(jsonStr, "fromid");
    int groupid = JsonGetInt(jsonStr, "groupid");
    string content = JsonGetString(jsonStr, "content");
    string time = JsonGetString(jsonStr, "time");

    //检查是否为文件消息
    bool isFileMsg = (content.size() > 6 && content.substr(0, 6) == "[FILE]");
    if(isFileMsg){
        //解析文件消息：[FILE]fileId|fileName|fileSize|fileDir|fileFromUserId
        string fileData = content.substr(6);
        int pos1 = fileData.find('|');
        if(pos1 != string::npos){
            int fileId = stoi(fileData.substr(0, pos1));
            //验证文件是否存在
            char sqlbuf[1000] = "";
            sprintf(sqlbuf, "SELECT f_id FROM t_file WHERE f_id = %d AND f_state = 1;", fileId);
            list<string> lst;
            bool res = m_sql->SelectMysql(sqlbuf, 1, lst);
            if(!res || lst.empty()){
                //文件不存在或已删除，拒绝发送
                string rsJson = "{\"result\":0,\"groupid\":" + to_string(groupid) + ",\"msg\":\"file not found\"}";
                SendJsonData(clientfd, _DEF_PACK_GROUP_CHAT_MSG_RS, rsJson);
                return;
            }
        }
    }

    //获取发送者名字
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fromid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    string fromName = lst.empty() ? "unknown" : lst.front();

    //存入聊天记录表（用于历史消息查询）
    char sqlbuf2[2000] = "";
    sprintf(sqlbuf2, "INSERT INTO t_chat_msg(from_id, to_id, m_content, m_time, is_group, g_id) VALUES(%d, 0, '%s', '%s', 1, %d);",
            fromid, content.c_str(), time.c_str(), groupid);
    m_sql->UpdataMysql(sqlbuf2);

    //获取群的所有成员
    sprintf(sqlbuf, "SELECT u_id FROM t_group_member WHERE g_id = %d;", groupid);
    lst.clear();
    m_sql->SelectMysql(sqlbuf, 1, lst);

    //给所有群成员推送消息（除发送者外），附带 isfile 标识
    string notifyJson = "{\"fromid\":" + to_string(fromid) + ",\"fromname\":\"" + fromName + "\",\"groupid\":" + to_string(groupid) + ",\"content\":\"" + content + "\",\"time\":\"" + time + "\",\"isfile\":" + string(isFileMsg ? "1" : "0") + "}";

    vector<int> offlineMembers;
    for(auto it = lst.begin(); it != lst.end(); ++it){
        int memberid = stoi(*it);
        if(memberid == fromid) continue; //跳过发送者自己

        UserInfo* pInfo = nullptr;
        if(m_mapIDToUserInfo.find(memberid, pInfo) && pInfo != nullptr){
            //在线，直接推送
            SendJsonData(pInfo->cliented, _DEF_PACK_GROUP_CHAT_MSG_NOTIFY, notifyJson);
        } else {
            //离线，存入离线消息表
            offlineMembers.push_back(memberid);
        }
    }

    //存储离线消息
    for(int mid : offlineMembers){
        sprintf(sqlbuf, "INSERT INTO t_group_offline_msg(from_id, to_id, g_id, m_content, m_time) VALUES(%d, %d, %d, '%s', '%s');",
                fromid, mid, groupid, content.c_str(), time.c_str());
        m_sql->UpdataMysql(sqlbuf);
    }

    //回复发送者
    string rsJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + "}";
    SendJsonData(clientfd, _DEF_PACK_GROUP_CHAT_MSG_RS, rsJson);
}

//获取群成员列表
//请求JSON: {"userid":1,"groupid":1}
//回复JSON: {"result":1,"groupid":1,"members":[{"userid":1,"username":"xxx","role":2},...]}
void CLogic::GetGroupMembersRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int groupid = JsonGetInt(jsonStr, "groupid");

    //查询群成员
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT t_group_member.u_id, t_user.u_name, t_group_member.g_role "
            "FROM t_group_member INNER JOIN t_user ON t_group_member.u_id = t_user.u_id "
            "WHERE t_group_member.g_id = %d;", groupid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 3, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_GET_GROUP_MEMBERS_RS, "{\"result\":0}");
        return;
    }

    string rsJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + ",\"members\":[";
    int count = lst.size() / 3;
    bool first = true;
    for(int i = 0; i < count; ++i){
        int uid = stoi(lst.front()); lst.pop_front();
        string uname = lst.front(); lst.pop_front();
        int role = stoi(lst.front()); lst.pop_front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"userid\":" + to_string(uid) + ",\"username\":\"" + uname + "\",\"role\":" + to_string(role) + "}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_GROUP_MEMBERS_RS, rsJson);
}

//退群
//请求JSON: {"userid":1,"groupid":1}
//回复JSON: {"result":1,"groupid":1}
void CLogic::LeaveGroupRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    int groupid = JsonGetInt(jsonStr, "groupid");

    //检查是否是群主，群主不能退群（只能解散）
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "SELECT g_role FROM t_group_member WHERE g_id = %d AND u_id = %d;", groupid, userid);
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(lst.empty()){
        SendJsonData(clientfd, _DEF_PACK_LEAVE_GROUP_RS, "{\"result\":0,\"msg\":\"not in group\"}");
        return;
    }
    int role = stoi(lst.front());
    if(role == 2){
        //群主退群 = 解散群，删除所有成员
        sprintf(sqlbuf, "DELETE FROM t_group_member WHERE g_id = %d;", groupid);
        m_sql->UpdataMysql(sqlbuf);
        sprintf(sqlbuf, "DELETE FROM t_group WHERE g_id = %d;", groupid);
        m_sql->UpdataMysql(sqlbuf);
    } else {
        //普通成员退群
        sprintf(sqlbuf, "DELETE FROM t_group_member WHERE g_id = %d AND u_id = %d;", groupid, userid);
        m_sql->UpdataMysql(sqlbuf);
    }

    string rsJson = "{\"result\":1,\"groupid\":" + to_string(groupid) + "}";
    SendJsonData(clientfd, _DEF_PACK_LEAVE_GROUP_RS, rsJson);
}

//获取群离线消息
//请求JSON: {"userid":1}
//回复JSON: {"result":1,"messages":[{"fromid":1,"fromname":"xxx","groupid":1,"content":"hello","time":"2025-01-01 12:00:00"},...]}
void CLogic::GetGroupOfflineMsgRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");

    //查询该用户的所有群离线消息
    char sqlbuf[2000] = "";
    sprintf(sqlbuf, "SELECT from_id, g_id, m_content, m_time FROM t_group_offline_msg WHERE to_id = %d ORDER BY m_time ASC;", userid);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 4, lst);
    if(!res){
        cout << "select fail:" << sqlbuf << endl;
        SendJsonData(clientfd, _DEF_PACK_GET_GROUP_OFFLINE_MSG_RS, "{\"result\":0}");
        return;
    }

    string rsJson = "{\"result\":1,\"messages\":[";
    int count = lst.size() / 4;
    bool first = true;
    for(int i = 0; i < count; ++i){
        int fromid = stoi(lst.front()); lst.pop_front();
        int groupid = stoi(lst.front()); lst.pop_front();
        string content = lst.front(); lst.pop_front();
        string time = lst.front(); lst.pop_front();

        //获取发送者名字
        sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fromid);
        list<string> nameLst;
        m_sql->SelectMysql(sqlbuf, 1, nameLst);
        string fromName = nameLst.empty() ? "unknown" : nameLst.front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"fromid\":" + to_string(fromid) + ",\"fromname\":\"" + fromName + "\",\"groupid\":" + to_string(groupid) + ",\"content\":\"" + content + "\",\"time\":\"" + time + "\"}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_GROUP_OFFLINE_MSG_RS, rsJson);

    //删除已读取的群离线消息
    sprintf(sqlbuf, "DELETE FROM t_group_offline_msg WHERE to_id = %d;", userid);
    m_sql->UpdataMysql(sqlbuf);
}

/************** 聊天文件传输功能实现 *********************/

//保存共享文件到我的网盘
//请求JSON: {"userid":1,"fileid":5,"fromuserid":2,"savedir":"/"}
//回复JSON: {"result":1} 或 {"result":0,"msg":"文件不存在"} 等
void CLogic::ChatFileSaveRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    int fileid = JsonGetInt(jsonStr, "fileid");
    int fromuserid = JsonGetInt(jsonStr, "fromuserid");
    string savedir = JsonGetString(jsonStr, "savedir");

    //验证请求者不能保存自己的文件（已经在自己网盘里了）
    if(userid == fromuserid){
        SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"文件已在您的网盘中\"}");
        return;
    }

    //检查是否已经保存过该文件到指定目录
    char sqlbuf[2000] = "";
    sprintf(sqlbuf, "SELECT uf_id FROM t_user_file WHERE u_id = %d AND f_id = %d AND f_dir = '%s' AND f_state = 1;",
            userid, fileid, savedir.c_str());
    list<string> lst;
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(!lst.empty()){
        SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"文件已保存在该目录\"}");
        return;
    }

    //验证源文件在t_file表中是否存在且有效
    sprintf(sqlbuf, "SELECT f_id, f_type FROM t_file WHERE f_id = %d AND f_state = 1;", fileid);
    lst.clear();
    bool res = m_sql->SelectMysql(sqlbuf, 2, lst);
    if(!res || lst.size() < 2){
        SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"文件不存在或已删除\"}");
        return;
    }

    //lst按字段顺序：f_id, f_type
    string fidStr = lst.front(); lst.pop_front();
    string ftype = lst.front(); lst.pop_front();
    int realFileId = stoi(fidStr);

    //验证发送者确实拥有该文件
    sprintf(sqlbuf, "SELECT f_name FROM user_file_info WHERE u_id = %d AND f_id = %d AND f_state = 1 LIMIT 1;",
            fromuserid, fileid);
    lst.clear();
    m_sql->SelectMysql(sqlbuf, 1, lst);
    if(lst.empty()){
        SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"发送者不拥有该文件\"}");
        return;
    }

    //如果文件类型是folder，需要递归处理
    if(ftype == "folder"){
        //获取文件夹信息
        sprintf(sqlbuf, "SELECT f_name, f_dir FROM user_file_info WHERE u_id = %d AND f_id = %d;",
                fromuserid, fileid);
        lst.clear();
        m_sql->SelectMysql(sqlbuf, 2, lst);
        if(lst.size() < 2){
            SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"文件夹信息不存在\"}");
            return;
        }
        string folderName = lst.front(); lst.pop_front();
        string fromDir = lst.front(); lst.pop_front();

        //递归复制文件夹
        GetShareByFolder(userid, fileid, savedir, folderName,
            getCurrentTime(),
            fromuserid, fromDir);
    } else {
        //普通文件 - 获取文件名
        sprintf(sqlbuf, "SELECT f_name FROM user_file_info WHERE u_id = %d AND f_id = %d LIMIT 1;",
                fromuserid, fileid);
        lst.clear();
        m_sql->SelectMysql(sqlbuf, 1, lst);
        string fileName = lst.empty() ? "unknown" : lst.front();

        //检查目标目录下是否已存在同名文件
        sprintf(sqlbuf, "SELECT uf_id FROM t_user_file WHERE u_id = %d AND f_dir = '%s' AND f_name = '%s' AND f_state = 1;",
                userid, savedir.c_str(), fileName.c_str());
        list<string> dupLst;
        m_sql->SelectMysql(sqlbuf, 1, dupLst);
        if(!dupLst.empty()){
            //同名文件已存在，重命名
            fileName = fileName + "_副本";
        }

        //插入用户文件关系（类似GetShareByFile）
        string time = getCurrentTime();
        sprintf(sqlbuf, "INSERT INTO t_user_file (u_id, f_id, f_dir, f_name, f_uploadtime) VALUES(%d, %d, '%s', '%s', '%s');",
                userid, realFileId, savedir.c_str(), fileName.c_str(), time.c_str());
        res = m_sql->UpdataMysql(sqlbuf);
        if(!res){
            SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":0,\"msg\":\"保存失败\"}");
            return;
        }
    }

    SendJsonData(clientfd, _DEF_PACK_CHAT_FILE_SAVE_RS, "{\"result\":1}");
}

//获取网盘目录结构（仅返回文件夹）
//请求JSON: {"userid":1,"dir":"/"}
//回复JSON: {"result":1,"dir":"/","files":[{"fileid":5,"name":"folder1","size":0,"time":"...","type":"folder"},...]}
void CLogic::GetDirListRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    string dir = JsonGetString(jsonStr, "dir");

    //查询指定目录下的文件和文件夹
    char sqlbuf[2000] = "";
    sprintf(sqlbuf, "SELECT f_id, f_name, f_size, f_uploadtime, f_type FROM user_file_info WHERE u_id = %d AND f_dir = '%s' AND f_state = 1;",
            userid, dir.c_str());
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 5, lst);
    if(!res){
        SendJsonData(clientfd, _DEF_PACK_GET_DIR_LIST_RS, "{\"result\":0,\"dir\":\"\"}");
        return;
    }

    int count = lst.size() / 5;
    string rsJson = "{\"result\":1,\"dir\":\"" + dir + "\",\"files\":[";
    bool first = true;
    for(int i = 0; i < count; ++i){
        int fid = stoi(lst.front()); lst.pop_front();
        string name = lst.front(); lst.pop_front();
        int size = stoi(lst.front()); lst.pop_front();
        string time = lst.front(); lst.pop_front();
        string type = lst.front(); lst.pop_front();

        if(!first) rsJson += ",";
        first = false;
        rsJson += "{\"fileid\":" + to_string(fid) + ",\"name\":\"" + name + "\",\"size\":" + to_string(size) + ",\"time\":\"" + time + "\",\"type\":\"" + type + "\"}";
    }
    rsJson += "]}";

    SendJsonData(clientfd, _DEF_PACK_GET_DIR_LIST_RS, rsJson);
}

/************** 聊天历史记录功能实现 *********************/

//获取聊天历史记录
//请求JSON: {"userid":1,"friendid":2,"page":1,"pagesize":20}
//  friendid>0: 私聊历史（查询双方之间的消息）
//  friendid<0: 群聊历史（查询|friendid|群的消息）
//回复JSON: {"result":1,"friendid":2,"messages":[{"fromid":1,"fromname":"xxx","content":"hello","time":"2025-01-01 12:00:00","isgroup":0},...],"hasmore":1}
void CLogic::GetChatHistoryRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    string jsonStr(szbuf + sizeof(PackType), nlen - sizeof(PackType));
    int userid = JsonGetInt(jsonStr, "userid");
    int friendid = JsonGetInt(jsonStr, "friendid");
    int page = JsonGetInt(jsonStr, "page");
    int pagesize = JsonGetInt(jsonStr, "pagesize");

    if(page <= 0) page = 1;
    if(pagesize <= 0) pagesize = 20;
    int offset = (page - 1) * pagesize;

    char sqlbuf[2000] = "";
    string rsJson;

    if(friendid > 0){
        //私聊：查询双方之间的消息（from_id和to_id包含双向）
        //先查总数判断是否还有更多
        sprintf(sqlbuf, "SELECT COUNT(*) FROM t_chat_msg WHERE is_group = 0 AND "
                "((from_id = %d AND to_id = %d) OR (from_id = %d AND to_id = %d));",
                userid, friendid, friendid, userid);
        list<string> cntLst;
        m_sql->SelectMysql(sqlbuf, 1, cntLst);
        int total = cntLst.empty() ? 0 : stoi(cntLst.front());
        bool hasMore = (offset + pagesize) < total;

        //按时间倒序分页查，再在代码里反转顺序，保证返回的消息按时间正序
        sprintf(sqlbuf, "SELECT from_id, to_id, m_content, m_time FROM t_chat_msg WHERE is_group = 0 AND "
                "((from_id = %d AND to_id = %d) OR (from_id = %d AND to_id = %d)) "
                "ORDER BY m_id DESC LIMIT %d OFFSET %d;",
                userid, friendid, friendid, userid, pagesize, offset);
        list<string> lst;
        bool res = m_sql->SelectMysql(sqlbuf, 4, lst);
        if(!res){
            SendJsonData(clientfd, _DEF_PACK_GET_CHAT_HISTORY_RS, "{\"result\":0,\"friendid\":" + to_string(friendid) + "}");
            return;
        }

        //反转顺序，使最早的消息在前
        vector<tuple<int,int,string,string>> rows;
        int count = lst.size() / 4;
        for(int i = 0; i < count; ++i){
            int fid = stoi(lst.front()); lst.pop_front();
            int tid = stoi(lst.front()); lst.pop_front();
            string content = lst.front(); lst.pop_front();
            string time = lst.front(); lst.pop_front();
            rows.emplace_back(fid, tid, content, time);
        }

        rsJson = "{\"result\":1,\"friendid\":" + to_string(friendid) + ",\"messages\":[";
        bool first = true;
        for(auto it = rows.rbegin(); it != rows.rend(); ++it){
            int fid = get<0>(*it);
            int tid = get<1>(*it);
            string content = get<2>(*it);
            string time = get<3>(*it);

            //获取发送者名字
            sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fid);
            list<string> nameLst;
            m_sql->SelectMysql(sqlbuf, 1, nameLst);
            string fromName = nameLst.empty() ? "unknown" : nameLst.front();

            if(!first) rsJson += ",";
            first = false;
            rsJson += "{\"fromid\":" + to_string(fid) + ",\"fromname\":\"" + fromName + "\",\"content\":\"" + content + "\",\"time\":\"" + time + "\",\"isgroup\":0}";
        }
        rsJson += "],\"hasmore\":" + string(hasMore ? "1" : "0") + "}";
    } else {
        //群聊：查询指定群的消息
        int groupid = -friendid;

        sprintf(sqlbuf, "SELECT COUNT(*) FROM t_chat_msg WHERE is_group = 1 AND g_id = %d;", groupid);
        list<string> cntLst;
        m_sql->SelectMysql(sqlbuf, 1, cntLst);
        int total = cntLst.empty() ? 0 : stoi(cntLst.front());
        bool hasMore = (offset + pagesize) < total;

        sprintf(sqlbuf, "SELECT from_id, m_content, m_time FROM t_chat_msg WHERE is_group = 1 AND g_id = %d "
                "ORDER BY m_id DESC LIMIT %d OFFSET %d;",
                groupid, pagesize, offset);
        list<string> lst;
        bool res = m_sql->SelectMysql(sqlbuf, 3, lst);
        if(!res){
            SendJsonData(clientfd, _DEF_PACK_GET_CHAT_HISTORY_RS, "{\"result\":0,\"friendid\":" + to_string(friendid) + "}");
            return;
        }

        vector<tuple<int,string,string>> rows;
        int count = lst.size() / 3;
        for(int i = 0; i < count; ++i){
            int fid = stoi(lst.front()); lst.pop_front();
            string content = lst.front(); lst.pop_front();
            string time = lst.front(); lst.pop_front();
            rows.emplace_back(fid, content, time);
        }

        rsJson = "{\"result\":1,\"friendid\":" + to_string(friendid) + ",\"messages\":[";
        bool first = true;
        for(auto it = rows.rbegin(); it != rows.rend(); ++it){
            int fid = get<0>(*it);
            string content = get<1>(*it);
            string time = get<2>(*it);

            sprintf(sqlbuf, "SELECT u_name FROM t_user WHERE u_id = %d;", fid);
            list<string> nameLst;
            m_sql->SelectMysql(sqlbuf, 1, nameLst);
            string fromName = nameLst.empty() ? "unknown" : nameLst.front();

            if(!first) rsJson += ",";
            first = false;
            rsJson += "{\"fromid\":" + to_string(fid) + ",\"fromname\":\"" + fromName + "\",\"content\":\"" + content + "\",\"time\":\"" + time + "\",\"isgroup\":1,\"groupid\":" + to_string(groupid) + "}";
        }
        rsJson += "],\"hasmore\":" + string(hasMore ? "1" : "0") + "}";
    }

    SendJsonData(clientfd, _DEF_PACK_GET_CHAT_HISTORY_RS, rsJson);
}
