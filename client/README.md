# VisionCloud Meeting System Qt Client

## 工程说明

本目录是基于 Qt Widgets 的客户端工程，可用 Qt Creator 4.2.1 打开：

```text
client/MeetingClient.pro
```

已实现内容：

```text
AuthService              登录、注册、退出、刷新 token
UserService              用户资料接口
MeetingService           创建、加入、离开、结束、锁定会议、会议历史
MemberService            成员列表、静音、全员静音、踢人、转让主持人、等候室审批
ChatService              聊天记录、发送消息、置顶消息
FileService              文件列表、上传、下载
VoteService              投票接口封装
MinutesService           会议纪要、待办接口封装
ClientMonitorService     心跳、网络质量上报
AdminService             管理员视图接口
SignalingClient          TCP JSON 行协议实时信令
MediaClient              音视频媒体通道抽象
```

## 目录结构

```text
src/common      配置与用户会话
src/models      接口数据模型
src/network     HTTP 客户端、信令客户端
src/services    按 Apifox 文档拆分的业务接口
src/media       媒体客户端抽象
src/ui          登录页、工作台、会议窗口
```

## 运行方式

1. 使用 Qt Creator 4.2.1 打开 `MeetingClient.pro`
2. 选择 Qt 5.x Kit
3. 构建并运行
4. 登录页服务地址默认：

```text
http://127.0.0.1:8080/api/v1
```

如服务端部署在 Linux，请改成对应地址。

## 当前实现边界

当前客户端已经按接口文档完成业务模块和 UI 主流程，音视频部分先以 `MediaClient` 抽象占位。后续接入真实音视频时，主要扩展：

```text
src/media/mediaclient.h
src/media/mediaclient.cpp
src/ui/meetingwindow.cpp
```

建议后续接入顺序：

```text
1. QCamera/QAudioInput 本地采集
2. H.264/Opus 或 MJPEG/PCM 编码
3. UDP/RTP 发送到 media_server
4. 接收远端流并渲染到 MeetingWindow 的视频区域
5. 根据 NETWORK_POLICY_PUSH 调整帧率和分辨率
```

## 信令约定

`SignalingClient` 使用 TCP 长连接，消息为一行一个 JSON：

```json
{"type":"HEARTBEAT","seq":"1","token":"xxx","timestamp":1710000000,"body":{}}
```

服务端推送事件会通过：

```text
SignalingClient::eventReceived(type, body)
```

分发给会议窗口。
