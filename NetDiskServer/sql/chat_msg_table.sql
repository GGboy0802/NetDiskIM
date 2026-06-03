-- 聊天消息历史记录表
-- 在NetDisk数据库中执行

-- 全量聊天消息表（用于历史记录查询）
CREATE TABLE IF NOT EXISTS t_chat_msg (
    m_id INT AUTO_INCREMENT PRIMARY KEY,
    from_id INT NOT NULL,
    to_id INT NOT NULL DEFAULT 0 COMMENT '私聊时为接收者ID，群聊时为0',
    m_content TEXT,
    m_time VARCHAR(40),
    is_group TINYINT DEFAULT 0 COMMENT '0=私聊, 1=群聊',
    g_id INT DEFAULT 0 COMMENT '群聊时的群ID',
    INDEX idx_private (from_id, to_id, is_group),
    INDEX idx_group (g_id, is_group)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
