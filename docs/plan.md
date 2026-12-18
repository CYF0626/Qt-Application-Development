# 实验4 Implementation Plan

> For agentic workers: execute the authorized task inline with focused parallel building and review.

Goal: 可运行的Qt多线程聊天室、测试证据、模板报告PDF/DOCX、演示视频和源码包。
Architecture: 界面线程通过排队信号槽控制专用网络worker，TCP JSON行协议维护在线状态和消息路由。
Tech Stack: Qt5 C++11 Widgets Network，qmake subdirs，Python标准库黑盒测试，Git。
Spec: docs/design.md

## Global constraints
- 不阻塞GUI；socket只在所属线程访问；正确回收线程。
- 源码和报告身份为陈奕锋2024414300205软件三班，模板学期2026年秋季。
- 运行证据真实生成，不伪造截图、结果、GitHub上传。

## Review focus
- 分包、粘包与非法帧不导致误解析或服务器退出。
- RST、主动退出、服务器停止后列表清空，重连不重复连接槽。
- 连发消息每客户端各收一次，有序seq；私聊隔离。
- 端口占用和连接拒绝可见；线程停止后可重复启动。
- 线程退出和deleteLater安全，消息中HTML按纯文本展示。

## Tasks
- [ ] 先编写真实TCP黑盒测试并运行观察缺失实现失败。
- [ ] 实现并编译server/client subdirs；运行全套测试直至通过。
- [ ] 独立审阅并修复并发/生命周期风险，新增回归测试。
- [ ] 运行真实GUI并录制3客户端/广播/加入退出/断线重连/私聊/Git日志；保存截图。
- [ ] 在原模板填写步骤、源码摘录、实测数据和AI辅助过程；生成PDF并逐页检查。
- [ ] 打包源码、可运行程序、测试、日志、视频及报告；核对所有要求并明确远程GitHub状态。
