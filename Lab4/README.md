# 实验4：多线程程序设计 —— 多用户聊天室

基于 Qt TCP 网络编程与多线程的多人聊天室，subdirs 工程包含两个子项目：

- `Server/`：聊天室服务器（QTcpServer，每个客户端连接由独立线程中的 ClientHandler 处理）
- `Client/`：聊天室客户端（QTcpSocket）

## 功能

- 客户机/服务器模型，登录昵称、消息广播、在线用户列表同步
- 客户端主动退出、异常断开的清理与用户列表一致性维护
- 选做：私聊消息经服务器中转（下拉选择接收人）

## 构建

使用 Qt Creator 打开 `ChatRoom.pro`（subdirs 工程），分别构建 Server 与 Client；
或命令行进入对应子目录执行 `qmake && make`（MinGW 为 `mingw32-make`）。

## 默认端口

`6666`
