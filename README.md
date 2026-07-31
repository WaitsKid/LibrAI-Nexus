# LibrAI Nexus

这是我围绕图书借阅、读者社区和后台管理完成的一套 Qt 桌面客户端。我用 **Qt Quick / QML** 实现界面，把登录、检索、借阅、预约、订单等业务放在 C++ Service / Model 中，数据统一存入 MySQL；AI 助手作为可选服务，通过 WebSocket 接入客户端。

项目里我没有把业务逻辑堆在 QML 中，而是让 QML 负责交互和状态展示，C++ 负责数据库访问、权限判断和流程校验。这样页面之间能复用同一套后端服务，后续增加功能时也更容易维护。

## 我完成的功能

### 读者端

- 注册、登录、资料修改和密码管理
- 图书检索、分类筛选、详情查看和库存展示
- 借阅申请、续借、归还申请和借阅记录
- 无库存图书预约、排队位置和到书期限
- 收藏、最近浏览、社区动态、评论和消息通知
- 购物车、订单状态流转和 VIP 折扣
- WebSocket AI 助手，可查询馆藏和个人业务数据，并执行经过确认的操作

### 管理员端

- 平台数据概览
- 图书、分类和库存管理
- 借阅审核、预约队列和借阅规则配置
- 读者状态、黑名单、信用分和会员等级管理
- 社区内容审核与数据统计

## 技术实现

```text
QML 页面与组件
        │
        ▼
C++ Service / QAbstractListModel
        │
        ▼
MySQL

Qt QWebSocket ── FastAPI Agent ── Kimi API
```

- 共享后端对象使用 `QML_SINGLETON + QML_NAMED_ELEMENT`，由 `qt_add_qml_module` 注册
- QML 负责布局、交互和状态展示，C++ 负责数据库访问和业务校验
- 列表数据使用 `QAbstractListModel` 暴露给 QML
- 数据库访问基于 Qt SQL，Agent 服务通过 PyMySQL 读取同一套业务数据
- 配置文件、API Key 和邮箱授权码与源码分离

## 开发环境

- Qt 6.9.1
- Qt Quick / QML
- C++17 / CMake
- MySQL 8.x
- Python 3.10+
- FastAPI / WebSocket / PyMySQL

## 目录

```text
LibrAI-Nexus/
├── Components/        # 通用 QML 组件
├── Pages/             # 登录、读者端和管理员端页面
├── Interface/         # C++ 业务服务
├── Models/            # QAbstractListModel 数据模型
├── Resource/          # 图标、封面和界面资源
├── Config/            # 本地配置示例
├── database/          # 数据库结构与迁移脚本
├── ai_agent/          # Python Agent 服务
├── Main.qml
├── main.cpp
└── CMakeLists.txt
```

## 运行

### 1. 初始化数据库

先执行 `database/schema.sql`，再按编号顺序执行 `database/migrations/` 中的 SQL。完整顺序见 [database/README.md](database/README.md)。

### 2. 配置本地连接

```text
Config/database.example.json → Config/database.json
Config/email.example.json    → Config/email.json      # 需要邮件验证码时配置
Config/ai_agent.example.json → Config/ai_agent.json   # 启用 Agent 时配置
```

这些本地文件已加入 `.gitignore`。

### 3. 构建 Qt 客户端

使用 Qt Creator 打开根目录 `CMakeLists.txt`，选择 Qt 6.9.1 MinGW 64-bit 或 MSVC Kit，重新运行 CMake 后编译。

### 4. 启动 Agent（可选）

Agent 的安装和启动方法见 [ai_agent/README.md](ai_agent/README.md)。没有启动 Agent 时，其他图书管理功能仍可单独运行。

## 项目说明

这是一个用于 Qt/C++ 学习和实习作品展示的桌面端项目。购物和支付部分是本地业务流程演示，不接入真实支付；AI 助手需要自行配置模型接口密钥。

## 运行截图(大致样式)

### 登录

![图书中心](screenshots/login.png)

### 统计中心

![管理员后台](screenshots/statistics.png)

### AI 助手

![AI 助手](screenshots/AiAssistant.png)

**作者：何辉 / WaitsKid**
