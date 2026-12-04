# 实验三：医院患者信息管理

陈奕锋，2024414300205，软件三班。Windows 64 位，Qt 6.7.3，Qt Widgets / SQL / Test，SQLite，qmake。

## 运行

打开便携程序目录中的 Hospital.exe。演示用户名 `admin`，初始密码 `123456`。
默认数据库位于当前用户的 AppLocalDataLocation/QtHospitalLab3/hospital.sqlite；首次运行会建表并创建演示账户。
可使用 `Hospital.exe --db 数据库文件完整路径` 指定其他 SQLite 文件。上级目录须已存在。
所有演示患者均为虚构数据。身份证校验仅检查18位格式，未实现地区、生日及校验码的真实性核验。

## 功能与结构

- QStackedWidget 管理登录、首页、列表和编辑页；工具栏用代码添加按钮并显示姓名学号。
- QSqlQueryModel 向 QTableView 提供只读查询结果。编辑在表单中进行，保存后重新查询并清除旧筛选。
- GenderDelegate 将 0/1/2 显示为未说明/男/女；QDataWidgetMapper 使用该委托同步性别编辑器与临时表单模型。
- DatabaseService 负责数据库连接、登录、输入校验和事务写入；Hospital 负责控件、页面及查询结果展示。
- 参数绑定处理姓名、身份证号、手机号搜索与数据写入。患者操作和 History 日志在同一事务中提交。
- 年龄按出生日期在查询时计算，避免保存后逐年失效。密码采用随机盐和 SHA-256 演示实现。
- 已保存增删改审计记录，未提供独立日志查询页；医生和科室管理为选做，本版本未实现。

## 建表

`schema.sql` 可在 Navicat 的 SQLite 新建查询窗口执行，创建 User、Patient、History。
程序也从资源文件运行同一脚本。脚本只建表，演示账户由程序首次连接时初始化。
字段约束、唯一身份证号、主键及外键见脚本。PRAGMA foreign_keys 只影响当前连接，程序每次连接均执行。

## 编译和测试

在配置了 Qt 6.7.3 MinGW 环境的终端中，分别在独立构建目录运行：

```
qmake 路径/Lab3/hospital.pro
mingw32-make -j4
```

数据库测试改用 `tests.pro` 生成工程，运行 release/HospitalTests.exe。
测试覆盖连接失败、未登录写入、错误登录、缺失姓名、重复身份证、修改持久化、未来出生日期、重复删除和事务日志数量。
QtTest-final.txt 的4项通过包含初始化和清理，两项实际测试函数内有多个断言。
QtTest-unimplemented.txt 是尚未实现接口时的失败证据，不能当作完成版本的故障记录。

`demo.pro` 生成 HospitalDemo，参数为输出目录和 FFmpeg 程序路径。
演示程序仅重置它自己创建的 hospital-demo.sqlite，不应把用户自己的数据库替换为该文件。
录制捕获真实 Qt 控件的连续渲染画面，由 QtTest 触发按钮事件，并自动核对数据库与界面；不是手工桌面操作录像。
为避免占用桌面，可使用 Qt offscreen 平台，演示程序显式加载系统微软雅黑字体。

## AI 辅助

代码、测试及材料由 AI 辅助实现。学生需亲自复测、理解事务与 Model/View 刷新流程，并按实际情况补充自己的修改记录。
Git 分支 `lab3-hospital` 保留实际实现顺序；未修改实验一和实验二的工程。
