-- 群聊相关数据库表
-- 在NetDisk数据库中执行

-- 群信息表
CREATE TABLE IF NOT EXISTS t_group (
    g_id INT AUTO_INCREMENT PRIMARY KEY,
    g_name VARCHAR(40) NOT NULL,
    g_creator_id INT NOT NULL,
    g_create_time VARCHAR(40) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

-- 群成员表
CREATE TABLE IF NOT EXISTS t_group_member (
    g_id INT NOT NULL,
    u_id INT NOT NULL,
    g_role INT DEFAULT 0 COMMENT '0=成员, 1=管理员, 2=创建者',
    PRIMARY KEY (g_id, u_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

-- 群离线消息表
CREATE TABLE IF NOT EXISTS t_group_offline_msg (
    m_id INT AUTO_INCREMENT PRIMARY KEY,
    from_id INT NOT NULL,
    to_id INT NOT NULL,
    g_id INT NOT NULL,
    m_content TEXT,
    m_time VARCHAR(40)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

-- 如果旧表已存在但缺少 to_id 列，执行以下语句添加：
-- ALTER TABLE t_group_offline_msg ADD COLUMN to_id INT NOT NULL DEFAULT 0 AFTER from_id;
