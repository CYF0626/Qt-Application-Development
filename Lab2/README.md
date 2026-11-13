# 实验二 简单文本编辑器
在 Qt Creator 中打开 editor.pro，选择 Desktop Qt 5.12.12 MinGW 64-bit，构建并运行。window.ui 可在 Qt Designer 中打开，菜单和工具栏共用 Action Editor 中的动作。中心控件为提升后的 CodeEdit。
- Ctrl+N 新建独立窗口，Ctrl+O 打开，Ctrl+S 保存，Ctrl+Shift+S 另存为，Ctrl+W 关闭。
- Ctrl+F 查找，Ctrl+H 替换，支持文末回绕和全部替换。
- 支持 UTF-8、UTF-8 BOM、LF 和 CRLF。混合换行按主要格式统一。格式菜单仅调整编辑器外观。行号选做项已实现。
- tests.pro 用于运行 QtTest；demo.pro 构建连续演示程序，参数为材料输出目录和 ffmpeg.exe 路径。运行前在输出目录创建 screenshots 子文件夹，运行目录设为仓库根目录以读取 Git 日志。
- Windows 便携版从 Editor-Windows 目录运行 SimpleEditor.exe，保留同目录 DLL 与插件。

