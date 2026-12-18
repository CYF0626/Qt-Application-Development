# 实验4 多线程聊天室设计

用户已要求按所附实验说明完成软件、报告、真实运行证据和视频。采用Qt Widgets C++、qmake subdirs，目标兼容Qt5.12；以本机实际kit验证。由界面线程与QObject worker独立QThread分离网络处理，所有QTcpServer/QTcpSocket在网络线程内创建和使用；GUI仅通过排队信号槽收发状态。客户端可用主线程异步QTcpSocket，无阻塞等待。

选择一条网络事件循环处理多个连接，避免每连接一线程的生命周期复杂度。线程池为选做，本版不实现；私聊为选做，本版实现。QSemaphore在报告中说明适用场景，不虚称本方案必须使用。使用事件队列串行维护用户集合，无跨线程共享可变socket状态。

协议：UTF-8 JSON对象，每帧以LF结束。最大一帧65536字节；每客户端独立缓冲区，循环提取完整行。hello {type,name} -> welcome {type,id,name}，随后users {type,users:[{id,name}]}广播；用户名1至20字符、去首尾空白、重复名拒绝。chat {type,text,to}，to缺省或*为广播，目标ID为私聊。服务端输出message {type,id,from,to,text,scope,seq}，id为发送者连接ID，from为服务端登记名，to为目标ID或*，scope为broadcast/private，seq单调递增。每个合法广播各在线成员恰收一次，私聊仅发送者与目标各收一次。文本1至2048字符，空白拒绝。error {type,code,text}。bye可主动退出；TCP FIN/RST统一清理并发布最新users。服务器启动/停止可重复，停止断开所有连接，保留进程。恶意JSON和过大帧隔离处理，未知类型返回error。

服务端参数：--headless --port N --log FILE；客户端参数--host --port --name --connect。服务器仅默认监听127.0.0.1，可在GUI选0.0.0.0。日志UTF-8，含时间、thread id、START/JOIN/LEAVE/BROADCAST/PRIVATE/ERROR/STOP事件及消息序号，不存凭据。

文件：common/serverworker.h/.cpp 网络逻辑；common/chatwidgets.h/.cpp 服务端和客户端窗口；server/server.pro与main.cpp；client/client.pro与main.cpp；Lab4Chat.pro subdirs。测试tests/test_chat.py使用实际TCP验证3客户端、列表一致、广播私聊、主动退出RST、重启、快速发送、分包粘包与非法JSON。截图和视频必须来自实际GUI运行。Git提交逐阶段真实记录；未确定目标远程仓库时不声称已上传GitHub。
