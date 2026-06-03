#include "maindialog.h"
#include "ui_maindialog.h"
#include<QMessageBox>
#include<QDebug>
MainDialog::MainDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::MainDialog)
{
    ui->setupUi(this);
    //默认文件分页
    ui->sw_page->setCurrentIndex(0);
    //传输默认分页
    ui->tw_transmit->setCurrentIndex(2);
    //设置标题栏
    this->setWindowTitle("我的网盘");
    //设置最小最大化
    this->setWindowFlags(Qt::WindowMinMaxButtonsHint|Qt::WindowCloseButtonHint);

    //创建聊天组件并添加到page_chat（UI中page_chat已有QHBoxLayout）
    m_chatWidget = new ChatWidget;
    QLayout* chatLayout = ui->page_chat->layout();
    if(chatLayout){
        chatLayout->addWidget(m_chatWidget);
    }

    //聊天信号连接
    connect(m_chatWidget, &ChatWidget::SIG_sendChatMsg, this, &MainDialog::SIG_sendChatMsg);
    connect(m_chatWidget, &ChatWidget::SIG_getFriendList, this, &MainDialog::SIG_getFriendList);
    connect(m_chatWidget, &ChatWidget::SIG_searchUser, this, &MainDialog::SIG_searchUser);
    connect(m_chatWidget, &ChatWidget::SIG_addFriend, this, &MainDialog::SIG_addFriend);
    connect(m_chatWidget, &ChatWidget::SIG_getOfflineMsg, this, &MainDialog::SIG_getOfflineMsg);
    //群聊信号转发
    connect(m_chatWidget, &ChatWidget::SIG_createGroup, this, &MainDialog::SIG_createGroup);
    connect(m_chatWidget, &ChatWidget::SIG_getGroupList, this, &MainDialog::SIG_getGroupList);
    connect(m_chatWidget, &ChatWidget::SIG_addGroupMember, this, &MainDialog::SIG_addGroupMember);
    connect(m_chatWidget, &ChatWidget::SIG_sendGroupChatMsg, this, &MainDialog::SIG_sendGroupChatMsg);
    connect(m_chatWidget, &ChatWidget::SIG_getGroupMembers, this, &MainDialog::SIG_getGroupMembers);
    connect(m_chatWidget, &ChatWidget::SIG_leaveGroup, this, &MainDialog::SIG_leaveGroup);
    //聊天文件传输信号转发
    connect(m_chatWidget, &ChatWidget::SIG_sendChatFileMsg, this, &MainDialog::SIG_sendChatFileMsg);
    connect(m_chatWidget, &ChatWidget::SIG_sendGroupChatFileMsg, this, &MainDialog::SIG_sendGroupChatFileMsg);
    connect(m_chatWidget, &ChatWidget::SIG_saveChatFile, this, &MainDialog::SIG_saveChatFile);
    connect(m_chatWidget, &ChatWidget::SIG_getDirList, this, &MainDialog::SIG_getDirList);
    //聊天历史记录信号转发
    connect(m_chatWidget, &ChatWidget::SIG_getChatHistory, this, &MainDialog::SIG_getChatHistory);

    //定义菜单项 资源路径 :/image/folder.png
    QAction * action_addFolder = new QAction(QIcon(":/images/folder.png"),"新建文件夹");
    QAction * action_uploadFile = new QAction("上传文件");
    QAction * action_uploadFolder = new QAction("上传文件夹");

    //添加菜单项
    m_menuAddFile.addAction(action_addFolder);
    m_menuAddFile.addSeparator();//加入分割符
    m_menuAddFile.addAction(action_uploadFile);
    m_menuAddFile.addAction(action_uploadFolder);

    connect(action_addFolder,SIGNAL(triggered(bool)),this,SLOT(slot_addFolder(bool)));
    connect(action_uploadFile,SIGNAL(triggered(bool)),this,SLOT(slot_uploadFile(bool)));
    connect(action_uploadFolder,SIGNAL(triggered(bool)),this,SLOT(slot_uploadFolder(bool)));


    QAction * action_download = new QAction("下载文件");
    QAction * action_shareFile = new QAction("分享文件");
    QAction * action_deleteFile = new QAction("删除文件");
    QAction * action_getShare = new QAction("获取分享");//获取分享到本地目录

    //添加菜单
    m_menuFileInfo.addAction(action_addFolder);
    m_menuAddFile.addSeparator();//加入分割符
    m_menuFileInfo.addAction(action_download);
    m_menuFileInfo.addAction(action_shareFile);
    m_menuFileInfo.addAction(action_deleteFile);
    m_menuFileInfo.addAction("收藏");
    m_menuAddFile.addSeparator();//加入分割符
    m_menuFileInfo.addAction(action_getShare);

    connect(action_download,SIGNAL(triggered(bool)),this,SLOT(slot_downloadFile(bool)));
    connect(action_shareFile,SIGNAL(triggered(bool)),this,SLOT(slot_shareFile(bool)));
    connect(action_deleteFile,SIGNAL(triggered(bool)),this,SLOT(slot_deleteFile(bool)));
    connect(action_getShare,SIGNAL(triggered(bool)),this,SLOT(slot_getShare(bool)));

    //添加右键显示菜单 lambda表达式 匿名函数
    // [] 捕捉列表 () 函数参数列表 {} 函数体
    // connect( ui->table_download , SIGNAL() , this , SLOT() );
    connect( ui->table_download , &QTableWidget::customContextMenuRequested,this ,
            [ this ]( QPoint ){ this->m_menuDownload.exec( QCursor::pos() ); } );
    connect( ui->table_upload , &QTableWidget::customContextMenuRequested,this ,
             [ this ]( QPoint ){ this->m_menuUpload.exec( QCursor::pos() ); } );

    //添加菜单项
    QAction *actionUploadPause = new QAction("暂停");
    QAction *actionUploadResume = new QAction("开始");
    QAction *actionDownloadPause = new QAction("暂停");
    QAction *actionDownloadResume = new QAction("开始");

    m_menuUpload.addAction( actionUploadPause );
    m_menuUpload.addAction( actionUploadResume );
    m_menuUpload.addAction( "全部暂停" );
    m_menuUpload.addAction( "全部开始" );

    m_menuDownload.addAction( actionDownloadPause );
    m_menuDownload.addAction( actionDownloadResume );
    m_menuDownload.addAction( "全部暂停" );
    m_menuDownload.addAction( "全部开始" );

    connect( actionUploadPause , SIGNAL(triggered(bool)) ,
             this , SLOT( slot_uploadPause(bool) ) );
    connect( actionUploadResume , SIGNAL(triggered(bool)) ,
             this , SLOT( slot_uploadResume(bool) ) );
    connect( actionDownloadPause , SIGNAL(triggered(bool)) ,
             this , SLOT( slot_downloadPause(bool) ) );
    connect( actionDownloadResume , SIGNAL(triggered(bool)) ,
             this , SLOT( slot_downloadResume(bool) ) );
}





MainDialog::~MainDialog()
{
    delete ui;
}

void MainDialog::closeEvent(QCloseEvent *event)
{
    if(QMessageBox ::question(this,"退出提示","是否退出")==QMessageBox ::Yes)
    {
        //关闭
        event->accept();
        emit SIG_close();
    }else
    {
        //忽略该响应
        event->ignore();
    }

}

void MainDialog::slot_setInfo(QString name)
{
    ui->pb_name->setText(name);
}

//
void MainDialog::on_pb_file_clicked()
{
    ui->sw_page->setCurrentIndex(0);
}


void MainDialog::on_pb_transmit_clicked()
{
    ui->sw_page->setCurrentIndex(1);
}


void MainDialog::on_pb_share_clicked()
{
    ui->sw_page->setCurrentIndex(2);
}

void MainDialog::on_pb_chat_clicked()
{
    ui->sw_page->setCurrentIndex(3);
    //切换到聊天页面时请求好友列表
    Q_EMIT SIG_getFriendList();
    Q_EMIT SIG_getOfflineMsg();
    //请求群列表
    Q_EMIT SIG_getGroupList();
    //请求群离线消息
    Q_EMIT SIG_getGroupOfflineMsg();
}

//点击添加文件
void MainDialog::on_pb_addFile_clicked()
{
    //弹出菜单
    m_menuAddFile.exec(QCursor::pos());//鼠标的坐标 在该点显示

}
//点击新建文件夹
#include<QFileDialog>
#include<QInputDialog>
void MainDialog::slot_addFolder(bool flag)
{
    qDebug()<<__func__;
    //弹出输入窗口
    QString name = QInputDialog::getText( this , "新建文件夹" , "输入名称" );

    QString tmp = name;
    //空白符的处理
    if( name.isEmpty() || tmp.remove(" ").isEmpty() || name.length() > 100 ){
        QMessageBox::about( this , "提示" ,"名字非法" );
        return;
    }
    //不可以用的名字 ....  名字

    //一些非法 \ / : ? * < > |  "
    if( name.contains("\\")|| name.contains("/")||name.contains(":")||
    name.contains("?")||name.contains("*")||name.contains("<")
        ||name.contains(">")||name.contains("|")||name.contains("\"")){
        QMessageBox::about( this , "提示" ,"名字非法" );
        return;
    }
    //判断是否现在已经存在 todo

    QString dir = ui->lb_path->text();
    Q_EMIT SIG_addFolder( name , dir);

}
//点击上传文件
void MainDialog::slot_uploadFile(bool flag)
{
    qDebug()<<__func__;
    QString path =QFileDialog::getOpenFileName(this,"选择文件","./");
    if(path.isEmpty()){
        return ;
    }


    //检查当前待传输文件是否正在传输 todo

    //发送信号给ckernel传递的信息： 上传什么文件到什么目录下
    QString dir=ui->lb_path->text();
    Q_EMIT SIG_uploadFile(path,dir);


}


//点击上传文件夹
void MainDialog::slot_uploadFolder(bool flag)
{
    qDebug()<<__func__;
    //点击 弹出对话框 选择路径
    QString path=QFileDialog::getExistingDirectory(this,"选择文件夹","./");
    //判断非空
    if(path.isEmpty())return ;
    //过滤 是否正在传输 todo

    //发信号 上传什么路径的文件夹，到什么目录下面
    Q_EMIT SIG_uploadFolder(path,ui->lb_path->text());


}
//点击下载文件
void MainDialog::slot_downloadFile(bool flag)
{
    qDebug()<<__func__;
    //遍历列表
    int rows=ui->table_file->rowCount();
    QString dir=ui->lb_path->text();
    for(int i=0;i<rows;++i){
        //看选中的
        MyTableWidgetItem*item0=(MyTableWidgetItem*)ui->table_file->item(i,0);
        if(item0->checkState()==Qt::Checked){
            //列表中有这个下载，不能开始 todo 过滤

            //获取类型
            if(item0->m_info.type=="file"){
                Q_EMIT SIG_downloadFile( item0->m_info.fileid , dir);
            }else{
                Q_EMIT SIG_downloadFolder( item0->m_info.fileid , dir);
            }
        }
    }




}
//点击分享文件
void MainDialog::slot_shareFile(bool flag)
{
     qDebug()<<__func__;
     //申请数组
     QVector<int> array;
     int count = ui->table_file->rowCount();
     //遍历所有项
     for( int i = 0 ; i < count ; ++i ){
         MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_file->item( i , 0 );
         //看是否是打钩的
         if( item0->checkState() == Qt::Checked ){
             //添加到数组里面
             array.push_back( item0->m_info.fileid );
         }
     }
     //发送信号
     Q_EMIT SIG_shareFile( array , ui->lb_path->text() );
}

//点击删除文件
void MainDialog::slot_deleteFile(bool flag)
{
    qDebug()<<__func__;
    //申请数组
    QVector<int> array;
    int count = ui->table_file->rowCount();
    //遍历所有项
    for( int i = 0 ; i < count ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_file->item( i , 0 );
        //看是否是打钩的
        if( item0->checkState() == Qt::Checked ){
            //添加到数组里面
            array.push_back( item0->m_info.fileid );
        }
    }
    //发送信号
    Q_EMIT SIG_deleteFile( array , ui->lb_path->text() );
}

//获取分享
void MainDialog::slot_getShare(bool flag)
{
    qDebug()<<__func__;
    //弹窗 输入分享码
    QString txt = QInputDialog::getText(this, "获取分享", "输入分享码");
    //过滤
    int code = txt.toInt();
    if (txt.length() != 9 || code < 100000000 || code >= 1000000000) {
        QMessageBox::about(this, "提示", "分享码非法");
        return;
    }
    //发送信号 什么目录下面 添加什么分享码的文件
    Q_EMIT SIG_getShareByLink(code, ui->lb_path->text());
}

//在上传界面点击暂停
void MainDialog::slot_uploadPause(bool flag)
{
    qDebug()<<"上传暂停";
    int rows = ui->table_upload->rowCount();
    //遍历表单
    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_upload->item( i , 0 );

        //看是否打钩
        if( item0->checkState() == Qt::Checked ){
            QPushButton * button = (QPushButton *)ui->table_upload->cellWidget( i , 5 );

            //看按钮的状态 切换文字 发送信号
            if( button->text() == "暂停" ){
                //信号 设置文件信息结构体暂停标志位
                button->setText("开始");
                Q_EMIT SIG_setUploadPause( item0->m_info.timestamp , 1 );
            }
        }
    }
}
//在上传界面点击开始
void MainDialog::slot_uploadResume(bool flag)
{
    qDebug()<<"上传开始";
    int rows = ui->table_upload->rowCount();
    //遍历表单
    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_upload->item( i , 0 );

        //看是否打钩
        if( item0->checkState() == Qt::Checked ){
            QPushButton * button = (QPushButton *)ui->table_upload->cellWidget( i , 5 );

            //看按钮的状态 切换文字 发送信号
            if( button->text() == "开始" ){
                //信号 设置文件信息结构体暂停标志位
                button->setText("暂停");
                Q_EMIT SIG_setUploadPause( item0->m_info.timestamp , 0 );
            }
        }
    }
}
//在下载界面点击暂停
void MainDialog::slot_downloadPause(bool flag)
{
    qDebug()<<"下载暂停";
    int rows = ui->table_download->rowCount();
    //遍历表单
    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_download->item( i , 0 );

        //看是否打钩
        if( item0->checkState() == Qt::Checked ){
            QPushButton * button = (QPushButton *)ui->table_download->cellWidget( i , 5 );

            //看按钮的状态 切换文字 发送信号
            if( button->text() == "暂停" ){
                //信号 设置文件信息结构体暂停标志位
                button->setText("开始");
                Q_EMIT SIG_setDownloadPause( item0->m_info.timestamp , 1 );
            }
        }
    }
}
//在下载界面点击开始
void MainDialog::slot_downloadResume(bool flag)
{
    qDebug()<<"下载开始";
    int rows = ui->table_download->rowCount();
    //遍历表单
    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_download->item( i , 0 );

        //看是否打钩
        if( item0->checkState() == Qt::Checked ){
            QPushButton * button = (QPushButton *)ui->table_download->cellWidget( i , 5 );

            //看按钮的状态 切换文字 发送信号
            if( button->text() == "开始" ){
                //信号 设置文件信息结构体暂停标志位
                button->setText("暂停");
                Q_EMIT SIG_setDownloadPause( item0->m_info.timestamp , 0 );
            }
        }
    }
}

//插入到上传中
#include<QProgressBar>
void MainDialog::slot_insertUploadFile(FileInfo &info)
{
    //表格插入信息
    //列：文件名 大小 时间 速率 进度 按钮
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_upload->rowCount();
    ui->table_upload->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    MyTableWidgetItem*item0=new MyTableWidgetItem;
    item0->slot_setInfo(info);
    ui->table_upload->setItem(rows,0,item0);

    QTableWidgetItem* item1=new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_upload->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(info.time);
    ui->table_upload->setItem(rows,2,item2);

    QTableWidgetItem* item3=new QTableWidgetItem("0KB/s");
    ui->table_upload->setItem(rows,3,item3);
    //进度条
    QProgressBar*progress=new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_upload->setCellWidget(rows,4,progress);
    //按钮

    QPushButton* button=new QPushButton;
    if(info.isPause==0){
        button->setText("暂停");
    }else{
        button->setText("开始");
    }
    ui->table_upload->setCellWidget(rows,5,button);


}
//插入到下载中
void MainDialog::slot_insertDownloadFile(FileInfo &info)
{
    //表格插入信息
    //列：文件名 大小 时间 速率 进度 按钮
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_download->rowCount();
    ui->table_download->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    MyTableWidgetItem*item0=new MyTableWidgetItem;
    item0->slot_setInfo(info);
    ui->table_download->setItem(rows,0,item0);

    QTableWidgetItem* item1=new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_download->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(info.time);
    ui->table_download->setItem(rows,2,item2);

    QTableWidgetItem* item3=new QTableWidgetItem("0KB/s");
    ui->table_download->setItem(rows,3,item3);
    //进度条
    QProgressBar*progress=new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_download->setCellWidget(rows,4,progress);
    //按钮

    QPushButton* button=new QPushButton;
    if(info.isPause==0){
        button->setText("暂停");
    }else{
        button->setText("开始");
    }
    ui->table_download->setCellWidget(rows,5,button);

}

//在正在上传中的已完成界面中插入信息
void MainDialog::slot_insertUploadComplete(FileInfo &info)
{
    //列：文件名 大小 时间 速率 进度 按钮
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_complete->rowCount();
    ui->table_complete->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    MyTableWidgetItem*item0=new MyTableWidgetItem;
    item0->slot_setInfo(info);
    ui->table_complete->setItem(rows,0,item0);

    QTableWidgetItem* item1=new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_complete->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(info.time);
    ui->table_complete->setItem(rows,2,item2);

    QTableWidgetItem* item3=new QTableWidgetItem("上传完成");
    ui->table_complete->setItem(rows,3,item3);

}

//在正在下载中的已完成界面插入信息
void MainDialog::slot_insertDownloadComplete(FileInfo &info)
{
    //列：文件名 大小 时间 按钮
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_complete->rowCount();
    ui->table_complete->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    MyTableWidgetItem*item0=new MyTableWidgetItem;
    item0->slot_setInfo(info);
    ui->table_complete->setItem(rows,0,item0);

    QTableWidgetItem* item1=new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_complete->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(info.time);
    ui->table_complete->setItem(rows,2,item2);


    QPushButton * button=new QPushButton;

    button->setIcon(QIcon(":/images/folder.png"));
    //设置扁平
    button->setFlat(true);

    //tooltip提示存储文件路径
    button->setToolTip(info.absolutePath);
    connect(button,SIGNAL(clicked(bool)),this,SLOT(slot_openPath(bool)));

    ui->table_complete->setCellWidget(rows,3,button);

}

void MainDialog::slot_insertShareFileInfo(QString name, int size, QString time, int shareLink)
{
    //列：文件名 大小 时间 分享码
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_share->rowCount();
    ui->table_share->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    QTableWidgetItem*item0=new QTableWidgetItem(name);

    ui->table_share->setItem(rows,0,item0);

    QTableWidgetItem* item1=new QTableWidgetItem(FileInfo::getSize(size));
    ui->table_share->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(time);
    ui->table_share->setItem(rows,2,item2);

    QTableWidgetItem* item3=new QTableWidgetItem(QString::number(shareLink));
    ui->table_share->setItem(rows,3,item3);

}
#include<QProcess>
void MainDialog::slot_openPath(bool flag)
{
    //获取发送信号方的对象
    QPushButton * button = (QPushButton *)QObject::sender();
    QString path = button->toolTip();

    // / 转化 \ ...
    path.replace( '/', '\\');
    qDebug() << path;
    //如何打开文件夹
    //explorer /select, D:\教学\项目辅导班\2020秋项目辅导-10月班\项目讲解\1101_2033安装mysql并测试.mp4

    //通过Qt 打开进程
    QProcess process;
    QStringList lst;
    //    lst.push_back( "/select,");
    //    lst.push_back(path);
    lst << QString("/select,") << path ;

    process.startDetached( "explorer" , lst  );
}

//删除文件信息
void MainDialog::slot_deleteAllFileInfo()
{
    //ui->table_file->clear(); //删文字  不用这个 行数不变

    int rows = ui->table_file->rowCount();
    for( int i = rows -1 ; i >= 0 ; i--){
        ui->table_file->removeRow(i);
    }
}

//删除所有分享文件信息
void MainDialog::slot_deleteAllShareInfo()
{
    int rows = ui->table_share->rowCount();
    for( int i = rows -1 ; i >= 0 ; i--){
        ui->table_share->removeRow(i);
    }
}

//更新上传进度条
void MainDialog::slot_updateUploadFileProgress(int timestamp, int pos)
{
    //遍历所有项 第0列
    int row=ui->table_upload->rowCount();
    for(int i=0;i<row;i++){
        //取到每一个文件信息的时间戳 看是否一致
        MyTableWidgetItem* item0=dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(i,0));
        if(item0->m_info.timestamp==timestamp){
            //一致，更新进度
            QProgressBar* item4=dynamic_cast<QProgressBar*>(ui->table_upload->cellWidget(i,4));
            item0->m_info.pos=pos;
            item4->setValue(pos);
            //看是否结束
            if(item4->value()>=item4->maximum()){
                //是 删除这一项 添加到完成
                slot_insertUploadComplete(item0->m_info);

                slot_deleteUploadFileByRow(i);

                //return
                return ;
            }

        }

    }

}
//更新在下载进度条
void MainDialog::slot_updateDownloadFileProgress(int timestamp, int pos)
{
    //遍历所有项 第0列
    int row=ui->table_download->rowCount();
    for(int i=0;i<row;i++){
        //取到每一个文件信息的时间戳 看是否一致
        MyTableWidgetItem* item0=dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(i,0));
        if(item0->m_info.timestamp==timestamp){
            //一致，更新进度
            QProgressBar* item4=dynamic_cast<QProgressBar*>(ui->table_download->cellWidget(i,4));
            item0->m_info.pos=pos;
            item4->setValue(pos);
            //看是否结束
            if(item4->value()>=item4->maximum()){
                //是 删除这一项 添加到完成

                slot_insertDownloadComplete(item0->m_info);
                slot_deleteDownloadFileByRow(i);
                //return
                return ;
            }

        }

    }
}
//删除一行文件信息
void MainDialog::slot_deleteUploadFileByRow(int row)
{
    ui->table_upload->removeRow(row);
}
//删除一行文件信息
void MainDialog::slot_deleteDownloadFileByRow(int row)
{
    ui->table_download->removeRow(row);
}


//插入一行文件信息
void MainDialog::slot_insertFileInfo(FileInfo &info)
{
    //列：文件名 大小 时间 速率 进度 按钮
    //新增一行 获取当前行+1 设置行数
    int rows=ui->table_file->rowCount();
    ui->table_file->setRowCount(rows+1);
    //设置这一行的每一列控件（添加对象）
    MyTableWidgetItem*item0=new MyTableWidgetItem;
    item0->slot_setInfo(info);
    ui->table_file->setItem(rows,0,item0);

    QString strSize;
    if(info.type=="file"){
        strSize = FileInfo::getSize(info.size);
    }else{
        strSize=" ";
    }
    QTableWidgetItem* item1=new QTableWidgetItem(strSize);
    ui->table_file->setItem(rows,1,item1);

    QTableWidgetItem* item2=new QTableWidgetItem(info.time);
    ui->table_file->setItem(rows,2,item2);

}

//选中某一行
void MainDialog::on_table_file_cellClicked(int row, int column)
{
    //切换 勾选和未勾选状态
    MyTableWidgetItem *item0=(MyTableWidgetItem*)ui->table_file->item(row,0);
    if(item0->checkState()==Qt::Checked){
        item0->setCheckState(Qt::Unchecked);
    }else{
        item0->setCheckState(Qt::Checked);
    }
}

//在每一行鼠标右键显示菜单
void MainDialog::on_table_file_customContextMenuRequested(const QPoint &pos)
{
    m_menuFileInfo.exec(QCursor::pos());
}

//双击文件夹跳转界面 / 双击视频文件播放
#include<QFileInfo>
void MainDialog::on_table_file_cellDoubleClicked(int row, int column)
{
    //首先 拿到双击的那行的文件名字
    MyTableWidgetItem * item0 = (MyTableWidgetItem * )ui->table_file->item( row , 0 );

    // 判断是不是文件夹 是文件夹 可以跳转
    if( item0->m_info.type != "file" ){
        // 是文件夹 路径 拼接
        QString dir = ui->lb_path->text() + item0->m_info.name + "/";
        //设置路径 lb_path ->text
        ui->lb_path->setText( dir );
        //发送信号 -> 更新当前的目录  -> 刷新文件列表
        Q_EMIT SIG_changeDir( dir );
    } else {
        // 是文件 -> 判断是否为视频文件
        QString fileName = item0->m_info.name;
        QString suffix = QFileInfo(fileName).suffix().toLower();
        QStringList videoSuffix = {"mp4", "avi", "mkv", "flv", "rmvb", "mov", "wmv", "mpg", "mpeg", "3gp", "ts", "webm"};
        if( videoSuffix.contains(suffix) ){
            // 视频文件，发送播放信号
            Q_EMIT SIG_playVideo( fileName , ui->lb_path->text() );
        }
    }
}


//返回上一个文件夹
void MainDialog::on_pb_prev_clicked()
{
    //获取目录
    QString path = ui->lb_path->text();
    //判断 "/" 结束
    if( path == "/" ) return;
    // 首先找到 最右边的 "/" 从他左边 开始再向右找 找"/"
    // /03/    left 取多少个长度
    path = path.left( path.lastIndexOf( "/" ) ); // -> /03
    //新的目录就是 找到的"/" 以及左边的所有字符
    path = path.left( path.lastIndexOf( "/" ) + 1 ); //  /
    qDebug() << path ;
    ui->lb_path->setText(path);
    //跳转路径
    Q_EMIT SIG_changeDir( path );
}


void MainDialog::on_table_upload_cellClicked(int row, int column)
{
    //切换 勾选和未勾选状态
    MyTableWidgetItem *item0=(MyTableWidgetItem*)ui->table_upload->item(row,0);
    if(item0->checkState()==Qt::Checked){
        item0->setCheckState(Qt::Unchecked);
    }else{
        item0->setCheckState(Qt::Checked);
    }
}


void MainDialog::on_table_download_cellClicked(int row, int column)
{
    //切换 勾选和未勾选状态
    MyTableWidgetItem *item0=(MyTableWidgetItem*)ui->table_download->item(row,0);
    if(item0->checkState()==Qt::Checked){
        item0->setCheckState(Qt::Unchecked);
    }else{
        item0->setCheckState(Qt::Checked);
    }
}

//获取正在下载文件信息
bool MainDialog::slot_getDownloadFileInfoByTimestamp(int timestamp,FileInfo& info)
{
    //遍历所有第0列
    int rows = ui->table_download->rowCount();

    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_download->item( i , 0);
        if( item0->m_info.timestamp == timestamp ){
            info =  item0->m_info;
            return true;
        }
    }
    return false;
}

//获取正在上传文件信息
bool MainDialog::slot_getUploadFileInfoByTimestamp(int timestamp ,FileInfo& info)
{
    //遍历所有第0列
    int rows = ui->table_upload->rowCount();

    for( int i = 0 ; i < rows ; ++i ){
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_upload->item( i , 0);
        if( item0->m_info.timestamp == timestamp ){
            info=item0->m_info;
            return true;
        }
    }
    return false;
}

//设置好友列表
void MainDialog::slot_setFriendList(QList<FriendInfo> friends)
{
    m_chatWidget->setFriendList(friends);
}

//添加好友结果
void MainDialog::slot_addFriendResult(int result, int friendid, QString friendName)
{
    if(result == 1){
        FriendInfo info;
        info.id = friendid;
        info.name = friendName;
        info.online = false;
        m_chatWidget->addFriendToList(info);
    }
}

//搜索用户结果
void MainDialog::slot_searchUserResult(int result, QList<QPair<int,QString>> users)
{
    if(result != 1 || users.isEmpty()){
        QMessageBox::about(this, "提示", "未找到用户");
        return;
    }
    //显示搜索结果让用户选择
    QStringList items;
    for(auto& user : users){
        items << QString("%1 (ID:%2)").arg(user.second).arg(user.first);
    }
    bool ok;
    QString selected = QInputDialog::getItem(this, "搜索结果", "选择要添加的好友:", items, 0, false, &ok);
    if(ok && !selected.isEmpty()){
        //提取ID
        int idx = selected.indexOf("(ID:");
        if(idx >= 0){
            QString idStr = selected.mid(idx + 4);
            idStr.remove(")");
            int friendid = idStr.toInt();
            Q_EMIT SIG_addFriend(friendid);
        }
    }
}

//接收到聊天消息
void MainDialog::slot_recvChatMsg(int fromid, QString fromName, QString content, QString time)
{
    m_chatWidget->recvChatMsg(fromid, fromName, content, time);
}

//接收到离线消息
void MainDialog::slot_recvOfflineMessages(QList<ChatMessage> messages)
{
    m_chatWidget->recvOfflineMessages(messages);
}

//群聊槽函数实现
void MainDialog::slot_setGroupList(QList<GroupInfo> groups)
{
    m_chatWidget->setGroupList(groups);
}

void MainDialog::slot_recvGroupChatMsg(int groupid, int fromid, QString fromName, QString content, QString time)
{
    m_chatWidget->recvGroupChatMsg(groupid, fromid, fromName, content, time);
}

void MainDialog::slot_setGroupMembers(int groupid, QList<GroupMemberInfo> members)
{
    m_chatWidget->setGroupMembers(groupid, members);
}

void MainDialog::slot_chatMsgSendFailed(int toid, QString msg)
{
    m_chatWidget->chatMsgSendFailed(toid, false, msg);
}

void MainDialog::slot_groupChatMsgSendFailed(int groupid, QString msg)
{
    m_chatWidget->chatMsgSendFailed(groupid, true, msg);
}

