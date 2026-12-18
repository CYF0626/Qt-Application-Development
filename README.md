# 实验4 多线程程序设计

Qt多用户聊天室，课程：Qt应用程序开发，2026年秋季。

## 功能

服务端启动/停止，3个及以上客户端同时在线；JSON广播；在线用户列表同步；私聊；主动退出和异常断开清理；客户端断线提示与手动重连；按客户端缓冲处理TCP分包和粘包；帧和文本长度限制；带线程ID与消息序号的UTF-8日志。

网络worker通过moveToThread运行在独立QThread，监听器与服务端socket均在该线程创建和使用。界面通过排队信号槽接收日志和状态。客户端使用非阻塞QTcpSocket。未实现选做的聊天业务线程池；demo录制为同进程内三个独立客户端对象，每个都建立实际TCP连接，源码中的独立ChatClient可另开三个进程验证。

## 构建

原要求为Qt5.12.11；本机实测环境为Qt5.12.12 + MinGW7.3.0 64位，使用Qt5.12 API与C++11。打开Lab4Chat.pro，使用MinGW kit构建。命令行示例：

```powershell
$env:PATH='C:\Qt\Qt5.12.12\5.12.12\mingw73_64\bin;C:\Qt\Qt5.12.12\Tools\mingw730_64\bin;'+$env:PATH
mkdir build-shadow
cd build-shadow
qmake ..\Lab4Chat.pro
mingw32-make -j4
```

四个子工程编译后输出至源码目录旁的build/bin。分发给同学时使用windeployqt收集所需DLL及platforms插件，双击运行ChatServer.exe、ChatClient.exe。默认IP127.0.0.1，端口45454。局域网演示可在服务端填写0.0.0.0，客户端填写服务器实际IP。SemaphoreDemo.exe使用QThread子类与两个QSemaphore演示容量4的生产者消费者队列，20个整数之和应为210。

## 实际TCP验收测试

需Python3（只用标准库），Qt运行库在PATH或可执行文件旁。

```powershell
python tests/test_chat.py --server ../build/bin/ChatServer.exe --evidence evidence
```

覆盖7类测试：3客户端广播和私聊隔离；主动退出与RST异常退出；120条连续广播每端恰收一次；分包/粘包/非法JSON；服务器进程关闭后重启重连；重复昵称；超长帧隔离。

## 演示

```powershell
git log --oneline --all
ChatDemo.exe --git-log git-log.txt --record recording
```

ChatDemo自动运行约47秒，真实调用相同界面和TCP收发代码，展示三端在线、广播、私聊、退出、服务端停止与重连及连续发送。record参数保存应用窗口实际帧、截图、服务器日志和可核对的observations.json，不录制桌面其他窗口。无record参数也可以运行。

## 协议

UTF-8 JSON对象以LF结束，最大帧65536字节。hello(name)登录；chat(text,to)发送，to为*或用户ID；bye退出。服务端发送welcome、users、message和error。message的from由服务端绑定的昵称决定，seq为全局消息序号，scope为broadcast或private。客户端只显示服务端回传，避免发送端重复回显。

## 验证记录与AI辅助

本项目使用AI辅助编写，由实际编译、TCP测试、日志与GUI运行记录验证。首次运行中，Windows强制终止服务端返回RST，原测试仅接受FIN而报错；已据操作系统实际语义修订验收，保留了失败记录与成功记录。审阅中还将客户端缓冲限制从总缓存字节数改为逐帧检查，避免多条合法粘连消息被总量误拒绝。详见实验报告及测试附件。服务端按独立连接的字节缓冲提帧，没有把一次readAll当作一条完整JSON。

GitHub分支：https://github.com/CYF0626/Qt-Application-Development/tree/lab4-chat

参考：Qt的QThread、Threads and QObjects与QTcpSocket官方文档。
https://doc.qt.io/qt-6/qthread.html
https://doc.qt.io/qt-6/threads-qobject.html
https://doc.qt.io/qt-6/qtcpsocket.html

补充GUI回归：tests/gui_checks.pro链接真实生产窗口类，检查100条长消息、连接被拒绝后立即恢复按钮、监听端口被占用。Qt的error信号可能在socket状态尚未变成Unconnected时发出，因此错误处理统一abort并清理界面，不等待后续disconnected或超时。

退出回归另外核对进程返回码。初次GUI检查虽已打印三项PASS，退出却发生异常；ChatClientWindow显式析构时先停止timer、断开socket到窗口的回调并abort，避免QWidget删除子socket时回调已析构的派生成员。修订后GUI进程返回0。连接失败验收等待6.5秒以覆盖程序5秒超时窗口，不能用2.5秒提前判失败。
