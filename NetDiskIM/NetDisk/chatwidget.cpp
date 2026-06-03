#include "chatwidget.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileDialog>
#include <QFileInfo>

//===================== ChatMessage 序列化/反序列化 =====================

QString ChatMessage::toContentJson() const
{
    //文件消息将元数据编码为特殊格式：[FILE]fileId|fileName|fileSize|fileDir|fileFromUserId
    //文件名中的|替换为&#124;以避免分隔冲突
    QString safeName = fileName;
    safeName.replace("|", "&#124;");
    QString safeDir = fileDir;
    safeDir.replace("|", "&#124;");
    return QString("[FILE]%1|%2|%3|%4|%5")
        .arg(fileId).arg(safeName).arg(fileSize).arg(safeDir).arg(fileFromUserId);
}

ChatMessage ChatMessage::fromContentJson(const ChatMessage& baseMsg)
{
    ChatMessage msg = baseMsg;
    if(baseMsg.content.startsWith("[FILE]")){
        msg.msgType = MSG_FILE;
        QString data = baseMsg.content.mid(6); //去掉"[FILE]"前缀
        QStringList parts = data.split("|");
        if(parts.size() >= 5){
            msg.fileId = parts[0].toInt();
            msg.fileName = parts[1];
            msg.fileName.replace("&#124;", "|");
            msg.fileSize = parts[2].toInt();
            msg.fileDir = parts[3];
            msg.fileDir.replace("&#124;", "|");
            msg.fileFromUserId = parts[4].toInt();
        }
    }
    return msg;
}

//===================== AvatarLabel 实现 =====================

AvatarLabel::AvatarLabel(QWidget *parent)
    : QWidget(parent), m_color(100, 160, 220), m_useColor(true)
{
    setFixedSize(36, 36);
}

void AvatarLabel::setAvatar(const QPixmap &pixmap)
{
    m_pixmap = pixmap;
    m_useColor = false;
    update();
}

void AvatarLabel::setColor(const QColor &color)
{
    m_color = color;
    m_useColor = true;
    update();
}

void AvatarLabel::setInitial(const QString &text)
{
    m_initial = text;
    update();
}

void AvatarLabel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int side = qMin(width(), height());
    QRect rect((width() - side) / 2, (height() - side) / 2, side, side);

    if(!m_pixmap.isNull() && !m_useColor){
        QPainterPath path;
        path.addEllipse(rect);
        painter.setClipPath(path);
        painter.drawPixmap(rect, m_pixmap);
    } else {
        painter.setBrush(m_color);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(rect);

        if(!m_initial.isEmpty()){
            painter.setPen(Qt::white);
            QFont font;
            font.setPointSize(14);
            font.setBold(true);
            painter.setFont(font);
            painter.drawText(rect, Qt::AlignCenter, m_initial);
        }
    }
}

//===================== BubbleWidget 实现 =====================

BubbleWidget::BubbleWidget(const QString &text, BubbleSide side, QWidget *parent)
    : QWidget(parent), m_text(text), m_side(side), m_padding(12)
{
    setMinimumWidth(60);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
}

QSize BubbleWidget::sizeHint() const
{
    QFont font;
    font.setPointSize(10);
    QFontMetrics fm(font);
    //使用父控件宽度减去边距来计算最大文本宽度
    int parentWidth = 500;
    if(parentWidget()){
        parentWidth = parentWidget()->width();
    }
    int maxTextW = parentWidth - m_padding * 2 - 6 - 36 - 16 * 2 - 8 * 2 - 10;
    if(maxTextW < 80) maxTextW = 300;
    QRect bounding = fm.boundingRect(QRect(0, 0, maxTextW, 0),
                                      Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                                      m_text);
    int w = bounding.width() + m_padding * 2 + 6;
    int h = bounding.height() + m_padding * 2;
    return QSize(qMin(w, maxTextW + m_padding * 2 + 6), h);
}

void BubbleWidget::setText(const QString &text)
{
    m_text = text;
    update();
    updateGeometry();
}

QSize BubbleWidget::calcTextSize() const
{
    QFont font;
    font.setPointSize(10);
    QFontMetrics fm(font);
    int parentWidth = 500;
    if(parentWidget()){
        parentWidth = parentWidget()->width();
    }
    int maxTextW = parentWidth - m_padding * 2 - 6 - 36 - 16 * 2 - 8 * 2 - 10;
    if(maxTextW < 80) maxTextW = 300;
    QRect bounding = fm.boundingRect(QRect(0, 0, maxTextW, 0),
                                      Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                                      m_text);
    return bounding.size();
}

void BubbleWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect bubbleRect = rect();

    if(m_side == Right){
        //自己的消息 - 绿色气泡，右上角尖角
        painter.setBrush(QColor("#07C160"));
        painter.setPen(Qt::NoPen);
        //主体圆角矩形（右上角为0，其余8px）
        painter.drawRoundedRect(bubbleRect.adjusted(0, 0, -6, 0), 8, 8);
        //右上角小三角
        QPolygon triangle;
        triangle << QPoint(bubbleRect.right() - 6, bubbleRect.top() + 10)
                 << QPoint(bubbleRect.right(), bubbleRect.top() + 5)
                 << QPoint(bubbleRect.right() - 6, bubbleRect.top() + 16);
        painter.drawPolygon(triangle);
    } else {
        //对方消息 - 白色气泡，左上角尖角
        painter.setBrush(QColor("#FFFFFF"));
        painter.setPen(QPen(QColor("#E0E0E0"), 1));
        painter.drawRoundedRect(bubbleRect.adjusted(6, 0, 0, 0), 8, 8);
        //左上角小三角
        QPolygon triangle;
        triangle << QPoint(bubbleRect.left() + 6, bubbleRect.top() + 10)
                 << QPoint(bubbleRect.left(), bubbleRect.top() + 5)
                 << QPoint(bubbleRect.left() + 6, bubbleRect.top() + 16);
        painter.drawPolygon(triangle);
    }

    //绘制文字
    if(m_side == Right){
        painter.setPen(Qt::white);
    } else {
        painter.setPen(QColor("#333333"));
    }
    QFont font;
    font.setPointSize(10);
    painter.setFont(font);

    int offsetX = (m_side == Right) ? 0 : 6;
    QRect textRect(m_padding + offsetX, m_padding,
                   bubbleRect.width() - m_padding * 2 - 6,
                   bubbleRect.height() - m_padding * 2);
    painter.drawText(textRect, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, m_text);
}

void BubbleWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
}

//===================== MessageRow 实现 =====================

//创建文件图标气泡(仿微信风格)
static QWidget* createFileBubble(const ChatMessage& msg, bool isMine, ChatWidget* chatWidget)
{
    QWidget* fileWidget = new QWidget;
    fileWidget->setFixedSize(240, 80);
    fileWidget->setCursor(Qt::PointingHandCursor);

    QString bgColor = isMine ? "#07C160" : "#FFFFFF";
    QString textColor = isMine ? "#FFFFFF" : "#333333";
    QString subColor = isMine ? "rgba(255,255,255,180)" : "#999999";
    QString borderColor = isMine ? "transparent" : "#E0E0E0";

    fileWidget->setStyleSheet(
        QString("QWidget { background-color: %1; border: 1px solid %2; border-radius: 8px; }")
        .arg(bgColor).arg(borderColor)
    );

    QHBoxLayout* layout = new QHBoxLayout(fileWidget);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(10);

    //文件类型图标(根据扩展名显示不同颜色)
    QString ext = QFileInfo(msg.fileName).suffix().toLower();
    QString iconColor = "#4A90D9"; //默认蓝色
    QString iconText = ext.isEmpty() ? "?" : ext.left(4).toUpper();
    if(ext == "doc" || ext == "docx") { iconColor = "#2B579A"; iconText = "W"; }
    else if(ext == "xls" || ext == "xlsx") { iconColor = "#217346"; iconText = "X"; }
    else if(ext == "ppt" || ext == "pptx") { iconColor = "#D24726"; iconText = "P"; }
    else if(ext == "pdf") { iconColor = "#E74C3C"; iconText = "PDF"; }
    else if(ext == "txt") { iconColor = "#95A5A6"; iconText = "T"; }
    else if(ext == "zip" || ext == "rar" || ext == "7z") { iconColor = "#F39C12"; iconText = "ZIP"; }
    else if(ext == "mp3" || ext == "wav" || ext == "flac") { iconColor = "#9B59B6"; iconText = "♪"; }
    else if(ext == "mp4" || ext == "avi" || ext == "mkv") { iconColor = "#E67E22"; iconText = "▶"; }
    else if(ext == "jpg" || ext == "png" || ext == "gif" || ext == "bmp") { iconColor = "#27AE60"; iconText = "IMG"; }

    //左侧文件类型图标
    QLabel* iconLabel = new QLabel(iconText);
    iconLabel->setFixedSize(48, 56);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setStyleSheet(
        QString("QLabel { background-color: %1; color: white; border-radius: 6px; "
                "font-size: 12px; font-weight: bold; }").arg(iconColor)
    );
    layout->addWidget(iconLabel);

    //右侧文件信息
    QWidget* infoWidget = new QWidget;
    infoWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(4);

    //文件名(最多两行)
    QLabel* lb_name = new QLabel(msg.fileName);
    lb_name->setStyleSheet(QString("color: %1; font-size: 13px; font-weight: bold; border: none; background: transparent;").arg(textColor));
    lb_name->setWordWrap(true);
    lb_name->setMaximumHeight(36);
    infoLayout->addWidget(lb_name);

    //文件大小
    QString sizeStr = FileInfo::getSize(msg.fileSize);
    QLabel* lb_size = new QLabel(sizeStr);
    lb_size->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(subColor));
    infoLayout->addWidget(lb_size);

    layout->addWidget(infoWidget, 1);

    //存储消息数据到widget属性，方便点击时获取
    fileWidget->setProperty("msgType", msg.msgType);
    fileWidget->setProperty("fileId", msg.fileId);
    fileWidget->setProperty("fileName", msg.fileName);
    fileWidget->setProperty("fileSize", msg.fileSize);
    fileWidget->setProperty("fileDir", msg.fileDir);
    fileWidget->setProperty("fileFromUserId", msg.fileFromUserId);
    fileWidget->setProperty("isMine", isMine);

    //安装事件过滤器处理点击
    fileWidget->installEventFilter(chatWidget);

    return fileWidget;
}

MessageRow::MessageRow(bool isMine, const QString &text, const QString &time,
                        const QColor &avatarColor, const QString &avatarInitial,
                        QWidget *parent)
    : QWidget(parent), m_bubble(nullptr), m_fileBubble(nullptr)
{
    setStyleSheet("background: transparent;");

    QHBoxLayout* rowLayout = new QHBoxLayout;
    rowLayout->setContentsMargins(16, 4, 16, 4);
    rowLayout->setSpacing(8);

    AvatarLabel* avatar = new AvatarLabel;
    avatar->setColor(avatarColor);
    avatar->setInitial(avatarInitial);

    BubbleWidget::BubbleSide side = isMine ? BubbleWidget::Right : BubbleWidget::Left;
    m_bubble = new BubbleWidget(text, side);

    QLabel* lb_time = new QLabel(time);
    lb_time->setStyleSheet("color: #BBBBBB; font-size: 10px; border: none;");
    lb_time->setAlignment(Qt::AlignCenter);

    QVBoxLayout* colLayout = new QVBoxLayout;
    colLayout->setSpacing(2);
    colLayout->setContentsMargins(0, 0, 0, 0);

    if(isMine){
        QHBoxLayout* timeRow = new QHBoxLayout;
        timeRow->setContentsMargins(0, 0, 60, 0);
        timeRow->addStretch();
        timeRow->addWidget(lb_time);
        colLayout->addLayout(timeRow);

        rowLayout->addStretch();
        rowLayout->addWidget(m_bubble);
        rowLayout->addWidget(avatar);
        colLayout->addLayout(rowLayout);
    } else {
        QHBoxLayout* timeRow = new QHBoxLayout;
        timeRow->setContentsMargins(52, 0, 0, 0);
        timeRow->addWidget(lb_time);
        timeRow->addStretch();
        colLayout->addLayout(timeRow);

        rowLayout->addWidget(avatar);
        rowLayout->addWidget(m_bubble);
        rowLayout->addStretch();
        colLayout->addLayout(rowLayout);
    }

    setLayout(colLayout);
}

//支持ChatMessage的构造函数(处理文本和文件消息)
MessageRow::MessageRow(bool isMine, const ChatMessage &msg, const QString &time,
                        const QColor &avatarColor, const QString &avatarInitial,
                        QWidget *parent)
    : QWidget(parent), m_bubble(nullptr), m_fileBubble(nullptr)
{
    setStyleSheet("background: transparent;");

    QHBoxLayout* rowLayout = new QHBoxLayout;
    rowLayout->setContentsMargins(16, 4, 16, 4);
    rowLayout->setSpacing(8);

    AvatarLabel* avatar = new AvatarLabel;
    avatar->setColor(avatarColor);
    avatar->setInitial(avatarInitial);

    QLabel* lb_time = new QLabel(time);
    lb_time->setStyleSheet("color: #BBBBBB; font-size: 10px; border: none;");
    lb_time->setAlignment(Qt::AlignCenter);

    QVBoxLayout* colLayout = new QVBoxLayout;
    colLayout->setSpacing(2);
    colLayout->setContentsMargins(0, 0, 0, 0);

    //群聊文件消息显示发送者名字
    if(!isMine && msg.isGroupMsg && msg.msgType == MSG_FILE){
        QLabel* lb_sender = new QLabel(msg.fromName);
        lb_sender->setStyleSheet("color: #888888; font-size: 11px; border: none;");
        QHBoxLayout* senderRow = new QHBoxLayout;
        senderRow->setContentsMargins(52, 0, 0, 0);
        senderRow->addWidget(lb_sender);
        senderRow->addStretch();
        colLayout->addLayout(senderRow);
    }
    //群聊文本消息在内容前加发送者名称
    QString displayText = msg.content;
    if(!isMine && msg.isGroupMsg && msg.msgType == MSG_TEXT){
        displayText = msg.fromName + ": " + msg.content;
    }

    //根据消息类型创建气泡
    if(msg.msgType == MSG_FILE){
        //文件消息 - 创建文件图标气泡
        //查找ChatWidget祖先（用于文件气泡点击事件）
        ChatWidget* chatWidget = nullptr;
        QWidget* p = parentWidget();
        while(p){
            chatWidget = qobject_cast<ChatWidget*>(p);
            if(chatWidget) break;
            p = p->parentWidget();
        }
        m_fileBubble = createFileBubble(msg, isMine, chatWidget);
        if(isMine){
            QHBoxLayout* timeRow = new QHBoxLayout;
            timeRow->setContentsMargins(0, 0, 60, 0);
            timeRow->addStretch();
            timeRow->addWidget(lb_time);
            colLayout->addLayout(timeRow);

            rowLayout->addStretch();
            rowLayout->addWidget(m_fileBubble);
            rowLayout->addWidget(avatar);
            colLayout->addLayout(rowLayout);
        } else {
            QHBoxLayout* timeRow = new QHBoxLayout;
            timeRow->setContentsMargins(52, 0, 0, 0);
            timeRow->addWidget(lb_time);
            timeRow->addStretch();
            colLayout->addLayout(timeRow);

            rowLayout->addWidget(avatar);
            rowLayout->addWidget(m_fileBubble);
            rowLayout->addStretch();
            colLayout->addLayout(rowLayout);
        }
    } else {
        //文本消息 - 使用普通文字气泡
        BubbleWidget::BubbleSide side = isMine ? BubbleWidget::Right : BubbleWidget::Left;
        m_bubble = new BubbleWidget(displayText, side);

        if(isMine){
            QHBoxLayout* timeRow = new QHBoxLayout;
            timeRow->setContentsMargins(0, 0, 60, 0);
            timeRow->addStretch();
            timeRow->addWidget(lb_time);
            colLayout->addLayout(timeRow);

            rowLayout->addStretch();
            rowLayout->addWidget(m_bubble);
            rowLayout->addWidget(avatar);
            colLayout->addLayout(rowLayout);
        } else {
            QHBoxLayout* timeRow = new QHBoxLayout;
            timeRow->setContentsMargins(52, 0, 0, 0);
            timeRow->addWidget(lb_time);
            timeRow->addStretch();
            colLayout->addLayout(timeRow);

            rowLayout->addWidget(avatar);
            rowLayout->addWidget(m_bubble);
            rowLayout->addStretch();
            colLayout->addLayout(rowLayout);
        }
    }

    setLayout(colLayout);
}

//===================== ChatWidget 实现 =====================

bool ChatWidget::eventFilter(QObject* watched, QEvent* event)
{
    if(event->type() == QEvent::MouseButtonRelease){
        QWidget* widget = qobject_cast<QWidget*>(watched);
        if(widget && widget->property("msgType").isValid() && widget->property("msgType").toInt() == MSG_FILE){
            bool isMine = widget->property("isMine").toBool();
            //自己的文件消息不做保存操作，只有接收方才需要点击保存
            if(!isMine){
                ChatMessage msg;
                msg.msgType = MSG_FILE;
                msg.fileId = widget->property("fileId").toInt();
                msg.fileName = widget->property("fileName").toString();
                msg.fileSize = widget->property("fileSize").toInt();
                msg.fileDir = widget->property("fileDir").toString();
                msg.fileFromUserId = widget->property("fileFromUserId").toInt();
                on_saveFileToCloud(msg);
            }
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

ChatWidget::ChatWidget(QWidget *parent)
    : QWidget(parent), m_userId(0), m_currentChatFriendId(-1), m_currentChatGroupId(-1), m_isGroupChat(false)
    , m_menuSendFile(nullptr), m_cloudFileDialog(nullptr), m_cloudFileTree(nullptr)
    , m_saveDirDialog(nullptr), m_saveDirTree(nullptr), m_currentCloudDir("/")
    , m_loadingHistory(false)
{
    setupUI();
}

ChatWidget::~ChatWidget()
{
}

void ChatWidget::setupUI()
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    //========= 左侧面板（Tab切换：好友/群聊）=========
    m_leftPanel = new QWidget;
    m_leftPanel->setMinimumWidth(180);
    m_leftPanel->setMaximumWidth(400);
    m_leftPanel->setStyleSheet("QWidget { background-color: #FFFFFF; }");

    QVBoxLayout* leftMainLayout = new QVBoxLayout(m_leftPanel);
    leftMainLayout->setSpacing(0);
    leftMainLayout->setContentsMargins(0, 0, 0, 0);

    //Tab控件
    m_leftTab = new QTabWidget;
    m_leftTab->setStyleSheet(
        "QTabWidget::pane { border: none; }"
        "QTabBar::tab { background-color: #F7F7F7; color: #666666; padding: 8px 16px; font-size: 13px; border: none; }"
        "QTabBar::tab:selected { background-color: #FFFFFF; color: #07C160; font-weight: bold; border-bottom: 2px solid #07C160; }"
        "QTabBar::tab:hover { color: #07C160; }"
    );

    //========= 好友Tab =========
    QWidget* friendTab = new QWidget;
    QVBoxLayout* friendTabLayout = new QVBoxLayout(friendTab);
    friendTabLayout->setSpacing(0);
    friendTabLayout->setContentsMargins(0, 0, 0, 0);

    //搜索栏
    QWidget* searchPanel = new QWidget;
    searchPanel->setFixedHeight(48);
    searchPanel->setStyleSheet("background-color: #F7F7F7;");
    QHBoxLayout* searchLayout = new QHBoxLayout(searchPanel);
    searchLayout->setContentsMargins(12, 8, 12, 8);

    m_le_search = new QLineEdit;
    m_le_search->setPlaceholderText("搜索好友...");
    m_le_search->setFixedHeight(30);
    m_le_search->setStyleSheet(
        "QLineEdit { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 15px;"
        "   padding: 0 12px; color: #333333; font-size: 12px; }"
        "QLineEdit::placeholder { color: #BBBBBB; }"
    );
    searchLayout->addWidget(m_le_search);

    m_pb_addFriend = new QPushButton;
    m_pb_addFriend->setFixedSize(30, 30);
    m_pb_addFriend->setToolTip("添加好友");
    m_pb_addFriend->setText("+");
    m_pb_addFriend->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 15px;"
        "   color: #333333; font-size: 16px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F0F0F0; }"
    );
    searchLayout->addWidget(m_pb_addFriend);

    friendTabLayout->addWidget(searchPanel);

    //好友列表
    m_friendList = new QListWidget;
    m_friendList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_friendList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_friendList->setStyleSheet(
        "QListWidget { background-color: #FFFFFF; border: none; outline: none; }"
        "QListWidget::item { padding: 10px 12px; border-bottom: 1px solid #F0F0F0; }"
        "QListWidget::item:hover { background-color: #F5F5F5; }"
        "QListWidget::item:selected { background-color: #E8E8E8; }"
        "QScrollBar:vertical { background: #FFFFFF; width: 4px; border: none; }"
        "QScrollBar::handle:vertical { background: #CCCCCC; border-radius: 2px; min-height: 30px; }"
    );
    friendTabLayout->addWidget(m_friendList);

    //========= 群聊Tab =========
    m_groupPanel = new QWidget;
    QVBoxLayout* groupTabLayout = new QVBoxLayout(m_groupPanel);
    groupTabLayout->setSpacing(0);
    groupTabLayout->setContentsMargins(0, 0, 0, 0);

    //群操作栏
    QWidget* groupOpsPanel = new QWidget;
    groupOpsPanel->setFixedHeight(48);
    groupOpsPanel->setStyleSheet("background-color: #F7F7F7;");
    QHBoxLayout* groupOpsLayout = new QHBoxLayout(groupOpsPanel);
    groupOpsLayout->setContentsMargins(12, 8, 12, 8);
    groupOpsLayout->setSpacing(6);

    m_pb_createGroup = new QPushButton("建群");
    m_pb_createGroup->setFixedHeight(30);
    m_pb_createGroup->setStyleSheet(
        "QPushButton { background-color: #07C160; color: white; border: none; border-radius: 6px;"
        "   font-size: 12px; font-weight: bold; padding: 0 12px; }"
        "QPushButton:hover { background-color: #06AD56; }"
    );
    groupOpsLayout->addWidget(m_pb_createGroup);

    groupTabLayout->addWidget(groupOpsPanel);

    //群列表
    m_groupList = new QListWidget;
    m_groupList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_groupList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_groupList->setStyleSheet(
        "QListWidget { background-color: #FFFFFF; border: none; outline: none; }"
        "QListWidget::item { padding: 10px 12px; border-bottom: 1px solid #F0F0F0; }"
        "QListWidget::item:hover { background-color: #F5F5F5; }"
        "QListWidget::item:selected { background-color: #E8E8E8; }"
        "QScrollBar:vertical { background: #FFFFFF; width: 4px; border: none; }"
        "QScrollBar::handle:vertical { background: #CCCCCC; border-radius: 2px; min-height: 30px; }"
    );
    groupTabLayout->addWidget(m_groupList);

    //添加Tab
    m_leftTab->addTab(friendTab, "好友");
    m_leftTab->addTab(m_groupPanel, "群聊");

    leftMainLayout->addWidget(m_leftTab);

    //========= 右侧聊天区域 =========
    m_rightPanel = new QWidget;
    m_rightPanel->setStyleSheet("background-color: #F5F5F5;");

    QVBoxLayout* rightLayout = new QVBoxLayout(m_rightPanel);
    rightLayout->setSpacing(0);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    //聊天标题栏
    QWidget* titleBar = new QWidget;
    titleBar->setFixedHeight(56);
    titleBar->setStyleSheet("background-color: #F0F0F0; border-bottom: 1px solid #E0E0E0;");
    QHBoxLayout* titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(16, 0, 16, 0);

    m_lb_chatTitle = new QLabel;
    m_lb_chatTitle->setStyleSheet("color: #333333; font-size: 15px; font-weight: bold;");
    titleLayout->addWidget(m_lb_chatTitle);

    m_lb_chatStatus = new QLabel;
    m_lb_chatStatus->setStyleSheet("color: #999999; font-size: 12px;");
    titleLayout->addWidget(m_lb_chatStatus);
    titleLayout->addStretch();

    //群成员信息按钮（仅群聊时可见）
    m_pb_groupInfo = new QPushButton("⋯");
    m_pb_groupInfo->setFixedSize(32, 32);
    m_pb_groupInfo->setToolTip("群成员");
    m_pb_groupInfo->hide();
    m_pb_groupInfo->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; font-size: 18px; color: #666666; }"
        "QPushButton:hover { background-color: #E0E0E0; border-radius: 4px; }"
    );
    titleLayout->addWidget(m_pb_groupInfo);

    rightLayout->addWidget(titleBar);

    //聊天记录区域 —— 使用 QScrollArea + QVBoxLayout
    m_scrollArea = new QScrollArea;
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(
        "QScrollArea { background-color: #F5F5F5; border: none; }"
        "QScrollBar:vertical { background: #F5F5F5; width: 4px; border: none; }"
        "QScrollBar::handle:vertical { background: #CCCCCC; border-radius: 2px; min-height: 30px; }"
    );

    m_scrollContent = new QWidget;
    m_scrollContent->setStyleSheet("background-color: #F5F5F5;");

    m_msgLayout = new QVBoxLayout(m_scrollContent);
    m_msgLayout->setSpacing(0);
    m_msgLayout->setContentsMargins(0, 10, 0, 10);
    m_msgLayout->addStretch();  //底部弹簧，让消息从顶部开始排列

    m_scrollArea->setWidget(m_scrollContent);
    rightLayout->addWidget(m_scrollArea, 1);

    //监听滚动条，滚动到顶部时加载更多历史记录
    connect(m_scrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int value){
        if(value <= 0 && !m_loadingHistory){
            //滚动到顶部，尝试加载更多历史
            int chatId = m_isGroupChat ? -m_currentChatGroupId : m_currentChatFriendId;
            if(chatId == 0 || chatId == -1) return;
            //检查是否还有更多历史
            if(m_mapChatHasMore.value(chatId, true) == false) return;
            m_loadingHistory = true;
            int page = m_mapChatHistoryPage.value(chatId, 0) + 1;
            Q_EMIT SIG_getChatHistory(chatId, page);
        }
    });

    //分割线
    QFrame* separator = new QFrame;
    separator->setFixedHeight(1);
    separator->setStyleSheet("background-color: #E0E0E0;");
    rightLayout->addWidget(separator);

    //输入区域
    QWidget* inputPanel = new QWidget;
    inputPanel->setFixedHeight(140);
    inputPanel->setStyleSheet("background-color: #FFFFFF;");

    QVBoxLayout* inputLayout = new QVBoxLayout(inputPanel);
    inputLayout->setSpacing(6);
    inputLayout->setContentsMargins(16, 8, 16, 10);

    //工具栏
    QWidget* toolBar = new QWidget;
    toolBar->setFixedHeight(28);
    QHBoxLayout* toolLayout = new QHBoxLayout(toolBar);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(8);

    m_pb_sendFile = new QPushButton;
    m_pb_sendFile->setFixedSize(28, 28);
    m_pb_sendFile->setToolTip("发送文件");
    m_pb_sendFile->setText("📎");
    m_pb_sendFile->setStyleSheet(
        "QPushButton { border: none; background-color: transparent; }"
        "QPushButton:hover { background-color: #E8E8E8; border-radius: 4px; }"
    );
    toolLayout->addWidget(m_pb_sendFile);

    //发送文件菜单
    m_menuSendFile = new QMenu(this);
    QAction* actionCloudFile = m_menuSendFile->addAction("从网盘选择文件");
    //QAction* actionLocalFile = m_menuSendFile->addAction("从本地选择文件"); //暂不实现
    connect(actionCloudFile, &QAction::triggered, this, &ChatWidget::on_sendCloudFile);
    //connect(actionLocalFile, &QAction::triggered, this, &ChatWidget::on_sendLocalFile);

    toolLayout->addStretch();

    inputLayout->addWidget(toolBar);

    //输入框
    m_te_input = new QTextEdit;
    m_te_input->setFixedHeight(50);
    m_te_input->setPlaceholderText("输入消息，Enter发送...");
    m_te_input->setStyleSheet(
        "QTextEdit { background-color: #FFFFFF; border: 1px solid #E0E0E0;"
        "   border-radius: 6px; padding: 8px 12px; font-size: 14px; color: #333333; }"
    );
    inputLayout->addWidget(m_te_input);

    //发送按钮
    QHBoxLayout* sendLayout = new QHBoxLayout;
    sendLayout->addStretch();

    m_pb_send = new QPushButton("发送");
    m_pb_send->setFixedSize(80, 32);
    m_pb_send->setStyleSheet(
        "QPushButton { background-color: #07C160; color: white; border: none;"
        "   border-radius: 6px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #06AD56; }"
        "QPushButton:pressed { background-color: #059A4C; }"
    );
    sendLayout->addWidget(m_pb_send);

    inputLayout->addLayout(sendLayout);
    rightLayout->addWidget(inputPanel);

    //========= 占位页面 =========
    m_placeholder = new QWidget;
    m_placeholder->setStyleSheet("background-color: #F5F5F5;");

    QVBoxLayout* placeholderLayout = new QVBoxLayout(m_placeholder);
    placeholderLayout->setAlignment(Qt::AlignCenter);

    QLabel* lb_hint = new QLabel;
    lb_hint->setText("...");
    lb_hint->setAlignment(Qt::AlignCenter);
    lb_hint->setStyleSheet("color: #CCCCCC; font-size: 72px; border: none;");
    placeholderLayout->addWidget(lb_hint);

    QLabel* lb_text = new QLabel("选择好友开始聊天");
    lb_text->setAlignment(Qt::AlignCenter);
    lb_text->setStyleSheet("color: #BBBBBB; font-size: 16px; border: none; margin-top: 10px;");
    placeholderLayout->addWidget(lb_text);

    //========= QSplitter 组合 =========
    m_splitter = new QSplitter(Qt::Horizontal);
    m_splitter->setHandleWidth(4);
    m_splitter->setStyleSheet(
        "QSplitter::handle { background: #E0E0E0; }"
        "QSplitter::handle:hover { background: #07C160; }"
    );
    m_splitter->addWidget(m_leftPanel);
    m_splitter->addWidget(m_placeholder);
    m_splitter->addWidget(m_rightPanel);
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 0);
    m_splitter->setStretchFactor(2, 1);
    m_splitter->setSizes(QList<int>{260, 0, 1000});

    m_rightPanel->hide();

    mainLayout->addWidget(m_splitter);

    //========= 群成员信息面板（仿微信右侧滑出）=========
    m_groupInfoPanelVisible = false;
    m_groupInfoPanel = new QWidget;
    m_groupInfoPanel->setFixedWidth(260);
    m_groupInfoPanel->setStyleSheet("QWidget { background-color: #FFFFFF; }");
    m_groupInfoPanel->hide();

    QVBoxLayout* groupInfoLayout = new QVBoxLayout(m_groupInfoPanel);
    groupInfoLayout->setSpacing(0);
    groupInfoLayout->setContentsMargins(0, 0, 0, 0);

    //面板标题栏
    QWidget* infoTitleBar = new QWidget;
    infoTitleBar->setFixedHeight(56);
    infoTitleBar->setStyleSheet("background-color: #F0F0F0; border-bottom: 1px solid #E0E0E0;");
    QHBoxLayout* infoTitleLayout = new QHBoxLayout(infoTitleBar);
    infoTitleLayout->setContentsMargins(16, 0, 16, 0);

    QLabel* lb_infoTitle = new QLabel("群成员");
    lb_infoTitle->setStyleSheet("color: #333333; font-size: 15px; font-weight: bold; border: none;");
    infoTitleLayout->addWidget(lb_infoTitle);
    infoTitleLayout->addStretch();

    QPushButton* pb_closeInfo = new QPushButton("✕");
    pb_closeInfo->setFixedSize(28, 28);
    pb_closeInfo->setStyleSheet(
        "QPushButton { background-color: transparent; border: none; font-size: 14px; color: #999999; }"
        "QPushButton:hover { color: #333333; }"
    );
    infoTitleLayout->addWidget(pb_closeInfo);
    connect(pb_closeInfo, &QPushButton::clicked, this, [this](){ showGroupInfoPanel(false); });

    groupInfoLayout->addWidget(infoTitleBar);

    //成员滚动区域
    m_groupMemberScroll = new QScrollArea;
    m_groupMemberScroll->setWidgetResizable(true);
    m_groupMemberScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_groupMemberScroll->setStyleSheet(
        "QScrollArea { background-color: #FFFFFF; border: none; }"
        "QScrollBar:vertical { background: #FFFFFF; width: 4px; border: none; }"
        "QScrollBar::handle:vertical { background: #CCCCCC; border-radius: 2px; min-height: 30px; }"
    );

    m_groupMemberGridWidget = new QWidget;
    m_groupMemberGridWidget->setStyleSheet("background-color: #FFFFFF;");
    m_groupMemberGridLayout = new QGridLayout(m_groupMemberGridWidget);
    m_groupMemberGridLayout->setSpacing(8);
    m_groupMemberGridLayout->setContentsMargins(16, 12, 16, 12);
    m_groupMemberGridLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    m_groupMemberScroll->setWidget(m_groupMemberGridWidget);
    groupInfoLayout->addWidget(m_groupMemberScroll, 1);

    //分割线
    QFrame* infoSeparator = new QFrame;
    infoSeparator->setFixedHeight(1);
    infoSeparator->setStyleSheet("background-color: #E0E0E0;");
    groupInfoLayout->addWidget(infoSeparator);

    //邀请入群按钮
    QPushButton* pb_invite = new QPushButton("＋ 邀请好友入群");
    pb_invite->setFixedHeight(40);
    pb_invite->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #07C160; border: none; "
        "font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F5F5F5; }"
    );
    connect(pb_invite, &QPushButton::clicked, this, &ChatWidget::on_pb_addGroupMember_clicked);
    groupInfoLayout->addWidget(pb_invite);

    //退群按钮
    QPushButton* pb_leave = new QPushButton("退出群聊");
    pb_leave->setFixedHeight(40);
    pb_leave->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #FF4444; border: none; "
        "font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #FFF0F0; }"
    );
    connect(pb_leave, &QPushButton::clicked, this, &ChatWidget::on_pb_leaveGroup_clicked);
    groupInfoLayout->addWidget(pb_leave);

    //========= 信号连接 =========
    connect(m_friendList, &QListWidget::itemClicked, this, &ChatWidget::on_friendList_itemClicked);
    connect(m_pb_addFriend, &QPushButton::clicked, this, &ChatWidget::on_pb_addFriend_clicked);
    connect(m_pb_send, &QPushButton::clicked, this, &ChatWidget::on_pb_send_clicked);
    connect(m_groupList, &QListWidget::itemClicked, this, &ChatWidget::on_groupList_itemClicked);
    connect(m_pb_createGroup, &QPushButton::clicked, this, &ChatWidget::on_pb_createGroup_clicked);
    connect(m_pb_groupInfo, &QPushButton::clicked, this, &ChatWidget::on_pb_groupInfo_clicked);
    connect(m_pb_sendFile, &QPushButton::clicked, this, &ChatWidget::on_pb_sendFile_clicked);
}

void ChatWidget::setUserId(int id)
{
    m_userId = id;
}

QColor ChatWidget::generateColor(int id)
{
    int hue = (id * 37 + 60) % 360;
    return QColor::fromHsv(hue, 160, 200);
}

void ChatWidget::setFriendList(const QList<FriendInfo>& friends)
{
    m_friendList->clear();
    m_mapFriendInfo.clear();
    for(const FriendInfo& f : friends){
        addFriendToList(f);
    }
}

void ChatWidget::addFriendToList(const FriendInfo& info)
{
    m_mapFriendInfo[info.id] = info;
    if(!m_mapAvatarColor.contains(info.id)){
        m_mapAvatarColor[info.id] = generateColor(info.id);
    }

    QWidget* itemWidget = new QWidget;
    itemWidget->setFixedHeight(64);
    itemWidget->setStyleSheet("background: transparent;");

    QHBoxLayout* itemLayout = new QHBoxLayout(itemWidget);
    itemLayout->setContentsMargins(0, 0, 8, 0);
    itemLayout->setSpacing(10);

    AvatarLabel* avatar = new AvatarLabel;
    avatar->setColor(m_mapAvatarColor[info.id]);
    avatar->setInitial(info.name.left(1));
    itemLayout->addWidget(avatar);

    QWidget* infoWidget = new QWidget;
    infoWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 6, 0, 6);
    infoLayout->setSpacing(4);

    QHBoxLayout* nameLayout = new QHBoxLayout;
    nameLayout->setSpacing(6);

    QLabel* lb_name = new QLabel(info.name);
    lb_name->setStyleSheet("color: #333333; font-size: 14px; font-weight: bold; border: none;");
    nameLayout->addWidget(lb_name);

    QLabel* lb_dot = new QLabel;
    lb_dot->setFixedSize(8, 8);
    if(info.online){
        lb_dot->setStyleSheet("background-color: #07C160; border-radius: 4px; border: none;");
    } else {
        lb_dot->setStyleSheet("background-color: #666666; border-radius: 4px; border: none;");
    }
    nameLayout->addWidget(lb_dot);
    nameLayout->addStretch();
    infoLayout->addLayout(nameLayout);

    QLabel* lb_preview = new QLabel("暂无消息");
    lb_preview->setStyleSheet("color: #999999; font-size: 12px; border: none;");
    lb_preview->setMaximumWidth(150);
    lb_preview->setProperty("friendId", info.id);
    infoLayout->addWidget(lb_preview);

    itemLayout->addWidget(infoWidget, 1);

    QListWidgetItem* item = new QListWidgetItem(m_friendList);
    item->setData(Qt::UserRole, info.id);
    item->setSizeHint(QSize(0, 64));
    m_friendList->setItemWidget(item, itemWidget);
}

void ChatWidget::updateFriendItem(int friendid, const QString& lastMsg)
{
    for(int i = 0; i < m_friendList->count(); ++i){
        QListWidgetItem* item = m_friendList->item(i);
        if(item->data(Qt::UserRole).toInt() == friendid){
            QWidget* w = m_friendList->itemWidget(item);
            if(w){
                QList<QLabel*> labels = w->findChildren<QLabel*>();
                for(QLabel* lb : labels){
                    if(lb->property("friendId").isValid()){
                        QString display = lastMsg.length() > 20 ? lastMsg.left(20) + "..." : lastMsg;
                        lb->setText(display);
                        break;
                    }
                }
            }
            break;
        }
    }
}

void ChatWidget::recvChatMsg(int fromid, const QString& fromName, const QString& content, const QString& time)
{
    ChatMessage msg;
    msg.fromId = fromid;
    msg.fromName = fromName;
    msg.content = content;
    msg.time = time;
    msg.isMine = false;

    //检查是否为文件消息
    if(content.startsWith("[FILE]")){
        msg = ChatMessage::fromContentJson(msg);
    }

    appendMessage(fromid, msg);

    //更新预览文本
    QString preview = (msg.msgType == MSG_FILE) ? "[文件] " + msg.fileName : content;
    updateFriendItem(fromid, preview);

    if(m_currentChatFriendId == fromid){
        addMessageRow(msg);
        scrollToBottom();
    }
}

void ChatWidget::recvOfflineMessages(const QList<ChatMessage>& messages)
{
    for(const ChatMessage& msg : messages){
        ChatMessage offlineMsg = msg;
        offlineMsg.isMine = false;
        //解析文件消息
        if(offlineMsg.content.startsWith("[FILE]")){
            offlineMsg = ChatMessage::fromContentJson(offlineMsg);
        }
        //去重：检查是否已存在相同时间+发送者的消息
        bool exists = false;
        if(m_mapChatHistory.contains(msg.fromId)){
            const QList<ChatMessage>& history = m_mapChatHistory[msg.fromId];
            for(const ChatMessage& m : history){
                if(m.fromId == msg.fromId && m.time == msg.time && m.content == msg.content){
                    exists = true;
                    break;
                }
            }
        }
        if(!exists){
            appendMessage(msg.fromId, offlineMsg);
        }
    }
    if(m_currentChatFriendId >= 0){
        displayChatHistory(m_currentChatFriendId);
    }
}

void ChatWidget::setAllChatHistory(const QMap<int, QList<ChatMessage>>& history)
{
    m_mapChatHistory = history;
    //解析文件消息并更新预览
    for(auto it = history.begin(); it != history.end(); ++it){
        //解析文件消息
        QList<ChatMessage>& msgList = m_mapChatHistory[it.key()];
        for(int i = 0; i < msgList.size(); ++i){
            if(msgList[i].content.startsWith("[FILE]")){
                msgList[i] = ChatMessage::fromContentJson(msgList[i]);
            }
        }
        if(!it.value().isEmpty()){
            ChatMessage lastMsg = msgList.last();
            QString preview = (lastMsg.msgType == MSG_FILE) ? "[文件] " + lastMsg.fileName : lastMsg.content;
            updateFriendItem(it.key(), preview);
        }
    }
    if(m_currentChatFriendId >= 0){
        displayChatHistory(m_currentChatFriendId);
    }
}

void ChatWidget::updateFriendOnlineStatus(int friendid, bool online)
{
    //更新内存中的好友信息
    if(m_mapFriendInfo.contains(friendid)){
        m_mapFriendInfo[friendid].online = online;
    }

    //更新好友列表中的在线状态圆点
    for(int i = 0; i < m_friendList->count(); ++i){
        QListWidgetItem* item = m_friendList->item(i);
        if(item->data(Qt::UserRole).toInt() == friendid){
            QWidget* w = m_friendList->itemWidget(item);
            if(w){
                //查找名字布局中的圆点标签（第二个QLabel在nameLayout中）
                QList<QLabel*> labels = w->findChildren<QLabel*>();
                //名字标签是第一个，圆点是第二个（带有特定样式）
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

    //如果当前正在查看该好友的聊天，更新标题栏状态
    if(m_currentChatFriendId == friendid){
        m_lb_chatStatus->setText(online ? "在线" : "离线");
        m_lb_chatStatus->setStyleSheet(
            online ? "color: #07C160; font-size: 12px;" : "color: #999999; font-size: 12px;"
        );
    }
}

void ChatWidget::on_pb_addFriend_clicked()
{
    QString keyword = QInputDialog::getText(this, "添加好友", "输入用户名搜索:");
    if(keyword.isEmpty()) return;
    Q_EMIT SIG_searchUser(keyword);
}

void ChatWidget::on_pb_send_clicked()
{
    if(m_isGroupChat){
        //群聊模式
        if(m_currentChatGroupId < 0){
            QMessageBox::about(this, "提示", "请先选择群聊");
            return;
        }
        QString content = m_te_input->toPlainText().trimmed();
        if(content.isEmpty()) return;

        ChatMessage msg;
        msg.fromId = m_userId;
        msg.fromName = "我";
        msg.content = content;
        msg.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        msg.isMine = true;
        msg.isGroupMsg = true;
        msg.groupId = m_currentChatGroupId;

        m_mapGroupChatHistory[m_currentChatGroupId].push_back(msg);
        addMessageRow(msg);
        scrollToBottom();
        updateGroupItem(m_currentChatGroupId, content);

        Q_EMIT SIG_sendGroupChatMsg(m_currentChatGroupId, content);
    } else {
        //私聊模式
        if(m_currentChatFriendId < 0){
            QMessageBox::about(this, "提示", "请先选择好友");
            return;
        }
        QString content = m_te_input->toPlainText().trimmed();
        if(content.isEmpty()) return;

        ChatMessage msg;
        msg.fromId = m_userId;
        msg.fromName = "我";
        msg.content = content;
        msg.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        msg.isMine = true;
        msg.isGroupMsg = false;
        msg.groupId = -1;

        appendMessage(m_currentChatFriendId, msg);
        addMessageRow(msg);
        scrollToBottom();
        updateFriendItem(m_currentChatFriendId, content);

        Q_EMIT SIG_sendChatMsg(m_currentChatFriendId, content);
    }
    m_te_input->clear();
}

void ChatWidget::on_friendList_itemClicked(QListWidgetItem* item)
{
    int friendid = item->data(Qt::UserRole).toInt();
    QString friendName = m_mapFriendInfo.contains(friendid) ? m_mapFriendInfo[friendid].name : "unknown";
    m_isGroupChat = false;
    m_currentChatGroupId = -1;
    switchToChat(friendid, friendName);
}

void ChatWidget::on_friendList_itemDoubleClicked(QListWidgetItem* item)
{
    Q_UNUSED(item);
}

void ChatWidget::switchToChat(int friendid, const QString& friendName)
{
    m_currentChatFriendId = friendid;

    m_placeholder->hide();
    m_rightPanel->show();

    m_lb_chatTitle->setText(friendName);
    bool online = m_mapFriendInfo.contains(friendid) && m_mapFriendInfo[friendid].online;
    m_lb_chatStatus->setText(online ? "在线" : "离线");
    m_lb_chatStatus->setStyleSheet(
        online ? "color: #07C160; font-size: 12px;" : "color: #999999; font-size: 12px;"
    );

    //私聊模式隐藏群信息按钮和面板
    m_pb_groupInfo->hide();
    if(m_groupInfoPanelVisible) showGroupInfoPanel(false);

    displayChatHistory(friendid);
}

void ChatWidget::displayChatHistory(int friendid)
{
    //清除所有消息行（保留底部的stretch）
    QLayoutItem* item;
    while((item = m_msgLayout->takeAt(0)) != nullptr){
        if(item->widget()){
            delete item->widget();
        }
        if(item->layout()){
            QLayoutItem* subItem;
            while((subItem = item->layout()->takeAt(0)) != nullptr){
                if(subItem->widget()) delete subItem->widget();
                delete subItem;
            }
            delete item->layout();
        }
        delete item;
    }

    //重新添加stretch
    m_msgLayout->addStretch();

    if(!m_mapChatHistory.contains(friendid)) return;

    const QList<ChatMessage>& msgList = m_mapChatHistory[friendid];
    for(const ChatMessage& msg : msgList){
        addMessageRow(msg);
    }

    scrollToBottom();
}

void ChatWidget::addMessageRow(const ChatMessage& msg)
{
    QColor avatarColor;
    QString avatarInitial;

    if(msg.isMine){
        avatarColor = QColor("#576B95");
        avatarInitial = "我";
    } else {
        if(msg.isGroupMsg){
            avatarColor = m_mapGroupAvatarColor.value(msg.groupId, QColor(100, 160, 220));
        } else {
            avatarColor = m_mapAvatarColor.value(msg.fromId, QColor(100, 160, 220));
        }
        avatarInitial = msg.fromName.left(1);
    }

    MessageRow* row = new MessageRow(msg.isMine, msg, msg.time,
                                      avatarColor, avatarInitial, m_scrollContent);

    //在stretch之前插入（stretch是最后一项）
    int stretchIndex = m_msgLayout->count() - 1;
    m_msgLayout->insertWidget(stretchIndex, row);
}

void ChatWidget::scrollToBottom()
{
    //延时滚动，等布局完成
    QTimer::singleShot(50, this, [this](){
        QScrollBar* bar = m_scrollArea->verticalScrollBar();
        bar->setValue(bar->maximum());
    });
}

void ChatWidget::prependChatHistory(int friendid, const QList<ChatMessage>& messages, bool hasMore)
{
    m_loadingHistory = false;
    m_mapChatHasMore[friendid] = hasMore;
    int page = m_mapChatHistoryPage.value(friendid, 0) + 1;
    m_mapChatHistoryPage[friendid] = page;

    if(messages.isEmpty()) return;

    //记录当前滚动位置，加载后恢复
    QScrollBar* bar = m_scrollArea->verticalScrollBar();
    int oldMax = bar->maximum();
    int oldValue = bar->value();

    //将消息插入到内存历史的前端
    bool isGroup = (friendid < 0);
    int chatId = friendid;
    QList<ChatMessage>& history = isGroup ? m_mapGroupChatHistory[-friendid] : m_mapChatHistory[friendid];

    //去重：服务端返回的最早一条消息，检查本地历史是否已存在
    int insertCount = messages.size();
    if(!history.isEmpty()){
        //从服务端返回的消息中跳过本地已有的（按时间+内容+发送者匹配）
        //简化处理：服务端返回的消息按时间正序，本地最早的一条可能重复
        for(int i = messages.size() - 1; i >= 0; --i){
            bool dup = false;
            for(int j = 0; j < history.size() && j < messages.size(); ++j){
                if(history[j].fromId == messages[i].fromId
                    && history[j].time == messages[i].time
                    && history[j].content == messages[i].content){
                    dup = true;
                    break;
                }
            }
            if(dup) insertCount--;
            else break;
        }
    }

    //将不重复的消息插入历史前端
    for(int i = 0; i < insertCount; ++i){
        history.insert(i, messages[i]);
    }

    //如果当前正在查看该好友/群的聊天，在UI顶部插入消息行
    int currentChatId = isGroup ? -friendid : friendid;
    bool isCurrentChat = (isGroup && m_isGroupChat && m_currentChatGroupId == currentChatId)
                         || (!isGroup && !m_isGroupChat && m_currentChatFriendId == currentChatId);

    if(isCurrentChat && insertCount > 0){
        //在布局最前面（stretch之前）插入消息行
        for(int i = insertCount - 1; i >= 0; --i){
            const ChatMessage& msg = messages[i];
            QColor avatarColor;
            QString avatarInitial;
            if(msg.isMine){
                avatarColor = QColor(7, 193, 96);
                avatarInitial = "我";
            } else {
                if(msg.isGroupMsg){
                    avatarColor = m_mapGroupAvatarColor.value(msg.groupId, QColor(100, 160, 220));
                } else {
                    avatarColor = m_mapAvatarColor.value(msg.fromId, QColor(100, 160, 220));
                }
                avatarInitial = msg.fromName.left(1);
            }

            MessageRow* row = new MessageRow(msg.isMine, msg, msg.time,
                                              avatarColor, avatarInitial, m_scrollContent);
            m_msgLayout->insertWidget(0, row);
        }

        //恢复滚动位置：保持看到原来的消息，不跳到顶部
        QTimer::singleShot(50, this, [this, oldMax, oldValue](){
            QScrollBar* bar = m_scrollArea->verticalScrollBar();
            int newMax = bar->maximum();
            bar->setValue(oldValue + (newMax - oldMax));
        });
    }
}

void ChatWidget::chatMsgSendFailed(int id, bool isGroup, const QString& msg)
{
    //移除最后一条发送的消息（文件消息发送失败，需要从历史中移除）
    if(isGroup){
        if(m_mapGroupChatHistory.contains(id) && !m_mapGroupChatHistory[id].isEmpty()){
            QList<ChatMessage>& history = m_mapGroupChatHistory[id];
            //移除最后一条自己发的文件消息
            for(int i = history.size() - 1; i >= 0; --i){
                if(history[i].isMine && history[i].msgType == MSG_FILE){
                    history.removeAt(i);
                    break;
                }
            }
            //如果正在查看该群，刷新显示
            if(m_isGroupChat && m_currentChatGroupId == id){
                displayGroupChatHistory(id);
            }
        }
    } else {
        if(m_mapChatHistory.contains(id) && !m_mapChatHistory[id].isEmpty()){
            QList<ChatMessage>& history = m_mapChatHistory[id];
            for(int i = history.size() - 1; i >= 0; --i){
                if(history[i].isMine && history[i].msgType == MSG_FILE){
                    history.removeAt(i);
                    break;
                }
            }
            if(m_currentChatFriendId == id){
                displayChatHistory(id);
            }
        }
    }

    QMessageBox::about(this, "发送失败", msg);
}

void ChatWidget::appendMessage(int friendid, const ChatMessage& msg)
{
    m_mapChatHistory[friendid].push_back(msg);
}

QString ChatWidget::getLastMessage(int friendid)
{
    if(m_mapChatHistory.contains(friendid) && !m_mapChatHistory[friendid].isEmpty()){
        return m_mapChatHistory[friendid].last().content;
    }
    return "暂无消息";
}

//===================== 群聊功能实现 =====================

void ChatWidget::on_pb_createGroup_clicked()
{
    QString groupname = QInputDialog::getText(this, "创建群聊", "输入群名称:");
    if(groupname.isEmpty()) return;
    Q_EMIT SIG_createGroup(groupname);
}

void ChatWidget::on_pb_addGroupMember_clicked()
{
    if(m_currentChatGroupId < 0){
        QMessageBox::about(this, "提示", "请先选择一个群");
        return;
    }

    //获取当前群名
    QString groupName = m_mapGroupInfo.contains(m_currentChatGroupId)
        ? m_mapGroupInfo[m_currentChatGroupId].groupname : "未知群";

    //获取已在群中的成员ID集合
    auto isMember = [this](int userid) -> bool {
        if(!m_mapGroupMembers.contains(m_currentChatGroupId)) return false;
        for(const GroupMemberInfo& m : m_mapGroupMembers[m_currentChatGroupId]){
            if(m.userid == userid) return true;
        }
        return false;
    };

    //创建好友选择对话框（仿微信风格）
    QDialog dlg(this);
    dlg.setWindowTitle("邀请好友入群");
    dlg.setMinimumSize(320, 450);
    dlg.setStyleSheet("QDialog { background-color: #F5F5F5; }");

    QVBoxLayout* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    //群名标签
    QLabel* lb_group = new QLabel(QString("群聊: %1").arg(groupName));
    lb_group->setStyleSheet("color: #07C160; font-size: 14px; font-weight: bold; border: none;");
    layout->addWidget(lb_group);

    QLabel* lb_hint = new QLabel("选择要邀请的好友:");
    lb_hint->setStyleSheet("color: #666666; font-size: 12px; border: none;");
    layout->addWidget(lb_hint);

    //好友列表（带复选框）
    QListWidget* friendListWidget = new QListWidget;
    friendListWidget->setStyleSheet(
        "QListWidget { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 6px; outline: none; }"
        "QListWidget::item { padding: 8px 12px; border-bottom: 1px solid #F0F0F0; }"
        "QListWidget::item:hover { background-color: #F5F5F5; }"
    );

    bool hasAvailableFriends = false;
    for(auto it = m_mapFriendInfo.begin(); it != m_mapFriendInfo.end(); ++it){
        if(isMember(it.key())) continue; //跳过已在群中的好友
        hasAvailableFriends = true;

        QListWidgetItem* item = new QListWidgetItem(
            QString("%1 (ID:%2)").arg(it.value().name).arg(it.key()),
            friendListWidget
        );
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setData(Qt::UserRole, it.key());
    }

    if(!hasAvailableFriends){
        QLabel* lb_noFriends = new QLabel("没有可邀请的好友\n（所有好友已在本群中）");
        lb_noFriends->setStyleSheet("color: #999999; font-size: 13px; border: none;");
        lb_noFriends->setAlignment(Qt::AlignCenter);
        layout->addWidget(lb_noFriends);
    } else {
        layout->addWidget(friendListWidget, 1);
    }

    //按钮栏
    QHBoxLayout* btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    QPushButton* pb_cancel = new QPushButton("取消");
    pb_cancel->setFixedSize(80, 32);
    pb_cancel->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #333333; border: 1px solid #E0E0E0; "
        "border-radius: 6px; font-size: 13px; }"
        "QPushButton:hover { background-color: #F0F0F0; }"
    );
    btnLayout->addWidget(pb_cancel);

    QPushButton* pb_ok = new QPushButton("确定邀请");
    pb_ok->setFixedSize(100, 32);
    pb_ok->setEnabled(hasAvailableFriends);
    pb_ok->setStyleSheet(
        "QPushButton { background-color: #07C160; color: white; border: none; "
        "border-radius: 6px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #06AD56; }"
        "QPushButton:disabled { background-color: #CCCCCC; color: #FFFFFF; }"
    );
    btnLayout->addWidget(pb_ok);

    layout->addLayout(btnLayout);

    connect(pb_ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(pb_cancel, &QPushButton::clicked, &dlg, &QDialog::reject);

    if(hasAvailableFriends && dlg.exec() == QDialog::Accepted){
        for(int i = 0; i < friendListWidget->count(); ++i){
            QListWidgetItem* item = friendListWidget->item(i);
            if(item->checkState() == Qt::Checked){
                int friendid = item->data(Qt::UserRole).toInt();
                Q_EMIT SIG_addGroupMember(m_currentChatGroupId, friendid);
            }
        }
    }
}

void ChatWidget::on_pb_leaveGroup_clicked()
{
    if(m_currentChatGroupId < 0){
        QMessageBox::about(this, "提示", "请先选择一个群");
        return;
    }
    int ret = QMessageBox::question(this, "退群确认",
        QString("确定要退出群\"%1\"吗？").arg(m_mapGroupInfo.contains(m_currentChatGroupId) ? m_mapGroupInfo[m_currentChatGroupId].groupname : ""),
        QMessageBox::Yes | QMessageBox::No);
    if(ret != QMessageBox::Yes) return;
    Q_EMIT SIG_leaveGroup(m_currentChatGroupId);
}

void ChatWidget::on_groupList_itemClicked(QListWidgetItem* item)
{
    int groupid = item->data(Qt::UserRole).toInt();
    QString groupname = m_mapGroupInfo.contains(groupid) ? m_mapGroupInfo[groupid].groupname : "unknown";
    switchToGroupChat(groupid, groupname);
    //请求群成员列表
    Q_EMIT SIG_getGroupMembers(groupid);
}

void ChatWidget::setGroupList(const QList<GroupInfo>& groups)
{
    m_groupList->clear();
    m_mapGroupInfo.clear();
    for(const GroupInfo& g : groups){
        addGroupToList(g);
    }
}

void ChatWidget::addGroupToList(const GroupInfo& info)
{
    m_mapGroupInfo[info.groupid] = info;
    if(!m_mapGroupAvatarColor.contains(info.groupid)){
        m_mapGroupAvatarColor[info.groupid] = generateColor(info.groupid + 10000);
    }

    QWidget* itemWidget = new QWidget;
    itemWidget->setFixedHeight(64);
    itemWidget->setStyleSheet("background: transparent;");

    QHBoxLayout* itemLayout = new QHBoxLayout(itemWidget);
    itemLayout->setContentsMargins(0, 0, 8, 0);
    itemLayout->setSpacing(10);

    AvatarLabel* avatar = new AvatarLabel;
    avatar->setColor(m_mapGroupAvatarColor[info.groupid]);
    avatar->setInitial(info.groupname.left(1));
    itemLayout->addWidget(avatar);

    QWidget* infoWidget = new QWidget;
    infoWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setContentsMargins(0, 6, 0, 6);
    infoLayout->setSpacing(4);

    QLabel* lb_name = new QLabel(info.groupname);
    lb_name->setStyleSheet("color: #333333; font-size: 14px; font-weight: bold; border: none;");
    infoLayout->addWidget(lb_name);

    QLabel* lb_preview = new QLabel(
        m_mapGroupChatHistory.contains(info.groupid) && !m_mapGroupChatHistory[info.groupid].isEmpty()
            ? m_mapGroupChatHistory[info.groupid].last().content : "暂无消息");
    lb_preview->setStyleSheet("color: #999999; font-size: 12px; border: none;");
    lb_preview->setMaximumWidth(150);
    lb_preview->setProperty("groupId", info.groupid);
    infoLayout->addWidget(lb_preview);

    itemLayout->addWidget(infoWidget, 1);

    QListWidgetItem* item = new QListWidgetItem(m_groupList);
    item->setData(Qt::UserRole, info.groupid);
    item->setSizeHint(QSize(0, 64));
    m_groupList->setItemWidget(item, itemWidget);
}

void ChatWidget::removeGroupFromList(int groupid)
{
    m_mapGroupInfo.remove(groupid);
    m_mapGroupChatHistory.remove(groupid);
    m_mapGroupMembers.remove(groupid);

    for(int i = 0; i < m_groupList->count(); ++i){
        QListWidgetItem* item = m_groupList->item(i);
        if(item->data(Qt::UserRole).toInt() == groupid){
            m_groupList->takeItem(i);
            delete item;
            break;
        }
    }

    if(m_currentChatGroupId == groupid){
        m_currentChatGroupId = -1;
        m_isGroupChat = false;
        m_pb_groupInfo->hide();
        if(m_groupInfoPanelVisible) showGroupInfoPanel(false);
        m_placeholder->show();
        m_rightPanel->hide();
    }
}

void ChatWidget::switchToGroupChat(int groupid, const QString& groupname)
{
    m_currentChatGroupId = groupid;
    m_currentChatFriendId = -1;
    m_isGroupChat = true;

    m_placeholder->hide();
    m_rightPanel->show();

    m_lb_chatTitle->setText(groupname);
    m_lb_chatStatus->setText("群聊");
    m_lb_chatStatus->setStyleSheet("color: #07C160; font-size: 12px;");

    //群聊模式显示群信息按钮
    m_pb_groupInfo->show();
    if(m_groupInfoPanelVisible) refreshGroupInfoPanel();

    displayGroupChatHistory(groupid);
}

void ChatWidget::displayGroupChatHistory(int groupid)
{
    //清除所有消息行（保留底部的stretch）
    QLayoutItem* item;
    while((item = m_msgLayout->takeAt(0)) != nullptr){
        if(item->widget()){
            delete item->widget();
        }
        if(item->layout()){
            QLayoutItem* subItem;
            while((subItem = item->layout()->takeAt(0)) != nullptr){
                if(subItem->widget()) delete subItem->widget();
                delete subItem;
            }
            delete item->layout();
        }
        delete item;
    }

    //重新添加stretch
    m_msgLayout->addStretch();

    if(!m_mapGroupChatHistory.contains(groupid)) return;

    const QList<ChatMessage>& msgList = m_mapGroupChatHistory[groupid];
    for(const ChatMessage& msg : msgList){
        addMessageRow(msg);
    }

    scrollToBottom();
}

void ChatWidget::recvGroupChatMsg(int groupid, int fromid, const QString& fromName, const QString& content, const QString& time)
{
    ChatMessage msg;
    msg.fromId = fromid;
    msg.fromName = fromName;
    msg.content = content;
    msg.time = time;
    msg.isMine = (fromid == m_userId);
    msg.isGroupMsg = true;
    msg.groupId = groupid;

    //检查是否为文件消息
    if(content.startsWith("[FILE]")){
        msg = ChatMessage::fromContentJson(msg);
    }

    m_mapGroupChatHistory[groupid].push_back(msg);

    //更新预览文本
    QString preview = (msg.msgType == MSG_FILE) ? "[文件] " + msg.fileName : content;
    updateGroupItem(groupid, preview);

    if(m_isGroupChat && m_currentChatGroupId == groupid){
        addMessageRow(msg);
        scrollToBottom();
    }
}

void ChatWidget::setGroupMembers(int groupid, const QList<GroupMemberInfo>& members)
{
    m_mapGroupMembers[groupid] = members;

    //如果当前正在查看该群，更新标题栏
    if(m_isGroupChat && m_currentChatGroupId == groupid){
        QString memberStr = QString("群聊 · %1人").arg(members.size());
        m_lb_chatStatus->setText(memberStr);
        m_lb_chatStatus->setStyleSheet("color: #07C160; font-size: 12px;");

        //如果群成员面板可见，刷新成员列表
        if(m_groupInfoPanelVisible) refreshGroupInfoPanel();
    }
}

void ChatWidget::updateGroupItem(int groupid, const QString& lastMsg)
{
    for(int i = 0; i < m_groupList->count(); ++i){
        QListWidgetItem* item = m_groupList->item(i);
        if(item->data(Qt::UserRole).toInt() == groupid){
            QWidget* w = m_groupList->itemWidget(item);
            if(w){
                QList<QLabel*> labels = w->findChildren<QLabel*>();
                for(QLabel* lb : labels){
                    if(lb->property("groupId").isValid()){
                        QString display = lastMsg.length() > 20 ? lastMsg.left(20) + "..." : lastMsg;
                        lb->setText(display);
                        break;
                    }
                }
            }
            break;
        }
    }
}

QString ChatWidget::getLastGroupMessage(int groupid)
{
    if(m_mapGroupChatHistory.contains(groupid) && !m_mapGroupChatHistory[groupid].isEmpty()){
        return m_mapGroupChatHistory[groupid].last().content;
    }
    return "暂无消息";
}

void ChatWidget::setAllGroupChatHistory(const QMap<int, QList<ChatMessage>>& history)
{
    m_mapGroupChatHistory = history;
    //解析文件消息并更新预览
    for(auto it = history.begin(); it != history.end(); ++it){
        QList<ChatMessage>& msgList = m_mapGroupChatHistory[it.key()];
        for(int i = 0; i < msgList.size(); ++i){
            if(msgList[i].content.startsWith("[FILE]")){
                msgList[i] = ChatMessage::fromContentJson(msgList[i]);
            }
        }
        if(!it.value().isEmpty()){
            ChatMessage lastMsg = msgList.last();
            QString preview = (lastMsg.msgType == MSG_FILE) ? "[文件] " + lastMsg.fileName : lastMsg.content;
            updateGroupItem(it.key(), preview);
        }
    }
    if(m_isGroupChat && m_currentChatGroupId >= 0){
        displayGroupChatHistory(m_currentChatGroupId);
    }
}

void ChatWidget::on_pb_groupInfo_clicked()
{
    showGroupInfoPanel(!m_groupInfoPanelVisible);
}

void ChatWidget::showGroupInfoPanel(bool show)
{
    m_groupInfoPanelVisible = show;
    if(show){
        QList<int> sizes = m_splitter->sizes();
        int totalWidth = m_splitter->width();

        m_groupInfoPanel->show();

        //将groupInfoPanel插入到splitter中（rightPanel后面），如果还没有的话
        if(m_splitter->indexOf(m_groupInfoPanel) < 0){
            int idx = m_splitter->indexOf(m_rightPanel);
            m_splitter->insertWidget(idx + 1, m_groupInfoPanel);
        }

        //重新分配宽度
        int leftW = sizes.isEmpty() ? 260 : sizes[0];
        int infoW = 260;
        int chatW = totalWidth - leftW - infoW;
        if(chatW < 300) chatW = 300;
        m_splitter->setSizes(QList<int>{leftW, 0, chatW, infoW});

        refreshGroupInfoPanel();
    } else {
        QList<int> sizes = m_splitter->sizes();
        int leftW = sizes.isEmpty() ? 260 : sizes[0];
        int chatW = m_splitter->width() - leftW;

        m_groupInfoPanel->hide();

        m_splitter->setSizes(QList<int>{leftW, 0, chatW, 0});
    }
}

void ChatWidget::refreshGroupInfoPanel()
{
    //清除旧内容
    QLayoutItem* item;
    while((item = m_groupMemberGridLayout->takeAt(0)) != nullptr){
        if(item->widget()) delete item->widget();
        delete item;
    }

    if(m_currentChatGroupId < 0) return;

    //获取群成员列表
    QList<GroupMemberInfo> members;
    if(m_mapGroupMembers.contains(m_currentChatGroupId)){
        members = m_mapGroupMembers[m_currentChatGroupId];
    }

    //每行显示4个成员
    const int cols = 4;
    int row = 0, col = 0;

    for(const GroupMemberInfo& m : members){
        //每个成员的容器
        QWidget* memberWidget = new QWidget;
        memberWidget->setFixedSize(54, 70);
        memberWidget->setStyleSheet("background: transparent;");

        QVBoxLayout* memberLayout = new QVBoxLayout(memberWidget);
        memberLayout->setSpacing(2);
        memberLayout->setContentsMargins(0, 0, 0, 0);
        memberLayout->setAlignment(Qt::AlignCenter);

        //头像
        AvatarLabel* avatar = new AvatarLabel;
        avatar->setFixedSize(40, 40);
        avatar->setColor(generateColor(m.userid));
        avatar->setInitial(m.username.left(1));
        //创建者特殊标记
        if(m.role == 2){
            avatar->setColor(QColor("#FF9800"));
        }
        memberLayout->addWidget(avatar, 0, Qt::AlignCenter);

        //名字
        QLabel* lb_name = new QLabel(m.username);
        lb_name->setMaximumWidth(54);
        lb_name->setAlignment(Qt::AlignCenter);
        lb_name->setStyleSheet("color: #333333; font-size: 10px; border: none; background: transparent;");
        //超长名字截断
        QString displayName = m.username.length() > 4 ? m.username.left(4) + ".." : m.username;
        lb_name->setText(displayName);
        memberLayout->addWidget(lb_name, 0, Qt::AlignCenter);

        m_groupMemberGridLayout->addWidget(memberWidget, row, col);
        col++;
        if(col >= cols){
            col = 0;
            row++;
        }
    }
}

//===================== 聊天文件传输功能实现 =====================

void ChatWidget::on_pb_sendFile_clicked()
{
    if(m_isGroupChat){
        if(m_currentChatGroupId < 0) return;
    } else {
        if(m_currentChatFriendId < 0) return;
    }
    m_menuSendFile->exec(QCursor::pos());
}

void ChatWidget::on_sendCloudFile()
{
    //先请求刷新网盘文件列表
    Q_EMIT SIG_getDirList("/");

    //创建网盘文件选择对话框
    QDialog dlg(this);
    dlg.setWindowTitle("从网盘选择文件");
    dlg.setMinimumSize(500, 450);
    dlg.setStyleSheet("QDialog { background-color: #F5F5F5; }");

    QVBoxLayout* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    QLabel* lb_title = new QLabel("选择要发送的网盘文件:");
    lb_title->setStyleSheet("color: #333333; font-size: 14px; font-weight: bold; border: none;");
    layout->addWidget(lb_title);

    //文件列表
    QListWidget* fileListWidget = new QListWidget;
    fileListWidget->setStyleSheet(
        "QListWidget { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 6px; outline: none; }"
        "QListWidget::item { padding: 8px 12px; border-bottom: 1px solid #F0F0F0; }"
        "QListWidget::item:hover { background-color: #F5F5F5; }"
        "QListWidget::item:selected { background-color: #E0F0E0; }"
    );
    layout->addWidget(fileListWidget, 1);

    //用已有的m_cloudFileList填充
    for(const FileInfo& info : m_cloudFileList){
        if(info.type == "file"){
            QString sizeStr = FileInfo::getSize(info.size);
            QString itemText = QString("%1  (%2)  %3").arg(info.name).arg(sizeStr).arg(info.time);
            QListWidgetItem* item = new QListWidgetItem(itemText, fileListWidget);
            item->setData(Qt::UserRole, info.fileid);
            item->setData(Qt::UserRole + 1, info.name);
            item->setData(Qt::UserRole + 2, info.size);
            item->setData(Qt::UserRole + 3, info.dir);
            item->setData(Qt::UserRole + 4, info.type);
        }
    }

    //目录路径显示
    QLabel* lb_path = new QLabel("当前目录: /");
    lb_path->setStyleSheet("color: #666666; font-size: 12px; border: none;");
    layout->addWidget(lb_path);

    //按钮栏
    QHBoxLayout* btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    QPushButton* pb_cancel = new QPushButton("取消");
    pb_cancel->setFixedSize(80, 32);
    pb_cancel->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #333333; border: 1px solid #E0E0E0; "
        "border-radius: 6px; font-size: 13px; }"
        "QPushButton:hover { background-color: #F0F0F0; }"
    );
    btnLayout->addWidget(pb_cancel);

    QPushButton* pb_ok = new QPushButton("发送");
    pb_ok->setFixedSize(80, 32);
    pb_ok->setStyleSheet(
        "QPushButton { background-color: #07C160; color: white; border: none; "
        "border-radius: 6px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #06AD56; }"
    );
    btnLayout->addWidget(pb_ok);

    layout->addLayout(btnLayout);

    connect(pb_ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(pb_cancel, &QPushButton::clicked, &dlg, &QDialog::reject);

    if(dlg.exec() == QDialog::Accepted){
        QListWidgetItem* selectedItem = fileListWidget->currentItem();
        if(!selectedItem) return;

        int fileId = selectedItem->data(Qt::UserRole).toInt();
        QString fileName = selectedItem->data(Qt::UserRole + 1).toString();
        int fileSize = selectedItem->data(Qt::UserRole + 2).toInt();
        QString fileDir = selectedItem->data(Qt::UserRole + 3).toString();

        //构造文件消息
        ChatMessage msg;
        msg.fromId = m_userId;
        msg.fromName = "我";
        msg.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        msg.isMine = true;
        msg.msgType = MSG_FILE;
        msg.fileId = fileId;
        msg.fileName = fileName;
        msg.fileSize = fileSize;
        msg.fileDir = fileDir;
        msg.fileFromUserId = m_userId;
        msg.content = msg.toContentJson();

        if(m_isGroupChat){
            msg.isGroupMsg = true;
            msg.groupId = m_currentChatGroupId;
            m_mapGroupChatHistory[m_currentChatGroupId].push_back(msg);
            addMessageRow(msg);
            scrollToBottom();
            updateGroupItem(m_currentChatGroupId, "[文件] " + fileName);
            Q_EMIT SIG_sendGroupChatFileMsg(m_currentChatGroupId, msg.content);
        } else {
            msg.isGroupMsg = false;
            msg.groupId = -1;
            appendMessage(m_currentChatFriendId, msg);
            addMessageRow(msg);
            scrollToBottom();
            updateFriendItem(m_currentChatFriendId, "[文件] " + fileName);
            Q_EMIT SIG_sendChatFileMsg(m_currentChatFriendId, msg.content);
        }
    }
}

void ChatWidget::on_saveFileToCloud(const ChatMessage& msg)
{
    //创建目录选择对话框
    QDialog dlg(this);
    dlg.setWindowTitle("保存到网盘");
    dlg.setMinimumSize(400, 450);
    dlg.setStyleSheet("QDialog { background-color: #F5F5F5; }");

    QVBoxLayout* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    QLabel* lb_info = new QLabel(QString("文件: %1 (%2)").arg(msg.fileName).arg(FileInfo::getSize(msg.fileSize)));
    lb_info->setStyleSheet("color: #333333; font-size: 14px; font-weight: bold; border: none;");
    layout->addWidget(lb_info);

    QLabel* lb_hint = new QLabel("选择保存目录:");
    lb_hint->setStyleSheet("color: #666666; font-size: 12px; border: none;");
    layout->addWidget(lb_hint);

    //目录树
    QTreeWidget* dirTree = new QTreeWidget;
    dirTree->setHeaderLabel("网盘目录");
    dirTree->setStyleSheet(
        "QTreeWidget { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 6px; }"
        "QTreeWidget::item { padding: 6px; }"
        "QTreeWidget::item:hover { background-color: #F5F5F5; }"
        "QTreeWidget::item:selected { background-color: #E0F0E0; }"
    );
    layout->addWidget(dirTree, 1);

    //添加根目录
    QTreeWidgetItem* rootItem = new QTreeWidgetItem(dirTree, QStringList("/") );
    rootItem->setData(0, Qt::UserRole, "/");
    rootItem->setExpanded(true);

    //用缓存填充目录树
    for(auto it = m_dirListCache.begin(); it != m_dirListCache.end(); ++it){
        QString parentDir = it.key();
        QStringList subDirs = it.value();
        QTreeWidgetItem* parentItem = nullptr;
        if(parentDir == "/"){
            parentItem = rootItem;
        } else {
            QList<QTreeWidgetItem*> items = dirTree->findItems(parentDir, Qt::MatchExactly | Qt::MatchRecursive, 0);
            if(!items.isEmpty()){
                parentItem = items.first();
            }
        }
        if(parentItem){
            for(const QString& dir : subDirs){
                QTreeWidgetItem* childItem = new QTreeWidgetItem(QStringList(dir));
                childItem->setData(0, Qt::UserRole, parentDir + dir + "/");
                parentItem->addChild(childItem);
            }
        }
    }

    //按钮栏
    QHBoxLayout* btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    QPushButton* pb_cancel = new QPushButton("取消");
    pb_cancel->setFixedSize(80, 32);
    pb_cancel->setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #333333; border: 1px solid #E0E0E0; "
        "border-radius: 6px; font-size: 13px; }"
        "QPushButton:hover { background-color: #F0F0F0; }"
    );
    btnLayout->addWidget(pb_cancel);

    QPushButton* pb_save = new QPushButton("保存");
    pb_save->setFixedSize(80, 32);
    pb_save->setStyleSheet(
        "QPushButton { background-color: #07C160; color: white; border: none; "
        "border-radius: 6px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #06AD56; }"
    );
    btnLayout->addWidget(pb_save);

    layout->addLayout(btnLayout);

    connect(pb_save, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(pb_cancel, &QPushButton::clicked, &dlg, &QDialog::reject);

    if(dlg.exec() == QDialog::Accepted){
        QTreeWidgetItem* selectedItem = dirTree->currentItem();
        if(!selectedItem) selectedItem = rootItem;

        QString saveDir = selectedItem->data(0, Qt::UserRole).toString();
        if(saveDir.isEmpty()) saveDir = "/";

        Q_EMIT SIG_saveChatFile(msg.fileId, msg.fileFromUserId, saveDir);
    }
}

void ChatWidget::setCloudFileList(const QList<FileInfo>& files)
{
    m_cloudFileList = files;
}

void ChatWidget::setDirListResult(const QString& dir, const QStringList& dirs)
{
    m_dirListCache[dir] = dirs;
}
