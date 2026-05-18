# VisionCloud Meeting System - 客户端 Apifox 接口设计文档

## 1. 文档说明

本文档面向 Qt 客户端开发，定义客户端与 Linux 服务端之间的业务接口、实时信令事件和接口分组。

可直接导入 Apifox 的 OpenAPI 文件：

```text
docs/apifox-client-api.yaml
```

推荐在 Apifox 中选择：

```text
导入项目 -> OpenAPI/Swagger -> 选择 apifox-client-api.yaml
```

## 2. 客户端模块划分

Qt 客户端建议按以下模块组织：

```text
Client
├── AuthService        登录、注册、token 刷新、退出登录
├── UserService        当前用户资料、修改资料、修改密码
├── MeetingService     创建会议、加入会议、离开会议、结束会议、会议历史
├── MemberService      成员列表、静音、踢人、转让主持人、等候室审批
├── ChatService        聊天发送、聊天历史、消息置顶
├── FileService        文件上传、文件下载、会议文件列表
├── VoteService        创建投票、提交投票、关闭投票、查看结果
├── MinutesService     会议纪要、会议待办
├── ClientMonitor      心跳、网络质量上报
├── AdminService       在线用户、进行中会议、服务端状态
├── SignalingClient    TCP/WebSocket 实时信令
└── MediaClient        UDP/TCP 音视频媒体流
```

HTTP 接口负责普通业务请求。会议内实时事件通过 `SignalingClient` 处理，音视频数据通过 `MediaClient` 处理。

## 3. 基础约定

### 3.1 基础地址

```text
开发环境：http://127.0.0.1:8080/api/v1
测试环境：http://meeting.example.com/api/v1
```

### 3.2 鉴权方式

除注册、登录外，其他接口都建议携带：

```http
Authorization: Bearer {access_token}
```

### 3.3 通用响应

```json
{
  "code": 0,
  "message": "ok",
  "data": {}
}
```

### 3.4 常用错误码

```text
0      成功
10001  参数错误
10002  未登录
10003  token 失效
10004  权限不足
20001  用户不存在
20002  密码错误
30001  会议不存在
30002  会议密码错误
30003  会议已锁定
30004  用户已在会议中
40001  文件过大
40002  文件类型不允许
50001  服务器内部错误
```

## 4. 接口分组

### 4.1 认证 AuthService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 用户注册 | POST | `/auth/register` |
| 用户登录 | POST | `/auth/login` |
| 退出登录 | POST | `/auth/logout` |
| 刷新令牌 | POST | `/auth/token/refresh` |

客户端登录成功后需要保存：

```text
access_token
refresh_token
user profile
signaling_server
```

`signaling_server` 用于建立 TCP/WebSocket 实时信令连接。

### 4.2 用户 UserService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取当前用户资料 | GET | `/users/me` |
| 修改当前用户资料 | PUT | `/users/me` |
| 修改密码 | PUT | `/users/me/password` |

### 4.3 会议 MeetingService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 创建会议 | POST | `/meetings` |
| 查询会议历史 | GET | `/meetings` |
| 加入会议 | POST | `/meetings/join` |
| 获取会议详情 | GET | `/meetings/{meeting_id}` |
| 离开会议 | POST | `/meetings/{meeting_id}/leave` |
| 结束会议 | POST | `/meetings/{meeting_id}/end` |
| 锁定/解锁会议 | POST | `/meetings/{meeting_id}/lock` |

加入会议成功后，客户端会得到：

```text
meeting detail
self_member role
signaling_server
media_server
```

如果 `join_status = waiting`，说明用户进入等候室，客户端应显示等待主持人审批界面。

### 4.4 成员 MemberService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取会议成员列表 | GET | `/meetings/{meeting_id}/members` |
| 设置成员音视频状态 | POST | `/meetings/{meeting_id}/members/{user_id}/mute` |
| 全员静音 | POST | `/meetings/{meeting_id}/members/mute-all` |
| 移出会议 | POST | `/meetings/{meeting_id}/members/{user_id}/kick` |
| 转让主持人 | POST | `/meetings/{meeting_id}/host/transfer` |
| 获取等候室成员 | GET | `/meetings/{meeting_id}/waiting-room` |
| 审批等候室成员 | POST | `/meetings/{meeting_id}/waiting-room/{user_id}/approve` |

权限判断必须由服务端完成，客户端只根据角色控制按钮显示。

### 4.5 聊天 ChatService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取聊天记录 | GET | `/meetings/{meeting_id}/messages` |
| 发送聊天消息 | POST | `/meetings/{meeting_id}/messages` |
| 置顶/取消置顶消息 | POST | `/meetings/{meeting_id}/messages/{message_id}/pin` |

会中实时聊天也会通过信令推送：

```text
CHAT_MSG_PUSH
```

HTTP 发送成功后，服务端仍建议向会议内所有成员广播推送，保证多端状态一致。

### 4.6 文件 FileService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取会议文件列表 | GET | `/meetings/{meeting_id}/files` |
| 上传会议文件 | POST | `/meetings/{meeting_id}/files` |
| 下载文件 | GET | `/files/{file_id}/download` |

文件上传使用：

```text
multipart/form-data
```

上传成功后，服务端通过信令广播：

```text
FILE_UPLOADED_PUSH
```

### 4.7 投票 VoteService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取会议投票列表 | GET | `/meetings/{meeting_id}/votes` |
| 创建投票 | POST | `/meetings/{meeting_id}/votes` |
| 提交投票 | POST | `/votes/{vote_id}/submit` |
| 关闭投票 | POST | `/votes/{vote_id}/close` |
| 获取投票结果 | GET | `/votes/{vote_id}/result` |

投票相关推送：

```text
VOTE_CREATED_PUSH
VOTE_RESULT_PUSH
```

### 4.8 纪要 MinutesService

| 功能 | 方法 | 路径 |
| --- | --- | --- |
| 获取会议纪要 | GET | `/meetings/{meeting_id}/minutes` |
| 保存会议纪要 | PUT | `/meetings/{meeting_id}/minutes` |
| 创建会议待办 | POST | `/meetings/{meeting_id}/todos` |
| 获取会议待办列表 | GET | `/meetings/{meeting_id}/todos` |
| 更新会议待办 | PUT | `/todos/{todo_id}` |

纪要和待办相关推送：

```text
MINUTES_UPDATED_PUSH
TODO_CHANGED_PUSH
```

## 5. 实时信令设计

### 5.1 信令传输方式

推荐二选一：

```text
TCP 长连接
WebSocket ws://host:port/ws?token={access_token}
```

Qt 客户端实现上：

```text
Qt 5 可使用 QTcpSocket 或 QWebSocket
如果 Qt 环境 WebSocket 依赖不方便，优先使用 QTcpSocket
```

### 5.2 信令消息格式

```json
{
  "type": "CHAT_MSG_PUSH",
  "seq": "10001",
  "token": "access_token",
  "timestamp": 1710000000,
  "body": {}
}
```

### 5.3 客户端发送事件

| 事件 | 说明 |
| --- | --- |
| `JOIN_SIGNALING_REQ` | 加入会议信令房间 |
| `LEAVE_SIGNALING_REQ` | 离开会议信令房间 |
| `HEARTBEAT` | 长连接心跳 |
| `MEDIA_STATE_CHANGE_REQ` | 本地麦克风/摄像头状态变化 |
| `SCREEN_SHARE_STATE_REQ` | 屏幕共享状态变化 |

### 5.4 服务端推送事件

| 事件 | 说明 |
| --- | --- |
| `MEMBER_JOINED_PUSH` | 成员加入会议 |
| `MEMBER_LEFT_PUSH` | 成员离开会议 |
| `MEMBER_STATE_CHANGED_PUSH` | 成员音视频状态变化 |
| `CHAT_MSG_PUSH` | 新聊天消息 |
| `FILE_UPLOADED_PUSH` | 新文件上传 |
| `VOTE_CREATED_PUSH` | 新投票创建 |
| `VOTE_RESULT_PUSH` | 投票结果更新 |
| `MINUTES_UPDATED_PUSH` | 会议纪要更新 |
| `TODO_CHANGED_PUSH` | 待办变更 |
| `MEETING_LOCK_CHANGED_PUSH` | 会议锁定状态变化 |
| `MEETING_ENDED_PUSH` | 会议结束 |
| `KICKED_OUT_PUSH` | 当前用户被移出会议 |
| `NETWORK_POLICY_PUSH` | 服务端下发弱网策略 |

## 6. 音视频媒体通道

音视频不走 HTTP 接口。

加入会议成功后，客户端从响应中读取：

```json
{
  "media_server": {
    "protocol": "udp",
    "host": "192.168.1.10",
    "port": 9000,
    "room_token": "media-room-token"
  }
}
```

客户端随后建立媒体通道：

```text
Camera/Mic 采集
-> 编码
-> 封包
-> 发送到 media_server
-> 接收远端媒体包
-> 解码播放
```

建议媒体包字段：

```text
magic
version
meeting_id
user_id
stream_type audio/video
sequence
timestamp
payload_size
payload
```

## 7. 客户端核心页面与接口关系

### 7.1 登录页

使用接口：

```text
POST /auth/login
POST /auth/register
```

### 7.2 主界面

使用接口：

```text
GET /users/me
GET /meetings
POST /meetings
POST /meetings/join
```

### 7.3 会议窗口

使用接口：

```text
GET /meetings/{meeting_id}
GET /meetings/{meeting_id}/members
POST /meetings/{meeting_id}/leave
POST /meetings/{meeting_id}/end
POST /client/network-quality
```

同时维护：

```text
SignalingClient
MediaClient
```

### 7.4 成员面板

使用接口：

```text
POST /meetings/{meeting_id}/members/{user_id}/mute
POST /meetings/{meeting_id}/members/mute-all
POST /meetings/{meeting_id}/members/{user_id}/kick
POST /meetings/{meeting_id}/host/transfer
```

### 7.5 协作面板

使用接口：

```text
GET/POST /meetings/{meeting_id}/messages
GET/POST /meetings/{meeting_id}/files
GET/POST /meetings/{meeting_id}/votes
GET/PUT /meetings/{meeting_id}/minutes
GET/POST /meetings/{meeting_id}/todos
```

## 8. Apifox 环境变量建议

建议在 Apifox 中配置以下环境变量：

```text
base_url=http://127.0.0.1:8080/api/v1
access_token=
refresh_token=
meeting_id=
meeting_no=
user_id=
vote_id=
file_id=
```

认证头：

```text
Authorization: Bearer {{access_token}}
```

## 9. 客户端实现顺序建议

第一阶段：

```text
AuthService
UserService
MeetingService
SignalingClient 基础连接
```

第二阶段：

```text
MemberService
ChatService
会议窗口成员同步
```

第三阶段：

```text
FileService
VoteService
MinutesService
```

第四阶段：

```text
MediaClient
ClientMonitor
弱网策略
```

这样可以先完成业务闭环，再逐步接入复杂的音视频能力。
