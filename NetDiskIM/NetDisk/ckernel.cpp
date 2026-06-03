#include "ckernel.h"
#include"TcpClientMediator.h"
#include"TcpServerMediator.h"
#include<QDebug>
#include<QMessageBox>
#include<QThread>
#define NetMap(a) m_netPackMap[a-_DEF_PACK_BASE]

void CKernel::setNetPackMap()
{
    memset(m_netPackMap,0,sizeof(PFUN)*_DEF_PACK_COUNT);
    //m_netPackMap[_DEF_PACK_LOGIN_RS-_DEF_PACK_BASE] =&CKernel::slot_dealLoginRs;
    NetMap(_DEF_PACK_REGISTER_RS) =&CKernel::slot_dealRegisterRs;
    NetMap(_DEF_PACK_LOGIN_RS) =&CKernel::slot_dealLoginRs;
    NetMap(_DEF_PACK_UPLOAD_FILE_RS) =&CKernel::slot_dealUploadFileRs;
    NetMap(_DEF_PACK_FILE_CONTENT_RS) =&CKernel::slot_dealFileContentRs;
    NetMap(_DEF_PACK_GET_FILE_INFO_RS) =&CKernel::slot_dealGetFileInfoRs;
    NetMap(_DEF_PACK_FILE_HEADER_RQ) =&CKernel::slot_dealFileHeaderRq;
    NetMap(_DEF_PACK_FILE_CONTENT_RQ) =&CKernel::slot_dealFileContentRq;
    NetMap(_DEF_PACK_ADD_FOLDER_RS) =&CKernel::slot_dealAddFolderRs;
    NetMap(_DEF_PACK_QUICK_UPLOAD_RS) =&CKernel::slot_dealQuickUploadRs;
    NetMap(_DEF_PACK_SHARE_FILE_RS) = &CKernel::slot_dealShareFileRs;
    NetMap(_DEF_PACK_MY_SHARE_RS) = &CKernel::slot_dealMyShareRs;
    NetMap(_DEF_PACK_GET_SHARE_RS) = &CKernel::slot_dealGetShareRs;
    NetMap(_DEF_PACK_FOLDER_HEADER_RQ) = &CKernel::slot_dealFolderHeadRq;
    NetMap(_DEF_PACK_DELETE_FILE_RS) = &CKernel::slot_dealDeleteFileRs;
    NetMap(_DEF_PACK_CONTINUE_UPLOAD_RS) = &CKernel::slot_dealContinueUploadRs;
    NetMap(_DEF_PACK_GETUPLOADPOS_RS) = &CKernel::slot_dealGetUpLoadPosRs;
    //聊天协议映射
    NetMap(_DEF_PACK_GET_FRIEND_LIST_RS) = &CKernel::slot_dealGetFriendListRs;
    NetMap(_DEF_PACK_SEARCH_USER_RS) = &CKernel::slot_dealSearchUserRs;
    NetMap(_DEF_PACK_ADD_FRIEND_RS) = &CKernel::slot_dealAddFriendRs;
    NetMap(_DEF_PACK_CHAT_MSG_RS) = &CKernel::slot_dealChatMsgRs;
    NetMap(_DEF_PACK_CHAT_MSG_NOTIFY) = &CKernel::slot_dealChatMsgNotify;
    NetMap(_DEF_PACK_GET_OFFLINE_MSG_RS) = &CKernel::slot_dealGetOfflineMsgRs;
    NetMap(_DEF_PACK_FRIEND_ONLINE_NOTIFY) = &CKernel::slot_dealFriendOnlineNotify;
    NetMap(_DEF_PACK_FRIEND_OFFLINE_NOTIFY) = &CKernel::slot_dealFriendOfflineNotify;
    //群聊协议映射
    NetMap(_DEF_PACK_CREATE_GROUP_RS) = &CKernel::slot_dealCreateGroupRs;
    NetMap(_DEF_PACK_GET_GROUP_LIST_RS) = &CKernel::slot_dealGetGroupListRs;
    NetMap(_DEF_PACK_ADD_GROUP_MEMBER_RS) = &CKernel::slot_dealAddGroupMemberRs;
    NetMap(_DEF_PACK_GROUP_CHAT_MSG_RS) = &CKernel::slot_dealGroupChatMsgRs;
    NetMap(_DEF_PACK_GROUP_CHAT_MSG_NOTIFY) = &CKernel::slot_dealGroupChatMsgNotify;
    NetMap(_DEF_PACK_GET_GROUP_MEMBERS_RS) = &CKernel::slot_dealGetGroupMembersRs;
    NetMap(_DEF_PACK_LEAVE_GROUP_RS) = &CKernel::slot_dealLeaveGroupRs;
    NetMap(_DEF_PACK_GET_GROUP_OFFLINE_MSG_RS) = &CKernel::slot_dealGetGroupOfflineMsgRs;
    //聊天文件传输协议映射
    NetMap(_DEF_PACK_CHAT_FILE_SAVE_RS) = &CKernel::slot_dealChatFileSaveRs;
    NetMap(_DEF_PACK_GET_DIR_LIST_RS) = &CKernel::slot_dealGetDirListRs;
    //聊天历史记录协议映射
    NetMap(_DEF_PACK_GET_CHAT_HISTORY_RS) = &CKernel::slot_dealGetChatHistoryRs;
}

#include<QDir>
#include<QCoreApplication>
//设置系统路径  exe 同级  ./NetDisk +dir +name
void CKernel::setSystemPath()
{
    QString path = QCoreApplication::applicationDirPath() +"/NetDisk";
    QDir dir;
    //没有文件夹 创建
    if( !dir.exists( path ) ){
        dir.mkdir( path); //只能创建一层
    }
    m_sysPath = path;
    return ;
}
#include"md5.h"
#define MD5_KEY "1234"
//password_1234
static std::string getMD5(QString val)//static只在本文件中使用
{
    QString str=QString("%1_%2").arg(val).arg(MD5_KEY);
    MD5 md(str.toStdString());
    qDebug()<<str<<"md5："<<md.toString().c_str();
    return md.toString();
}

#include<QTextCodec>
// QString -> char* gb2312
void Utf8ToGB2312( char* gbbuf , int nlen ,QString& utf8)
{
    //转码的对象
    QTextCodec * gb2312code = QTextCodec::codecForName( "gb2312");
    //QByteArray char 类型数组的封装类 里面有很多关于转码 和 写IO的操作
    QByteArray ba = gb2312code->fromUnicode( utf8 );// Unicode -> 转码对象的字符集

    strcpy_s ( gbbuf , nlen , ba.data() );
}



//获取文件MD5
static std::string getFileMD5(QString path)
{
    //打开文件，读取文件内容，读到md5类，生成md5
    FILE* pFile=nullptr;
    //fopen 如果有中文 支持ANSI 编码 使用ascii码
    //path里时utf8（qt默认）编码
    char buf[1000]="";
    Utf8ToGB2312(buf,1000,path);
    pFile=fopen(buf,"rb");//二进制只读
    if(!pFile){
        qDebug()<<"file md5 open fail";
        return string();
    }
    int len=0;
    MD5 md;
    do{
        //缓冲qu2，一次读多少，读多少次，文件指针 返回值读成功的次数
        len =fread(buf,1,100,pFile);
        md.update(buf,len);//不断拼接文本，不断更新md5

        //为了避免阻塞窗口线程，影响事件循环，加入下面的处理 将信号取出并执行
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

    }while(len>0);
    fclose(pFile);
    qDebug()<<"file md5:"<<md.toString().c_str();

    return md.toString();



}

void CKernel::SendData(char * buf,int len)
{
    m_tcpClient->SendData(0,buf,len);
}




CKernel::CKernel(QObject *parent) : QObject(parent),m_id(0),m_curDir("/"),m_quit(false)
{
    //设置网络映射
    setNetPackMap();
    //加载配置文件
    loadIniFile();

    //设置默认路径
    setSystemPath();
#ifdef USE_SERVER
    m_tcpServer=new TcpServerMediator;
    m_tcpServer->OpenNet();
    //接收数据链接
    connect(m_tcpServer,SIGNAL(SIG_ReadyData( unsigned int , char* , int)),this,SLOT(slot_dealServerData( unsigned int , char* , int)));


#endif

    m_tcpClient=new TcpClientMediator;
    m_tcpClient->OpenNet(m_ip.toStdString().c_str(),m_port.toInt());

    connect(m_tcpClient,SIGNAL(SIG_ReadyData( unsigned int , char* , int)),this,SLOT(slot_dealClientData( unsigned int , char* , int)));
    //客户端连接


    m_loginDialog=new LoginDialog;
    connect(m_loginDialog,SIGNAL(SIG_registerCommit(QString,QString,QString)),this,SLOT(slot_registerCommit(QString,QString,QString)));
    connect(m_loginDialog,SIGNAL(SIG_loginCommit(QString,QString)),this,SLOT(slot_loginCommit(QString,QString)));
    m_loginDialog->show();


    m_mainDialog=new MainDialog;
    connect(m_mainDialog,SIGNAL(SIG_close()),this,SLOT(slot_destory()));

    connect(m_mainDialog,SIGNAL(SIG_uploadFile(QString,QString)),this,SLOT(slot_uploadFile(QString,QString)));

    //创建视频播放器
    m_playerDialog=new PlayerDialog;
    connect(m_mainDialog,SIGNAL(SIG_playVideo(QString,QString)),this,SLOT(slot_playVideo(QString,QString)));
    //m_mainDialog->show();

    connect(this,SIGNAL(SIG_updateUploadFileProgress(int,int)),m_mainDialog,SLOT(slot_updateUploadFileProgress(int ,int)));
    connect(m_mainDialog,SIGNAL(SIG_downloadFile(int,QString)),this,SLOT(slot_downloadFile(int ,QString)));
    connect(m_mainDialog,SIGNAL(SIG_downloadFolder(int,QString)),this,SLOT(slot_downloadFolder(int ,QString)));
    connect(this,SIGNAL(SIG_updateDownloadFileProgress(int ,int)),m_mainDialog,SLOT(slot_updateDownloadFileProgress(int ,int)));

    connect(m_mainDialog,SIGNAL(SIG_addFolder(QString ,QString)),this,SLOT(slot_addFolder(QString ,QString)));

    connect(m_mainDialog,SIGNAL(SIG_changeDir(QString)),this,SLOT(slot_changeDir(QString)));

    connect(m_mainDialog,SIGNAL(SIG_uploadFolder(QString,QString)),this,SLOT(slot_uploadFolder(QString,QString)));

    connect( m_mainDialog , SIGNAL( SIG_shareFile(QVector<int>,QString) ), this , SLOT( slot_shareFile(QVector<int>,QString) ) );

    connect( m_mainDialog , SIGNAL( SIG_getShareByLink(int,QString) ), this , SLOT( slot_getShareByLink(int,QString) ) );

    connect( m_mainDialog, SIGNAL(SIG_deleteFile(QVector<int>,QString)), this, SLOT(slot_deleteFile(QVector<int>,QString)) );

    connect( m_mainDialog , SIGNAL(SIG_setUploadPause(int,int)) ,this , SLOT(slot_setUploadPause(int,int)) );
    connect( m_mainDialog , SIGNAL(SIG_setDownloadPause(int,int)) ,this , SLOT(slot_setDownloadPause(int,int)) );

    //聊天信号连接
    connect( m_mainDialog , SIGNAL(SIG_sendChatMsg(int,QString)) , this , SLOT(slot_sendChatMsg(int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_getFriendList()) , this , SLOT(slot_getFriendList()) );
    connect( m_mainDialog , SIGNAL(SIG_searchUser(QString)) , this , SLOT(slot_searchUser(QString)) );
    connect( m_mainDialog , SIGNAL(SIG_addFriend(int)) , this , SLOT(slot_addFriend(int)) );
    connect( m_mainDialog , SIGNAL(SIG_getOfflineMsg()) , this , SLOT(slot_getOfflineMsg()) );
    //群聊信号连接
    connect( m_mainDialog , SIGNAL(SIG_createGroup(QString)) , this , SLOT(slot_createGroup(QString)) );
    connect( m_mainDialog , SIGNAL(SIG_getGroupList()) , this , SLOT(slot_getGroupList()) );
    connect( m_mainDialog , SIGNAL(SIG_addGroupMember(int,int)) , this , SLOT(slot_addGroupMember(int,int)) );
    connect( m_mainDialog , SIGNAL(SIG_sendGroupChatMsg(int,QString)) , this , SLOT(slot_sendGroupChatMsg(int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_getGroupMembers(int)) , this , SLOT(slot_getGroupMembers(int)) );
    connect( m_mainDialog , SIGNAL(SIG_leaveGroup(int)) , this , SLOT(slot_leaveGroup(int)) );
    //群离线消息信号连接
    connect( m_mainDialog , SIGNAL(SIG_getGroupOfflineMsg()) , this , SLOT(slot_getGroupOfflineMsg()) );
    //聊天文件传输信号连接
    connect( m_mainDialog , SIGNAL(SIG_sendChatFileMsg(int,QString)) , this , SLOT(slot_sendChatFileMsg(int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_sendGroupChatFileMsg(int,QString)) , this , SLOT(slot_sendGroupChatFileMsg(int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_saveChatFile(int,int,QString)) , this , SLOT(slot_saveChatFile(int,int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_getDirList(QString)) , this , SLOT(slot_getDirList(QString)) );
    //聊天历史记录信号连接
    connect( m_mainDialog , SIGNAL(SIG_getChatHistory(int,int)) , this , SLOT(slot_getChatHistory(int,int)) );
#ifdef USE_SERVER
    //测试
    char strBuf[100]="asdasd";
    int len=strlen(strBuf)+1;
    m_tcpClient->SendData(0,strBuf,len);

#endif

//    STRU_LOGIN_RQ rq;
//    m_tcpClient->SendData(0,(char*)&rq,sizeof(rq));

}

#include<QCoreApplication>
#include<QFileInfo>
#include<QSettings>
//加载配置文件
void CKernel::loadIniFile()
{
    //设置默认ip与端口号
    m_ip="192.168.142.135";
    m_port="8888";
    //获取当前目录的配置u文件
    QString path=QCoreApplication::applicationDirPath()+"/config.ini";
    QFileInfo info(path);
    //判断是否存在该文件
    if(info.exists())
    {
        qDebug()<<"sadas";
        //存在
        QSettings setting(path,QSettings::IniFormat);
        //打开组
        setting.beginGroup("net");
        QVariant strIp=setting.value("ip","");
        QVariant strPort=setting.value("port","");
        //判断该值是否有效
        if(!strIp.toString().isEmpty())m_ip=strIp.toString();
        if(!strPort.toString().isEmpty())m_port=strPort.toString();
        //关闭组
        setting.endGroup();
    }else
    {
        //不存在
        QSettings setting(path,QSettings::IniFormat);
        //打开组
        setting.beginGroup("net");
        //设置ip与端口
        setting.setValue("ip",m_ip);
        setting.setValue("port",m_port);
        //关闭组
        setting.endGroup();
    }

    qDebug()<<"ip:"<<m_ip<<"port:"<<m_port;
}

void CKernel::slot_destory()
{
    m_quit=true;
    qDebug()<<__func__;

    //关闭本地SQLite数据库，确保数据刷盘
    if(m_sql){
        delete m_sql;
        m_sql = nullptr;
    }

    m_tcpClient->CloseNet();
    delete m_tcpClient;
    delete m_playerDialog;
    delete m_mainDialog;
    delete m_loginDialog;

}
//发送注册请求
void CKernel::slot_registerCommit(QString tel, QString password, QString name)
{
    qDebug()<<__func__;
    STRU_REGISTER_RQ rq;
    strcpy(rq.tel,tel.toStdString().c_str());
    strcpy(rq.password,getMD5(password).c_str());
    std::string stdName=name.toStdString();
    strcpy(rq.name,stdName.c_str());

    SendData((char*)&rq,sizeof(rq));
}
//发送登入请求
void CKernel::slot_loginCommit(QString tel, QString password)
{
    qDebug()<<__func__;
    STRU_LOGIN_RQ rq;
    strcpy(rq.tel,tel.toStdString().c_str());
    strcpy(rq.password,getMD5(password).c_str());

    SendData((char*)&rq,sizeof(rq));
    return ;
}

#include<QFileInfo>
#include<QDateTime>
//发送上传文件头请求
void CKernel::slot_uploadFile(QString path, QString dir)
{
    qDebug()<<__func__;
    QFileInfo qFileInfo(path);
    //文件存储信息
    FileInfo info;
    info.absolutePath=path;
    info.dir=dir;
    info.md5=QString::fromStdString(getFileMD5(path));
    info.name=qFileInfo.fileName();
    info.size=qFileInfo.size();
    info.time=QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    info.type="file";

    char buf[1000]="";
    Utf8ToGB2312(buf,1000,path);
    info.pFile=fopen(buf,"rb");

    if(!info.pFile){
        qDebug()<<"file open fail";
        return ;
    }

    int timestamp=QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    //bug修复  反复检测实践戳是否存在
    while(m_mapTimestampToFileInfo.count(timestamp)>0){
        timestamp++;
    }

    info.timestamp=timestamp;
    qDebug()<<"timestamp:"<<timestamp;
    //存储到map里面 key 时间戳 value 文件信息
    m_mapTimestampToFileInfo[timestamp]=info;
    //发上传文件请求

    STRU_UPLOAD_FILE_RQ rq;
    //兼容中文
    std::string strDir=dir.toStdString();
    strcpy(rq.dir,strDir.c_str());

    std::string strName=info.name.toStdString();
    strcpy(rq.fileName,strName.c_str());

    strcpy(rq.fileType, "file");
    strcpy(rq.md5,info.md5.toStdString().c_str());
    rq.size=info.size;
    strcpy(rq.time,info.time.toStdString().c_str());
    rq.timestamp = timestamp;
    rq.userid =m_id;
    SendData((char*)&rq,sizeof(rq));
}

//发送上传文件夹请求
void CKernel::slot_uploadFolder(QString path, QString dir)
{
    qDebug()<<__func__;
    QFileInfo info( path ); // 用于获取文件名字
    QDir dr(path);
    //当前文件夹的处理 addFolder c:/项目 下面 是有 /0314/ /0527/ 1.txt 上传到/05/
    //qDebug() <<"folder:" << info.fileName() <<" dir:" << dir;
    slot_addFolder( info.fileName() , dir  );
    //获取文件夹下面一层 所有文件的路径(文件信息)
    QFileInfoList lst = dr.entryInfoList(); //获取路径下所有文件的文件信息列表
    // 遍历所有文件
    QString newDir = dir + info.fileName() + "/";
    for( int i = 0 ; i < lst.size() ; ++i )
    {
        QFileInfo file = lst.at( i );
        //如果是 . 继续
        if( file.fileName() == "." ) continue;
        //如果是 .. 继续
        if( file.fileName() == ".." ) continue;
        //如果是文件 uploadFile  ->  路径 文件信息的绝对路径  传到什么目录 /05/项目
        if( file.isFile() ){
            //qDebug() <<"file:" << file.absoluteFilePath() <<" dir:" << newDir;
            slot_uploadFile( file.absoluteFilePath(), newDir); // 1.txt -> /05/项目
        }
        //如果是文件夹 slot_uploadFolder 递归
        if( file.isDir() ){
            slot_uploadFolder( file.absoluteFilePath() , newDir  );
        }
    }
}

//向服务器发送信息获取当前目录文件列表
void CKernel::slot_getCurDirFileList()
{
    qDebug()<<__func__;
    //向服务器发送信息获取当前目录文件列表
    STRU_GET_FILE_INFO_RQ rq;
    rq.userid=m_id;
    //兼容中文
    std::string strDir=m_curDir.toStdString();
    strcpy(rq.dir,strDir.c_str());

    SendData((char*)&rq,sizeof(rq));
}

//发送文件下载的文件请求
void CKernel::slot_downloadFile(int fileid, QString dir)
{
    qDebug()<<__func__;
    STRU_DOWNLOAD_FILE_RQ rq;
    //兼容中文
    std::string strDir = dir.toStdString();
    strcpy( rq.dir , strDir.c_str() );
    rq.fileid = fileid;
    int timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();

    //bug修复  反复检测实践戳是否存在
    while(m_mapTimestampToFileInfo.count(timestamp)>0){
        timestamp++;
    }

    rq.timestamp=timestamp;

    rq.userid = m_id;

    SendData( (char*)&rq , sizeof(rq) );
}

//发送文件夹下载的文件请求
void CKernel::slot_downloadFolder(int fileid, QString dir)
{
    qDebug()<<__func__;
    STRU_DOWNLOAD_FOLDER_RQ rq;
    string strDir = dir.toStdString();
    strcpy( rq.dir , strDir.c_str() );

    rq.fileid = fileid;
    int timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    while( m_mapTimestampToFileInfo.count( timestamp ) > 0 ){
        timestamp ++;
    }
    rq.timestamp = timestamp;
    rq.userid = m_id;

    SendData( (char*)&rq , sizeof(rq) );
}

//什么路径下创建什么名字的文件夹
void CKernel::slot_addFolder(QString name, QString dir)
{
    qDebug()<<__func__;
    //发请求包
    STRU_ADD_FOLDER_RQ rq;

    string strDir = dir.toStdString();
    strcpy( rq.dir , strDir.c_str() );

    string strName = name.toStdString();
    strcpy(rq.fileName , strName.c_str() );

    string strTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toStdString();
    strcpy( rq.time , strTime.c_str() );

    rq.timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();

    rq.userid = m_id;

    SendData( (char*)&rq , sizeof(rq) );
}

//跳转文件夹
void CKernel::slot_changeDir(QString dir)
{
    qDebug()<<__func__;
    //更新当前的目录
    m_curDir = dir ;
    //刷新列表
    m_mainDialog->slot_deleteAllFileInfo();
    slot_getCurDirFileList();
}

//分享文件请求
void CKernel::slot_shareFile(QVector<int> fileidArray, QString dir)
{
    qDebug()<<__func__;
    //打包
    int packlen = sizeof(STRU_SHARE_FILE_RQ) + sizeof(int)*fileidArray.size();

    STRU_SHARE_FILE_RQ * rq = (STRU_SHARE_FILE_RQ *)malloc( packlen);
    rq->init();
    rq->itemCount = fileidArray.size();
    for( int i = 0 ; i< fileidArray.size() ; ++i){
        rq->fileidArray[i] = fileidArray[i];
    }

    rq->userid = m_id;
    std::string  strDir = dir.toStdString();
    strcpy( rq->dir , strDir.c_str() );
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    strcpy( rq->shareTime , time.toStdString().c_str() ) ;

    SendData( (char*)rq , packlen );
    free(rq);
}



//客户处理
void CKernel::slot_dealClientData(unsigned int lSendIP, char *buf, int nlen)
{
//    QString str=QString("来自服务端:%1").arg(QString::fromStdString(buf));
//    QMessageBox::about(NULL,"提示",str);//about 阻塞的  模态窗口

    int type = *(int *)buf;
    qDebug()<<__func__;

    if(type>=_DEF_PACK_BASE&&type<_DEF_PACK_BASE+_DEF_PACK_COUNT)
    {
        PFUN pf=NetMap(type);
        if(pf)
        {
            (this->*pf)(lSendIP,buf,nlen);
        }
    }

    delete [] buf;
}
//服务端的登入结果
void CKernel::slot_dealLoginRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__<<endl;
    STRU_LOGIN_RS* rs=(STRU_LOGIN_RS*)buf;
    //根据不同的结果，显示
    switch(rs->result){
    case tel_not_exist:
        QMessageBox::about(m_loginDialog,"提示","手机不存在，登录失败");
        break;
    case password_error:
        QMessageBox::about(m_loginDialog,"提示","密码错误，登录失败");
        break;
    case account_online:
        QMessageBox::about(m_loginDialog,"提示","该账号已在其他设备登录");
        break;
    case login_success:
        m_loginDialog->hide();
        m_mainDialog->show();
        //后台
        m_name=rs->name;
        m_id=rs->userid;

        m_mainDialog->slot_setInfo(m_name);
        //获取列表 根目录下面文件列表 todo
        m_curDir="/";
        slot_getCurDirFileList();

        //刷新 发获取请求
        slot_getMyShare();

        InitDatabase(m_id);

        //聊天：设置用户ID
        m_mainDialog->m_chatWidget->setUserId(m_id);

        //聊天文件传输：请求网盘根目录文件列表
        slot_getDirList("/");
        break;
    }

}
//服务端的注册结果
void CKernel::slot_dealRegisterRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_REGISTER_RS* rs=(STRU_REGISTER_RS*)buf;
    //根据不同的结果，有不同的提示
    switch(rs->result){
    case tel_is_exist:
        QMessageBox::about(m_loginDialog,"提示","手机已存在，注册失败");
        break;
    case name_is_exist:
        QMessageBox::about(m_loginDialog,"提示","昵称已存在，注册失败");
        break;
    case register_success:
        QMessageBox::about(m_loginDialog,"提示","注册成功");
        break;
    }
}
//服务端的文件头请求结果
void CKernel::slot_dealUploadFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    // 拆包
    STRU_UPLOAD_FILE_RS* rs=(STRU_UPLOAD_FILE_RS*)buf;

    //首先看结果是否为真
    if(!rs->result){
        qDebug()<<"上传失败";
        return ;
    }
    //为真
        //获取文件信息
        if(m_mapTimestampToFileInfo.count(rs->timestamp)==0){
            qDebug()<<"not found";
            return ;
        }
        FileInfo& info=m_mapTimestampToFileInfo[rs->timestamp];
        //更新fileid

        info.fileid=rs->fileid;
        //插入上传信息到“上传中”的控件里
        slot_writeUploadTask(info);
        m_mainDialog->slot_insertUploadFile(info);

        //发送文件块（内容）请求
        STRU_FILE_CONTENT_RQ rq;
        rq.userid=m_id;
        rq.fileid=rs->fileid;
        rq.timestamp=rs->timestamp;
        rq.len=fread(rq.content,1,_DEF_BUFFER,info.pFile);

        SendData((char*)&rq,sizeof(rq));

}
//处理文件内容回复,发送文件内容请求
void CKernel::slot_dealFileContentRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_FILE_CONTENT_RS* rs=(STRU_FILE_CONTENT_RS*)buf;
    //找文件信息结构体
    if(m_mapTimestampToFileInfo.count(rs->timestamp)==0){
        qDebug()<<"file not found";
        return ;
    }
    FileInfo& info=m_mapTimestampToFileInfo[rs->timestamp];

    //判断是否暂停
    while(info.isPause){
        //sleep();
        QThread::msleep(100);
        //为了避免阻塞窗口线程，影响事件循环，加入下面的处理 将信号取出并执行
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

        if(m_quit)return ;
    }


    //结果
    if(rs->result==0){
        //假 跳回
        fseek(info.pFile,-1*(rs->len),SEEK_CUR);
    }else{
        //真 pos+len
        info.pos+=rs->len;
        //更新上传进度todo
        Q_EMIT SIG_updateUploadFileProgress(info.timestamp,info.pos);
        //判断是否结束
        if(info.pos>=info.size){

            slot_deleteUploadTask(info);
            //是  关闭文件  回收  返回
            fclose(info.pFile);
            m_mapTimestampToFileInfo.erase(rs->timestamp);

            m_mainDialog->slot_deleteAllFileInfo();
            slot_getCurDirFileList();

            return ;
        }
    }
    //发文件块
    STRU_FILE_CONTENT_RQ rq;
    rq.userid=m_id;
    rq.fileid=rs->fileid;
    rq.timestamp=rs->timestamp;
    rq.len=fread(rq.content,1,_DEF_BUFFER,info.pFile);

    SendData((char*)&rq,sizeof(rq));
}

//获取文件列表
void CKernel::slot_dealGetFileInfoRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_GET_FILE_INFO_RS * rs = (STRU_GET_FILE_INFO_RS *)buf;

    if( m_curDir != QString::fromStdString( rs->dir ) ) return;

    //刷新
    m_mainDialog->slot_deleteAllFileInfo();

    //获取元素
    int count = rs->count;
    for( int i = 0 ; i < count ; ++i ){
        FileInfo info;
        info.fileid = rs->fileInfo[i].fileid;
        info.type = QString::fromStdString( rs->fileInfo[i].fileType );
        info.name = QString::fromStdString( rs->fileInfo[i].name);
        info.size = rs->fileInfo[i].size;
        info.time = rs->fileInfo[i].time;

        //插入到控件
        m_mainDialog->slot_insertFileInfo( info );
    }


}
//处理下载文件的文件头请求，发送文件头回复
void CKernel::slot_dealFileHeaderRq(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__<<endl;
    //拆包
    STRU_FILE_HEADER_RQ * rq = (STRU_FILE_HEADER_RQ *)buf;
    //创建文件信息结构体 赋值
    FileInfo info;
    //默认路径  sysPath(不含最后的'/') + dir + name
    //dir 可能有很多层 需要循环创建目录 todo
    QString tmpDir = QString::fromStdString(rq->dir); // /NetDisk/111 1.txt
    QStringList dirList = tmpDir.split("/"); // 分割函数 NetDisk 111

    QString pathsum = m_sysPath;
    for (QString &node : dirList )
    {
        if (!node.isEmpty()) {
            pathsum += "/";
            pathsum += node;

            QDir dir;
            if (!dir.exists(pathsum)){
                dir.mkdir(pathsum);
            }
        }
    }

    info.name = QString::fromStdString( rq->fileName );
    info.dir = QString::fromStdString( rq->dir );
    info.absolutePath = QString( "%1%2%3")
            .arg(m_sysPath).arg(info.dir).arg( info.name );
    info.fileid = rq->fileid;
    info.md5 = QString::fromStdString( rq->md5 );
    info.size = rq->size;
    info.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    info.timestamp = rq->timestamp;
    info.type = "file";


    //打开文件
    char pathbuf[1000] ="";
    Utf8ToGB2312( pathbuf , 1000 , info.absolutePath );
    info.pFile = fopen( pathbuf , "wb");
    if( !info.pFile ){
        qDebug() << "file open fail";
        return;
    }

    // 保存下载信息到控件
    slot_writeDownloadTask(info);
    m_mainDialog->slot_insertDownloadFile( info );
    //保存map里面
    m_mapTimestampToFileInfo[rq->timestamp] = info;
    //写回复
    STRU_FILE_HEADER_RS rs;
    rs.fileid = rq->fileid;
    rs.result = 1;
    rs.timestamp = rq->timestamp;
    rs.userid = m_id;
    SendData( (char*)&rs , sizeof(rs) );
}
//处理文件内容请求、发送文件内容回复
void CKernel::slot_dealFileContentRq(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__<<endl;
    //拆包
    STRU_FILE_CONTENT_RQ* rq=(STRU_FILE_CONTENT_RQ*)buf;
    //拿到文件信息结构
    if( m_mapTimestampToFileInfo.count( rq->timestamp ) == 0 ) return;
    FileInfo & info = m_mapTimestampToFileInfo[ rq->timestamp ];

    //判断是否暂停
    while(info.isPause){
        //sleep();
        QThread::msleep(100);
        //为了避免阻塞窗口线程，影响事件循环，加入下面的处理 将信号取出并执行
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        if(m_quit)return ;
    }

    STRU_FILE_CONTENT_RS rs;
    //写文件
    int len = fwrite( rq->content , 1 , rq->len , info.pFile );
    if( len != rq->len ){
        //不成功 跳回去
        rs.result = 0;
        fseek( info.pFile , -1*len , SEEK_CUR );
    }else{
        //成功 pos+=len
        rs.result = 1;
        info.pos += len;
        //更新进度 todo
        Q_EMIT SIG_updateDownloadFileProgress(rq->timestamp,info.pos);
        //要看 有没有到末尾 是否结束
        if( info.pos >= info.size ){
            slot_deleteDownloadTask(info);
            //结束 关闭文件 回收
            fclose( info.pFile);
            m_mapTimestampToFileInfo.erase( rq->timestamp );
        }
    }
    //写回复
    rs.fileid = rq->fileid;
    rs.len = rq->len;
    rs.timestamp = rq->timestamp ;
    rs.userid = m_id;

    //发送
    SendData( (char*)&rs ,sizeof(rs) );
}

//新建文件夹回复
void CKernel::slot_dealAddFolderRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_ADD_FOLDER_RS * rs = (STRU_ADD_FOLDER_RS *)buf;
    //判断是否成功
    if( rs->result != 1 ) return;
    //先删除原来的
    m_mainDialog->slot_deleteAllFileInfo();
    //更新文件列表
    slot_getCurDirFileList();
}

//处理快传回复
void CKernel::slot_dealQuickUploadRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_QUICK_UPLOAD_RS* rs = (STRU_QUICK_UPLOAD_RS*)buf;
    //获取文件信息
    if( m_mapTimestampToFileInfo.count( rs->timestamp ) == 0 ) return;
    FileInfo & info = m_mapTimestampToFileInfo[rs->timestamp ];
    //关闭文件
    if( info.pFile )
        fclose(info.pFile);
    //写入上传已完成信息
    m_mainDialog->slot_insertUploadComplete( info );
    //发送刷新文件列表
    if( m_curDir == info.dir ) //判断是不是当前目录
    {
        m_mainDialog->slot_deleteAllFileInfo();
        slot_getCurDirFileList();
    }
    //删除节点
    m_mapTimestampToFileInfo.erase( rs->timestamp );
}

//处理分享文件夹回复
void CKernel::slot_dealShareFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_SHARE_FILE_RS * rs = (STRU_SHARE_FILE_RS *)buf;

    //判断是否成功
    if( rs->result != 1 ) return;

    //刷新 发获取请求
    slot_getMyShare();
}

//个人分享列表的回复(显示控件)
void CKernel::slot_dealMyShareRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_MY_SHARE_RS * rs = (STRU_MY_SHARE_RS *)buf;
    int count = rs->itemCount;
    //    rs->items;
    //遍历 分享文件的信息 添加到控件上面
    m_mainDialog->slot_deleteAllShareInfo();

    for( int i = 0 ; i < count ; ++i){
        m_mainDialog->slot_insertShareFileInfo( rs->items[i].name, rs->items[i].size, rs->items[i].time, rs->items[i].shareLink );
    }
}

//服务端的获取分享文件回复
void CKernel::slot_dealGetShareRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_GET_SHARE_RS * rs = (STRU_GET_SHARE_RS *)buf;

    //根据结果
    if( rs->result == 0 ){
        //错误返回提示
        QMessageBox::about( this->m_mainDialog , "提示" , "获取分享失败" );
    }else{
        //正确刷新
        if( QString::fromStdString( rs->dir ) == m_curDir  ){
            slot_getCurDirFileList();
        }
    }
}

//处理发下载文件夹回复
void CKernel::slot_dealFolderHeadRq(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_FOLDER_HEADER_RQ *rq = (STRU_FOLDER_HEADER_RQ *)buf;
    //    rq->dir;
    //    rq->fileName;

    //创建目录
    //dir 可能有很多层 需要循环创建目录
    QString tmpDir = QString::fromStdString( rq->dir );  // /NetDisk/111   06
    QStringList dirList = tmpDir.split( "/" ); // 分割函数 NetDisk  111

    QString pathsum = m_sysPath;
    for( QString  &node : dirList  )
    {
        if( !node.isEmpty() ) {
            pathsum += "/";
            pathsum += node;

            QDir dir;
            if( !dir.exists( pathsum )){
                dir.mkdir( pathsum );
            }
        }
    }

    pathsum += "/";
    pathsum += QString::fromStdString( rq->fileName );

    QDir dir;
    if( !dir.exists( pathsum )){
        dir.mkdir( pathsum );
    }
}

//处理删除文件回复
void CKernel::slot_dealDeleteFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_DELETE_FILE_RS * rs = (STRU_DELETE_FILE_RS *)buf;

    //看是否刷新
    if( rs->result == 1 ){
        if( QString::fromStdString( rs->dir ) == m_curDir )
            m_mainDialog->slot_deleteAllFileInfo();
        slot_getCurDirFileList();
    }
}

//处理上传续传回复
void CKernel::slot_dealContinueUploadRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_CONTINUE_UPLOAD_RS* rs = (STRU_CONTINUE_UPLOAD_RS*)buf;

    //通过map拿到文件信息
    if( m_mapTimestampToFileInfo.count( rs->timestamp ) == 0 ) return;
    FileInfo & info = m_mapTimestampToFileInfo[rs->timestamp];
    //文件位置跳转 pos更新 界面显示 百分比更新
    info.pos = rs->pos;
    fseek( info.pFile , rs->pos , SEEK_SET ); //从起始位置跳 pos那么多

    m_mainDialog->slot_updateUploadFileProgress( info.timestamp , info.pos );
    //发送文件块请求
    STRU_FILE_CONTENT_RQ rq;
    //读文件
    int len = fread(rq.content , 1 , _DEF_BUFFER , info.pFile );
    rq.len = len;

    rq.fileid = info.fileid;
    rq.timestamp = info.timestamp;
    rq.userid = m_id;

    SendData( (char*)&rq , sizeof(rq) );
}
//获取个人分享列表
void CKernel::slot_getMyShare()
{
    STRU_MY_SHARE_RQ rq;
    rq.userid = m_id;

    SendData( (char*)&rq , sizeof(rq) );
}

//发送获取分享文件请求
void CKernel::slot_getShareByLink(int code, QString dir)
{
    //发请求
    STRU_GET_SHARE_RQ rq;
    string tmpDir = dir.toStdString();
    strcpy(rq.dir, tmpDir.c_str());
    rq.shareLink = code;
    string time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toStdString();
    strcpy(rq.time, time.c_str());
    rq.userid = m_id;

    SendData((char*)&rq, sizeof(rq));
}

//发送删除文件请求
void CKernel::slot_deleteFile(QVector<int> fileidArray, QString dir)
{
    //发请求
    int packlen = sizeof(STRU_DELETE_FILE_RQ) + fileidArray.size()*sizeof(int);

    STRU_DELETE_FILE_RQ *rq = (STRU_DELETE_FILE_RQ *)malloc(packlen);
    rq->init();
    string strDir = dir.toStdString();
    strcpy( rq->dir , strDir.c_str() );
    rq->fileCount = fileidArray.size();
    rq->userid = m_id;

    for( int i = 0 ; i < rq->fileCount ; ++i ){
        rq->fileidArray[i] = fileidArray[i];
    }

    SendData( (char*)rq , packlen );

    free(rq);
}

//处理上传开始/暂停
void CKernel::slot_setUploadPause(int timestamp, int isPause)
{
    // isPause 1 从正在上传变为暂停   isPause 0 从暂停 变为开始继续上传
    // 需要找到文件信息结构体
    // map里面 有 程序未退的情况  直接置位
    // map中没有 证明程序退出的    断点续传 需要走协议
    if( m_mapTimestampToFileInfo.count( timestamp ) > 0 ){
        m_mapTimestampToFileInfo[timestamp].isPause = isPause;
    }else{
        //断点续传 todo
        //创建fileinfo 然后打开文件  放到map里面
        FileInfo info ;
        bool res= m_mainDialog->slot_getUploadFileInfoByTimestamp( timestamp ,info);
        if(!res){//没找到
            return ;
        }
        //转化 路径转成ASCII
        char pathbuf[1000] = "";
        Utf8ToGB2312( pathbuf , 1000 , info.absolutePath);
        //打开文件  二进制只读
        info.pFile = fopen( pathbuf , "rb" );
        //打开文件 如果文件无法打开，就退出
        if( !info.pFile ){
            qDebug()<< "打开失败" << info.absolutePath; return;
        }
        info.isPause = 0 ; // 避免开始 就停在循环那里

        m_mapTimestampToFileInfo[ timestamp ] = info;

        //发送上传传统请求
        STRU_CONTINUE_UPLOAD_RQ rq;
        string strDir = info.dir.toStdString();
        strcpy( rq.dir , strDir.c_str() );
        rq.fileid = info.fileid;
        rq.timestamp = timestamp;
        rq.userid = m_id;

        SendData( (char*)&rq , sizeof(rq) );
    }
}


//处理下载开始/暂停
void CKernel::slot_setDownloadPause(int timestamp, int isPause)
{
    // isPause 1 从正在下载变为暂停   isPause 0 从暂停 变为开始继续下载
    // 需要找到文件信息结构体
    // map里面 有 程序未退的情况   直接置位
    // map中没有 证明程序退出的    断点续传 需要走协议
    if( m_mapTimestampToFileInfo.count( timestamp ) > 0 ){
        m_mapTimestampToFileInfo[timestamp].isPause = isPause;
    }else{
        //断点续传 todo
        //下载的信息 存到数据库 , 重新登录加载 , 然后点击开始(继续)
        if( isPause == 0 )
        {
            //断点续传
            //1.创建信息结构体 装到map里面
            //信息 在哪里? 可以直接从空间里面取出
            FileInfo info ;
            bool res= m_mainDialog->slot_getDownloadFileInfoByTimestamp( timestamp ,info);
            if(!res){
                return ;
            }

            //转化 路径转成ASCII
            char pathbuf[1000] = "";
            Utf8ToGB2312( pathbuf , 1000 , info.absolutePath );
            //打开文件 二进制追加 不能是 w 因为 会清空
            info.pFile = fopen( pathbuf , "ab" );

            if( !info.pFile ){
                qDebug()<< "打开失败" << info.absolutePath; return;
            }
            info.isPause = 0 ; // 避免开始 就停在循环那里

            m_mapTimestampToFileInfo[ timestamp ] = info;

            //2.发协议 告诉服务器 文件下载到哪里了, 然后服务器跳转到哪里 ,从那开始继续读, 然后文件块发送
            //服务器接收 有两种可能 1. 文件信息还在 (客户端出现异常很快好了, 没有超过预订删除客户端所有信息的时间 ) 2. 不在 ( 超过了时间 )
            STRU_CONTINUE_DOWNLOAD_RQ rq;
            rq.fileid = info.fileid;
            string dirstr = info.dir.toStdString();
            strcpy( rq.dir , dirstr.c_str() );
            rq.pos = info.pos;
            rq.timestamp = info.timestamp;
            rq.userid = m_id;
            SendData( (char*)&rq , sizeof(rq) );
        }
    }
}

#include<QDir>
#include<QDebug>
//登入之后，初始化数据
void CKernel::InitDatabase(int id)
{

    m_sql=new CSqlite;
    //首先 找到exe 去同级目录 /database/id.db
    QString path = QCoreApplication::applicationDirPath() + "/database/";
    //先看路径是否存在 要不要创建
    QDir dir;
    if( !dir.exists( path ) ){
        dir.mkdir( path );
    }
    path = path + QString("%1.db").arg( id );
    //查看有没有这个文件
    QFileInfo info( path );

    if( info.exists() )
    {
        //有直接加载
        //连接
        m_sql->ConnectSql( path );

        //确保聊天历史表存在（兼容旧版本数据库）
        QString sqlbuf = "CREATE TABLE IF NOT EXISTS t_chat_history(id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "friend_id INTEGER,from_id INTEGER,from_name VARCHAR(64),"
            "content TEXT,m_time VARCHAR(64),is_mine INTEGER,"
            "msg_type INTEGER DEFAULT 0,"
            "file_id INTEGER DEFAULT 0,"
            "file_name VARCHAR(260) DEFAULT '',"
            "file_size INTEGER DEFAULT 0,"
            "file_dir VARCHAR(260) DEFAULT '',"
            "file_from_userid INTEGER DEFAULT 0);";
        m_sql->UpdateSql(sqlbuf);

        //迁移：为旧表添加新列（如果不存在）
        QStringList columns;
        QString colSql = "PRAGMA table_info(t_chat_history);";
        m_sql->SelectSql(colSql, 6, columns);
        //PRAGMA返回的列名在每行的第二列(下标1)，但SelectSql按行返回所有列
        //更安全的方式：逐个尝试添加列
        QString alterSqls[] = {
            "ALTER TABLE t_chat_history ADD COLUMN msg_type INTEGER DEFAULT 0;",
            "ALTER TABLE t_chat_history ADD COLUMN file_id INTEGER DEFAULT 0;",
            "ALTER TABLE t_chat_history ADD COLUMN file_name VARCHAR(260) DEFAULT '';",
            "ALTER TABLE t_chat_history ADD COLUMN file_size INTEGER DEFAULT 0;",
            "ALTER TABLE t_chat_history ADD COLUMN file_dir VARCHAR(260) DEFAULT '';",
            "ALTER TABLE t_chat_history ADD COLUMN file_from_userid INTEGER DEFAULT 0;"
        };
        for(const QString& sql : alterSqls){
            m_sql->UpdateSql(sql); //列已存在时SQLite会报错，但不影响程序
        }

//        //测试 读取数据
//        QString sqlbuf = "select count(*) from t_upload;";
//        QStringList lst;
//        m_sql->SelectSql( sqlbuf , 1 , lst );
//        qDebug() << "upload item count:" << lst.front();
//        lst.clear();

//        sqlbuf = "select count(*) from t_download;";
//        m_sql->SelectSql( sqlbuf , 1 , lst );
//        qDebug() << "download item count:" << lst.front();
//        lst.clear();

        QList<FileInfo> uploadTaskList;
        QList<FileInfo> downloadTaskList;

        slot_getUploadTask(uploadTaskList);
        slot_getDownloadTask(downloadTaskList);

        //todo
        ///加载上传任务
        for( FileInfo & info : uploadTaskList ){
            //如果这个文件没有了不能继续
            QFileInfo fi( info.absolutePath );
            if( !fi.exists() ) continue;

            //修改任务的初始状态
            info.isPause = 1;

            m_mainDialog->slot_insertUploadFile( info );
            //上传续传 控件 上看不到进行到多少
            //todo 获取当前位置
            GetUploadPos(info);
            //同步控件的位置
        }

        //加载下载任务
        for( FileInfo & info : downloadTaskList )
        {
            //如果这个文件没有了不能继续
            QFileInfo fi( info.absolutePath );
            if( !fi.exists() ) continue;

            //修改任务的初始状态
            info.isPause = 1;
            //进行到多少 可以知道
            info.pos = fi.size();

            m_mainDialog->slot_insertDownloadFile( info );

            //控件同步位置
            m_mainDialog->slot_updateDownloadFileProgress( info.timestamp , fi.size() );
        }
    }
    else{
        //没有 创建表
        QFile file( path );
        if( !file.open( QIODevice::WriteOnly ) ) return;
        file.close();
        //连接
        m_sql->ConnectSql( path );
        //创建表
        QString sqlbuf = "create table t_upload(timestamp int ,f_id int ,"
        "f_name varchar(260),f_dir varchar(260),f_time varchar(60),f_size int,f_md5 "
        "varchar(60),f_type varchar(60),f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);

        sqlbuf = "create table t_download(timestamp int ,f_id int ,f_name "
        "varchar(260),f_dir varchar(260),f_time varchar(60),f_size int,f_md5 "
        "varchar(60),f_type varchar(60),f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);

        sqlbuf = "create table t_chat_history(id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "friend_id INTEGER,from_id INTEGER,from_name VARCHAR(64),"
            "content TEXT,m_time VARCHAR(64),is_mine INTEGER,"
            "msg_type INTEGER DEFAULT 0,"
            "file_id INTEGER DEFAULT 0,"
            "file_name VARCHAR(260) DEFAULT '',"
            "file_size INTEGER DEFAULT 0,"
            "file_dir VARCHAR(260) DEFAULT '',"
            "file_from_userid INTEGER DEFAULT 0);";
        m_sql->UpdateSql(sqlbuf);
    }
}

//保存聊天消息到本地SQLite
//pFileMsg: 文件消息时传入ChatMessage指针，用于写入文件专用字段；文本消息传nullptr
void CKernel::saveChatMsg(int friendId, int fromId, const QString& fromName, const QString& content, const QString& time, bool isMine, const ChatMessage* pFileMsg)
{
    if(!m_sql) return;
    //转义SQL中的单引号
    QString safeName = fromName;
    safeName.replace("'", "''");
    QString safeContent = content;
    safeContent.replace("'", "''");
    QString safeTime = time;
    safeTime.replace("'", "''");

    int msgType = 0; //MSG_TEXT
    int fileId = 0;
    QString fileName;
    int fileSize = 0;
    QString fileDir;
    int fileFromUserId = 0;

    if(pFileMsg && pFileMsg->msgType == MSG_FILE){
        msgType = 1; //MSG_FILE
        fileId = pFileMsg->fileId;
        fileName = pFileMsg->fileName;
        fileName.replace("'", "''");
        fileSize = pFileMsg->fileSize;
        fileDir = pFileMsg->fileDir;
        fileDir.replace("'", "''");
        fileFromUserId = pFileMsg->fileFromUserId;
    } else if(content.startsWith("[FILE]")){
        //兼容：如果content是文件格式但没传pFileMsg，从content解析
        ChatMessage tmpMsg;
        tmpMsg.content = content;
        tmpMsg = ChatMessage::fromContentJson(tmpMsg);
        if(tmpMsg.msgType == MSG_FILE){
            msgType = 1;
            fileId = tmpMsg.fileId;
            fileName = tmpMsg.fileName;
            fileName.replace("'", "''");
            fileSize = tmpMsg.fileSize;
            fileDir = tmpMsg.fileDir;
            fileDir.replace("'", "''");
            fileFromUserId = tmpMsg.fileFromUserId;
        }
    }

    QString sql = QString("INSERT INTO t_chat_history(friend_id, from_id, from_name, content, m_time, is_mine, "
                          "msg_type, file_id, file_name, file_size, file_dir, file_from_userid) "
                          "VALUES(%1, %2, '%3', '%4', '%5', %6, %7, %8, '%9', %10, '%11', %12);")
                      .arg(friendId).arg(fromId).arg(safeName).arg(safeContent).arg(safeTime).arg(isMine ? 1 : 0)
                      .arg(msgType).arg(fileId).arg(fileName).arg(fileSize).arg(fileDir).arg(fileFromUserId);
    m_sql->UpdateSql(sql);

    //检查该好友聊天记录是否超出上限，超出则删除最旧的记录
    QString countSql = QString("SELECT COUNT(*) FROM t_chat_history WHERE friend_id = %1;").arg(friendId);
    QStringList lst;
    if(m_sql->SelectSql(countSql, 1, lst) && lst.size() > 0){
        int count = lst[0].toInt();
        if(count > MAX_CHAT_HISTORY_PER_FRIEND){
            int deleteCount = count - MAX_CHAT_HISTORY_PER_FRIEND;
            QString delSql = QString("DELETE FROM t_chat_history WHERE friend_id = %1 AND id IN "
                                     "(SELECT id FROM t_chat_history WHERE friend_id = %1 ORDER BY id ASC LIMIT %2);")
                                 .arg(friendId).arg(deleteCount);
            m_sql->UpdateSql(delSql);
        }
    }
}

//从本地SQLite加载聊天历史（每个好友仅加载最近N条）
void CKernel::loadChatHistory()
{
    if(!m_sql) return;

    //先清理总量超限的旧记录
    cleanupChatHistory();

    //获取所有好友ID
    QString friendSql = "SELECT DISTINCT friend_id FROM t_chat_history;";
    QStringList friendList;
    if(!m_sql->SelectSql(friendSql, 1, friendList)) return;

    QMap<int, QList<ChatMessage>> historyMap;
    QMap<int, QList<ChatMessage>> groupHistoryMap;
    for(int f = 0; f < friendList.size(); ++f){
        int friendId = friendList[f].toInt();
        //每个好友/群只加载最近MAX_CHAT_HISTORY_PER_FRIEND条记录
        //查询12列：friend_id, from_id, from_name, content, m_time, is_mine,
        //          msg_type, file_id, file_name, file_size, file_dir, file_from_userid
        QString sql = QString("SELECT friend_id, from_id, from_name, content, m_time, is_mine, "
                              "msg_type, file_id, file_name, file_size, file_dir, file_from_userid "
                              "FROM t_chat_history WHERE friend_id = %1 ORDER BY id DESC LIMIT %2;")
                          .arg(friendId).arg(MAX_CHAT_HISTORY_PER_FRIEND);
        QStringList lst;
        if(!m_sql->SelectSql(sql, 12, lst)) continue;

        int count = lst.size() / 12;
        //倒序插入，因为查询是DESC
        for(int i = count - 1; i >= 0; --i){
            ChatMessage msg;
            msg.fromId = lst[i*12+1].toInt();
            msg.fromName = lst[i*12+2];
            msg.content = lst[i*12+3];
            msg.time = lst[i*12+4];
            msg.isMine = lst[i*12+5].toInt() == 1;

            int msgType = lst[i*12+6].toInt();
            if(msgType == 1){
                //文件消息：优先使用专用列，比从content解析更可靠
                msg.msgType = MSG_FILE;
                msg.fileId = lst[i*12+7].toInt();
                msg.fileName = lst[i*12+8];
                msg.fileSize = lst[i*12+9].toInt();
                msg.fileDir = lst[i*12+10];
                msg.fileFromUserId = lst[i*12+11].toInt();
            } else if(msg.content.startsWith("[FILE]")){
                //兼容旧记录：msg_type为0但content是文件格式（旧版本数据）
                msg = ChatMessage::fromContentJson(msg);
            }

            //负friendId表示群聊消息
            if(friendId < 0){
                msg.isGroupMsg = true;
                msg.groupId = -friendId;
                groupHistoryMap[-friendId].push_back(msg);
            } else {
                historyMap[friendId].push_back(msg);
            }
        }
    }

    m_mainDialog->m_chatWidget->setAllChatHistory(historyMap);
    m_mainDialog->m_chatWidget->setAllGroupChatHistory(groupHistoryMap);
}

//清理超出总量上限的聊天记录
void CKernel::cleanupChatHistory()
{
    if(!m_sql) return;

    //检查总记录数
    QString countSql = "SELECT COUNT(*) FROM t_chat_history;";
    QStringList lst;
    if(!m_sql->SelectSql(countSql, 1, lst) || lst.size() == 0) return;

    int totalCount = lst[0].toInt();
    if(totalCount > MAX_CHAT_HISTORY_TOTAL){
        int deleteCount = totalCount - MAX_CHAT_HISTORY_TOTAL;
        //删除最旧的deleteCount条记录
        QString delSql = QString("DELETE FROM t_chat_history WHERE id IN "
                                 "(SELECT id FROM t_chat_history ORDER BY id ASC LIMIT %1);").arg(deleteCount);
        m_sql->UpdateSql(delSql);
    }
}

void CKernel::GetUploadPos(FileInfo & info){
    qDebug()<<__func__;


    STRU_GETUPLOADPOS_RQ rq;
    rq.fileid=info.fileid;
    string dirstr=info.dir.toStdString();
    strcpy(rq.dir,dirstr.c_str());
    string md5str=info.md5.toStdString();
    strcpy(rq.f_md5,md5str.c_str());
    rq.userid=m_id;
    rq.timestamp=info.timestamp;
    SendData( (char*)&rq , sizeof(rq) );
}

void CKernel::slot_dealGetUpLoadPosRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<<__func__;
    //拆包
    STRU_GETUPLOADPOS_RS * rs = (STRU_GETUPLOADPOS_RS *)buf;
    m_mainDialog->slot_updateUploadFileProgress(rs->timestamp,rs->pos);
}
//缓存上传的任务
void CKernel::slot_writeUploadTask(FileInfo &info)
{
    QString sqlbuf = QString("insert into t_upload values( %1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' , '%8' , '%9' );")
                          .arg(info.timestamp)
                          .arg(info.fileid)
                          .arg(info.name)
                          .arg(info.dir)
                          .arg(info.time)
                          .arg(info.size)
                          .arg(info.md5)
                          .arg(info.type)
                          .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}
//缓存下载的任务
void CKernel::slot_writeDownloadTask(FileInfo &info)
{
    QString sqlbuf = QString("insert into t_download values( %1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' , '%8' , '%9' );")
                          .arg(info.timestamp)
                          .arg(info.fileid)
                          .arg(info.name)
                          .arg(info.dir)
                          .arg(info.time)
                          .arg(info.size)
                          .arg(info.md5)
                          .arg(info.type)
                          .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}
//完成任务，删除上传记录
void CKernel::slot_deleteUploadTask(FileInfo &info)
{
    QString sqlbuf = QString("delete from t_upload where timestamp = %1;").arg(info.timestamp);
    m_sql->UpdateSql(sqlbuf);
}
//完成任务，删除下载记录
void CKernel::slot_deleteDownloadTask(FileInfo &info)
{
    QString sqlbuf = QString("delete from t_download where timestamp = %1 and f_absolutePath = '%2';")
                          .arg(info.timestamp)
                          .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}
//加载上传任务
void CKernel::slot_getUploadTask(QList<FileInfo> &infoList)
{
    //获取所有的任务
    QString sqlbuf = "select * from t_upload;";
    QStringList lst;
    m_sql->SelectSql( sqlbuf , 9 , lst );
    /*timestamp int ,f_id int ,f_name varchar(260),f_dir varchar(260),f_time varchar(60),f_size int,f_md5 varchar(60),f_type varchar(60),f_absolutePath varchar(260)*/
    while(lst.size() != 0){
        FileInfo info;
        info.timestamp = QString(lst.front()).toInt();  lst.pop_front();
        info.fileid = QString(lst.front()).toInt();  lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt();  lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();

        infoList.push_back( info );
    }
}
//加载下载任务
void CKernel::slot_getDownloadTask(QList<FileInfo> &infoList)
{
    //获取所有的任务
    QString sqlbuf = "select * from t_download;";
    QStringList lst;
    m_sql->SelectSql( sqlbuf , 9 , lst );
    /*timestamp int ,f_id int ,f_name varchar(260),f_dir varchar(260),f_time varchar(60),f_size int,f_md5 varchar(60),f_type varchar(60),f_absolutePath varchar(260)*/
    while(lst.size() != 0){
        FileInfo info;
        info.timestamp = QString(lst.front()).toInt();  lst.pop_front();
        info.fileid = QString(lst.front()).toInt();  lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt();  lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();

        infoList.push_back( info );
    }
}

//播放视频
void CKernel::slot_playVideo(QString fileName,QString dir)
{
    qDebug()<<__func__;
    //构造本地文件路径: m_sysPath + dir + fileName
    QString localPath = m_sysPath + dir + fileName;

    QFileInfo fi(localPath);
    if( !fi.exists() ){
        QMessageBox::about(m_mainDialog,"提示","该视频文件尚未下载到本地，请先下载后再播放");
        return;
    }

    qDebug()<<"play video:"<<localPath;
    //使用 PlayerDialog 播放
    m_playerDialog->playFile(localPath);
    m_playerDialog->show();
}




#ifdef USE_SERVER

void CKernel::slot_dealServerData(unsigned int lSendIP, char *buf, int nlen)
{
    QString str=QString("来自客户端:%1").arg(QString::fromStdString(buf));
    QMessageBox::about(NULL,"提示",str);//about 阻塞的  模态窗口

    m_tcpServer->SendData(lSendIP,buf,nlen);

    delete [] buf;
}
#endif

/************** 聊天功能实现 *********************/

//发送JSON数据（PackType + JSON字符串）
void CKernel::SendJsonData(int packType, const QJsonObject& json)
{
    QJsonDocument doc(json);
    QByteArray jsonBytes = doc.toJson(QJsonDocument::Compact);
    int jsonLen = jsonBytes.length();
    int totalLen = sizeof(PackType) + jsonLen;
    char* buf = new char[totalLen];
    *(PackType*)buf = packType;
    memcpy(buf + sizeof(PackType), jsonBytes.data(), jsonLen);
    SendData(buf, totalLen);
    delete[] buf;
}

//发送聊天消息
void CKernel::slot_sendChatMsg(int toid, QString content)
{
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QJsonObject json;
    json["fromid"] = m_id;
    json["toid"] = toid;
    json["content"] = content;
    json["time"] = time;
    SendJsonData(_DEF_PACK_CHAT_MSG_RQ, json);

    //保存到本地SQLite
    saveChatMsg(toid, m_id, m_name, content, time, true);
}

//请求好友列表
void CKernel::slot_getFriendList()
{
    QJsonObject json;
    json["userid"] = m_id;
    SendJsonData(_DEF_PACK_GET_FRIEND_LIST_RQ, json);
}

//搜索用户
void CKernel::slot_searchUser(QString keyword)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["keyword"] = keyword;
    SendJsonData(_DEF_PACK_SEARCH_USER_RQ, json);
}

//添加好友
void CKernel::slot_addFriend(int friendid)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["friendid"] = friendid;
    SendJsonData(_DEF_PACK_ADD_FRIEND_RQ, json);
}

//请求离线消息
void CKernel::slot_getOfflineMsg()
{
    QJsonObject json;
    json["userid"] = m_id;
    SendJsonData(_DEF_PACK_GET_OFFLINE_MSG_RQ, json);
}

//处理好友列表回复
void CKernel::slot_dealGetFriendListRs(unsigned int lSendIP, char *buf, int nlen)
{
    //buf: PackType + JSON字符串
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    QList<FriendInfo> friends;
    QJsonArray arr = json["friends"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        FriendInfo info;
        info.id = obj["id"].toInt();
        info.name = obj["name"].toString();
        info.online = obj["online"].toInt() == 1;
        friends.push_back(info);
    }
    m_mainDialog->slot_setFriendList(friends);

    //好友列表加载完成后，加载本地聊天历史
    loadChatHistory();
}

//处理搜索用户回复
void CKernel::slot_dealSearchUserRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    QList<QPair<int,QString>> users;
    if(result == 1){
        QJsonArray arr = json["users"].toArray();
        for(int i = 0; i < arr.size(); ++i){
            QJsonObject obj = arr[i].toObject();
            users.push_back(qMakePair(obj["id"].toInt(), obj["name"].toString()));
        }
    }
    m_mainDialog->slot_searchUserResult(result, users);
}

//处理添加好友回复
void CKernel::slot_dealAddFriendRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    int friendid = json["friendid"].toInt();
    QString friendName = json["friendname"].toString();
    m_mainDialog->slot_addFriendResult(result, friendid, friendName);
}

//处理聊天消息发送确认
void CKernel::slot_dealChatMsgRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1){
        //发送失败（可能是文件消息验证失败）
        int toid = json["toid"].toInt();
        QString msg = json["msg"].toString("发送失败");
        m_mainDialog->slot_chatMsgSendFailed(toid, msg);
    }
}

//处理聊天消息通知（收到他人的消息）
void CKernel::slot_dealChatMsgNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int fromid = json["fromid"].toInt();
    QString fromName = json["fromname"].toString();
    QString content = json["content"].toString();
    QString time = json["time"].toString();

    //保存到本地SQLite（如果是文件消息，传入解析后的ChatMessage以写入专用字段）
    ChatMessage fileMsgForSave;
    const ChatMessage* pFileMsgForSave = nullptr;
    if(content.startsWith("[FILE]")){
        fileMsgForSave.content = content;
        fileMsgForSave = ChatMessage::fromContentJson(fileMsgForSave);
        pFileMsgForSave = &fileMsgForSave;
    }
    saveChatMsg(fromid, fromid, fromName, content, time, false, pFileMsgForSave);

    m_mainDialog->slot_recvChatMsg(fromid, fromName, content, time);
}

//处理离线消息回复
void CKernel::slot_dealGetOfflineMsgRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    QList<ChatMessage> messages;
    QJsonArray arr = json["messages"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        ChatMessage msg;
        msg.fromId = obj["fromid"].toInt();
        msg.fromName = obj["fromname"].toString();
        msg.content = obj["content"].toString();
        msg.time = obj["time"].toString();
        msg.isMine = false;
        messages.push_back(msg);

        //保存离线消息到本地SQLite（传入ChatMessage以写入文件专用字段）
        //先解析文件消息
        ChatMessage saveMsg = msg;
        if(saveMsg.content.startsWith("[FILE]")){
            saveMsg = ChatMessage::fromContentJson(saveMsg);
        }
        saveChatMsg(msg.fromId, msg.fromId, msg.fromName, msg.content, msg.time, false, &saveMsg);
    }
    m_mainDialog->slot_recvOfflineMessages(messages);
}

//处理好友上线通知
void CKernel::slot_dealFriendOnlineNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int userid = json["userid"].toInt();
    m_mainDialog->m_chatWidget->updateFriendOnlineStatus(userid, true);
}

//处理好友下线通知
void CKernel::slot_dealFriendOfflineNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int userid = json["userid"].toInt();
    m_mainDialog->m_chatWidget->updateFriendOnlineStatus(userid, false);
}

/************** 群聊功能实现 *********************/

//创建群
void CKernel::slot_createGroup(QString groupname)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["groupname"] = groupname;
    json["time"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    SendJsonData(_DEF_PACK_CREATE_GROUP_RQ, json);
}

//获取群列表
void CKernel::slot_getGroupList()
{
    QJsonObject json;
    json["userid"] = m_id;
    SendJsonData(_DEF_PACK_GET_GROUP_LIST_RQ, json);
}

//添加群成员
void CKernel::slot_addGroupMember(int groupid, int memberid)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["groupid"] = groupid;
    json["memberid"] = memberid;
    SendJsonData(_DEF_PACK_ADD_GROUP_MEMBER_RQ, json);
}

//发送群聊消息
void CKernel::slot_sendGroupChatMsg(int groupid, QString content)
{
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QJsonObject json;
    json["fromid"] = m_id;
    json["groupid"] = groupid;
    json["content"] = content;
    json["time"] = time;
    SendJsonData(_DEF_PACK_GROUP_CHAT_MSG_RQ, json);

    //保存到本地SQLite
    saveChatMsg(-groupid, m_id, m_name, content, time, true);
}

//获取群成员
void CKernel::slot_getGroupMembers(int groupid)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["groupid"] = groupid;
    SendJsonData(_DEF_PACK_GET_GROUP_MEMBERS_RQ, json);
}

//退群
void CKernel::slot_leaveGroup(int groupid)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["groupid"] = groupid;
    SendJsonData(_DEF_PACK_LEAVE_GROUP_RQ, json);
}

//处理创建群回复
void CKernel::slot_dealCreateGroupRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result == 1){
        GroupInfo info;
        info.groupid = json["groupid"].toInt();
        info.groupname = json["groupname"].toString();
        info.creatorid = m_id;
        m_mainDialog->m_chatWidget->addGroupToList(info);
        //创建群后刷新群列表
        slot_getGroupList();
    } else {
        QMessageBox::about(nullptr, "创建群", "创建群失败");
    }
}

//处理获取群列表回复
void CKernel::slot_dealGetGroupListRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    QList<GroupInfo> groups;
    QJsonArray arr = json["groups"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        GroupInfo info;
        info.groupid = obj["groupid"].toInt();
        info.groupname = obj["groupname"].toString();
        info.creatorid = obj["creatorid"].toInt();
        groups.push_back(info);
    }
    m_mainDialog->m_chatWidget->setGroupList(groups);
}

//处理添加群成员回复
void CKernel::slot_dealAddGroupMemberRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    int groupid = json["groupid"].toInt();
    int memberid = json["memberid"].toInt();

    if(result == 1){
        //如果被添加的人是自己，将群添加到本地群列表
        if(memberid == m_id){
            QString groupname = json["groupname"].toString();
            GroupInfo info;
            info.groupid = groupid;
            info.groupname = groupname;
            info.creatorid = 0;
            m_mainDialog->m_chatWidget->addGroupToList(info);
        }
        //刷新群成员列表
        slot_getGroupMembers(groupid);
    } else {
        QString msg = json["msg"].toString("添加成员失败");
        QMessageBox::about(nullptr, "添加群成员", msg);
    }
}

//处理群聊消息发送确认
void CKernel::slot_dealGroupChatMsgRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1){
        //发送失败（可能是文件消息验证失败）
        int groupid = json["groupid"].toInt();
        QString msg = json["msg"].toString("发送失败");
        m_mainDialog->slot_groupChatMsgSendFailed(groupid, msg);
    }
}

//处理群聊消息通知（收到他人的群聊消息）
void CKernel::slot_dealGroupChatMsgNotify(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int fromid = json["fromid"].toInt();
    QString fromName = json["fromname"].toString();
    int groupid = json["groupid"].toInt();
    QString content = json["content"].toString();
    QString time = json["time"].toString();

    //保存到本地SQLite（如果是文件消息，传入解析后的ChatMessage以写入专用字段）
    ChatMessage fileMsgForSave;
    const ChatMessage* pFileMsgForSave = nullptr;
    if(content.startsWith("[FILE]")){
        fileMsgForSave.content = content;
        fileMsgForSave = ChatMessage::fromContentJson(fileMsgForSave);
        pFileMsgForSave = &fileMsgForSave;
    }
    saveChatMsg(-groupid, fromid, fromName, content, time, false, pFileMsgForSave);

    m_mainDialog->m_chatWidget->recvGroupChatMsg(groupid, fromid, fromName, content, time);
}

//处理获取群成员列表回复
void CKernel::slot_dealGetGroupMembersRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    int groupid = json["groupid"].toInt();
    QList<GroupMemberInfo> members;
    QJsonArray arr = json["members"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        GroupMemberInfo info;
        info.userid = obj["userid"].toInt();
        info.username = obj["username"].toString();
        info.role = obj["role"].toInt();
        members.push_back(info);
    }
    m_mainDialog->m_chatWidget->setGroupMembers(groupid, members);
}

//处理退群回复
void CKernel::slot_dealLeaveGroupRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result == 1){
        int groupid = json["groupid"].toInt();
        //删除本地SQLite中该群的聊天记录（friend_id为负groupid）
        if(m_sql){
            QString delSql = QString("DELETE FROM t_chat_history WHERE friend_id = %1;").arg(-groupid);
            m_sql->UpdateSql(delSql);
        }
        m_mainDialog->m_chatWidget->removeGroupFromList(groupid);
    } else {
        QString msg = json["msg"].toString("退群失败");
        QMessageBox::about(nullptr, "退群", msg);
    }
}

/************** 群离线消息功能实现 *********************/

//请求群离线消息
void CKernel::slot_getGroupOfflineMsg()
{
    QJsonObject json;
    json["userid"] = m_id;
    SendJsonData(_DEF_PACK_GET_GROUP_OFFLINE_MSG_RQ, json);
}

//处理群离线消息回复
void CKernel::slot_dealGetGroupOfflineMsgRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    QJsonArray arr = json["messages"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        int fromid = obj["fromid"].toInt();
        QString fromName = obj["fromname"].toString();
        int groupid = obj["groupid"].toInt();
        QString content = obj["content"].toString();
        QString time = obj["time"].toString();

        //保存到本地SQLite（用负groupid作为key区分群聊，传入文件消息专用字段）
        ChatMessage fileMsgForSave;
        const ChatMessage* pFileMsgForSave = nullptr;
        if(content.startsWith("[FILE]")){
            fileMsgForSave.content = content;
            fileMsgForSave = ChatMessage::fromContentJson(fileMsgForSave);
            pFileMsgForSave = &fileMsgForSave;
        }
        saveChatMsg(-groupid, fromid, fromName, content, time, false, pFileMsgForSave);

        //显示到聊天界面
        m_mainDialog->m_chatWidget->recvGroupChatMsg(groupid, fromid, fromName, content, time);
    }
}

/************** 聊天文件传输功能实现 *********************/

//发送私聊文件消息
void CKernel::slot_sendChatFileMsg(int toid, QString content)
{
    //文件消息复用CHAT_MSG_RQ协议，content字段为[FILE]...格式
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QJsonObject json;
    json["fromid"] = m_id;
    json["toid"] = toid;
    json["content"] = content;
    json["time"] = time;
    SendJsonData(_DEF_PACK_CHAT_MSG_RQ, json);

    //保存到本地SQLite，传入解析后的文件消息
    ChatMessage fileMsg;
    fileMsg.content = content;
    fileMsg = ChatMessage::fromContentJson(fileMsg);
    saveChatMsg(toid, m_id, m_name, content, time, true, &fileMsg);
}

//发送群聊文件消息
void CKernel::slot_sendGroupChatFileMsg(int groupid, QString content)
{
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QJsonObject json;
    json["fromid"] = m_id;
    json["groupid"] = groupid;
    json["content"] = content;
    json["time"] = time;
    SendJsonData(_DEF_PACK_GROUP_CHAT_MSG_RQ, json);

    //保存到本地SQLite，传入解析后的文件消息
    ChatMessage fileMsg;
    fileMsg.content = content;
    fileMsg = ChatMessage::fromContentJson(fileMsg);
    saveChatMsg(-groupid, m_id, m_name, content, time, true, &fileMsg);
}

//保存网盘文件到我的网盘
void CKernel::slot_saveChatFile(int fileId, int fromUserId, QString saveDir)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["fileid"] = fileId;
    json["fromuserid"] = fromUserId;
    json["savedir"] = saveDir;
    SendJsonData(_DEF_PACK_CHAT_FILE_SAVE_RQ, json);
}

//获取网盘目录结构
void CKernel::slot_getDirList(QString dir)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["dir"] = dir;
    SendJsonData(_DEF_PACK_GET_DIR_LIST_RQ, json);
}

//处理保存文件回复
void CKernel::slot_dealChatFileSaveRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result == 1){
        QMessageBox::about(m_mainDialog, "提示", "文件已保存到网盘");
        //刷新网盘文件列表
        slot_getCurDirFileList();
    } else {
        QString msg = json["msg"].toString("保存失败");
        QMessageBox::about(m_mainDialog, "提示", msg);
    }
}

//处理目录列表回复
void CKernel::slot_dealGetDirListRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    QString dir = json["dir"].toString();
    QJsonArray arr = json["files"].toArray();
    QList<FileInfo> files;
    QStringList dirs;

    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        FileInfo info;
        info.fileid = obj["fileid"].toInt();
        info.name = obj["name"].toString();
        info.size = obj["size"].toInt();
        info.time = obj["time"].toString();
        info.type = obj["type"].toString();
        info.dir = dir;
        files.push_back(info);

        //收集文件夹类型
        if(info.type == "folder"){
            dirs.push_back(info.name);
        }
    }

    //更新ChatWidget的文件列表和目录缓存
    m_mainDialog->m_chatWidget->setCloudFileList(files);
    m_mainDialog->m_chatWidget->setDirListResult(dir, dirs);
}

/************** 聊天历史记录功能实现 *********************/

//请求聊天历史记录
void CKernel::slot_getChatHistory(int friendid, int page)
{
    QJsonObject json;
    json["userid"] = m_id;
    json["friendid"] = friendid;
    json["page"] = page;
    json["pagesize"] = 20;
    SendJsonData(_DEF_PACK_GET_CHAT_HISTORY_RQ, json);
}

//处理聊天历史记录回复
void CKernel::slot_dealGetChatHistoryRs(unsigned int lSendIP, char *buf, int nlen)
{
    QByteArray jsonBytes(buf + sizeof(PackType), nlen - sizeof(PackType));
    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if(doc.isNull()) return;
    QJsonObject json = doc.object();

    int result = json["result"].toInt();
    if(result != 1) return;

    int friendid = json["friendid"].toInt();
    bool hasMore = json["hasmore"].toInt() == 1;

    QList<ChatMessage> messages;
    QJsonArray arr = json["messages"].toArray();
    for(int i = 0; i < arr.size(); ++i){
        QJsonObject obj = arr[i].toObject();
        ChatMessage msg;
        msg.fromId = obj["fromid"].toInt();
        msg.fromName = obj["fromname"].toString();
        msg.content = obj["content"].toString();
        msg.time = obj["time"].toString();
        msg.isMine = (msg.fromId == m_id);
        int isGroup = obj["isgroup"].toInt();
        if(isGroup){
            msg.isGroupMsg = true;
            msg.groupId = obj["groupid"].toInt();
        }
        //解析文件消息
        if(msg.content.startsWith("[FILE]")){
            msg = ChatMessage::fromContentJson(msg);
        }
        messages.push_back(msg);
    }

    m_mainDialog->m_chatWidget->prependChatHistory(friendid, messages, hasMore);
}

