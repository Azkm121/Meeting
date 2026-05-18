# VisionCloud Meeting System Linux Server

## 1. 工程说明

本服务端按接口文档生成，目标运行环境是 Linux。

当前实现是模块化单体：

```text
HTTP API       8080
TCP Signaling  9001
UDP Media      9000
```

已实现：

```text
AuthModule              注册、登录、退出、刷新 token
UserModule              当前用户资料、修改资料、修改密码
MeetingModule           创建、加入、查询、离开、结束、锁定会议
MemberModule            成员列表、静音、全员静音、踢人、转让主持人、等候室占位
ChatModule              聊天记录、发送消息、置顶占位
FileModule              文件元数据接口，文件实体保存仍为占位
VoteModule              投票创建、列表、提交、关闭、结果统计
MinutesModule           会议纪要保存/读取、待办创建/列表/更新
ClientMonitorModule     心跳、网络质量上报
AdminModule             在线用户、活动会议、系统状态
OpsModule               健康检查、基础指标
SignalingServer         TCP JSON 行协议
MediaServer             UDP 媒体服务占位
```

当前 DAO 是内存实现，便于先和 Qt 客户端联调。后续接 MySQL/Redis 时主要替换：

```text
src/dao/in_memory_database.*
src/security/token_manager.*
```

## 2. 编译方式

### Makefile

```bash
cd server
make
```

### CMake

```bash
cd server
mkdir -p build
cd build
cmake ..
make
```

## 3. 运行方式

```bash
./meeting_server
```

启动后输出：

```text
HTTP API listening on 8080
TCP signaling listening on 9001
UDP media listening on 9000
meeting_server started. default admin/admin123
```

默认账号：

```text
username: admin
password: admin123
```

## 4. 客户端连接配置

Qt 客户端登录页服务地址填写：

```text
http://服务端IP:8080/api/v1
```

如果服务端和客户端在同一台机器：

```text
http://127.0.0.1:8080/api/v1
```

## 5. 快速测试

健康检查：

```bash
curl http://127.0.0.1:8080/api/v1/ops/health
```

登录：

```bash
curl -X POST http://127.0.0.1:8080/api/v1/auth/login \
  -H 'Content-Type: application/json' \
  -d '{"username":"admin","password":"admin123"}'
```

创建会议：

```bash
curl -X POST http://127.0.0.1:8080/api/v1/meetings \
  -H 'Content-Type: application/json' \
  -H 'Authorization: Bearer ACCESS_TOKEN' \
  -d '{"title":"项目周会","password":"123456","waiting_room_enabled":false}'
```

## 6. 当前实现边界

这是可运行的接口骨架，不是生产版服务端。

当前简化点：

```text
JSON 解析器只支持扁平 JSON 对象
密码哈希是演示实现，生产应替换为 bcrypt/PBKDF2
Token 存内存，生产应接 Redis 或数据库
文件上传会记录元数据，未保存 multipart 文件体
投票、纪要、待办已提供内存实现，重启后数据会丢失
信令服务会回 HEARTBEAT_ACK，但尚未做会议房间广播
媒体服务已监听 UDP，尚未做真实 SFU 转发
```

建议后续实现顺序：

```text
1. 将 InMemoryDatabase 替换为 MySQL DAO
2. 将 TokenManager 替换为 Redis token/session
3. 完善 SignalingServer 的 meeting room 广播
4. 实现文件 multipart 保存和 Nginx 下载
5. 实现 Vote/Minutes/Todo 持久化
6. 实现 UDP 媒体包解析与按会议转发
```
