# 数据库说明

当前服务端运行时仍使用 `InMemoryDatabase`，方便无 MySQL 环境时直接联调。

正式接入 MySQL 时使用：

```bash
mysql -u root -p < schema.sql
mysql -u root -p < seed.sql
```

## 表覆盖

```text
user                  用户
user_session          登录会话 / token
meeting               会议
meeting_member        会议成员
waiting_room_member   等候室
chat_message          聊天消息
meeting_file          会议文件元数据
vote                  投票
vote_option           投票选项
vote_record           投票记录
meeting_minutes       会议纪要
meeting_todo          会议待办
operation_log         操作日志
```

## 还需要接入代码的位置

后续将内存实现替换为 MySQL DAO，主要改：

```text
server/src/dao/in_memory_database.*
```

建议新增：

```text
server/src/dao/mysql_connection_pool.*
server/src/dao/mysql_user_dao.*
server/src/dao/mysql_meeting_dao.*
server/src/dao/mysql_collaboration_dao.*
```

当前 `seed.sql` 默认账号：

```text
admin / admin123
```

生产环境必须改成加盐哈希密码。
