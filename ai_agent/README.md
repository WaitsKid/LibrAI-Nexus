# LibrAI Nexus Agent 服务

这是我为 LibrAI Nexus 单独写的 Python 服务。Qt 客户端通过 WebSocket 发送用户问题，服务端负责调用 Kimi、访问 MySQL，并把回答和工具执行结果实时返回到界面。

## 主要文件

- `main.py`：FastAPI 和 WebSocket 入口
- `agent.py`：会话上下文、工具调用循环和任务状态
- `kimi_client.py`：Kimi 接口与流式响应解析
- `tools.py`：馆藏、借阅、预约、购物车、订单和后台概览工具
- `database.py`：MySQL 连接
- `config.py`：读取 `.env` 和数据库配置

## 启动

```bash
cd ai_agent
python -m venv .venv
```

Windows：

```bash
.venv\Scripts\activate
python -m pip install -r requirements.txt
copy .env.example .env
python check_environment.py
python main.py
```

在 `.env` 中填写 `KIMI_API_KEY`。数据库连接由项目根目录下的 `Config/database.json` 提供，Qt 客户端默认连接：

```text
ws://127.0.0.1:8765/ws/agent
```

## 工具范围

只读工具用于查询馆藏、借阅规则、个人记录、购物车、订单和管理员概览；加入购物车、提交借阅、提交预约属于写操作，只有收到用户明确指令时才执行。

`.env`、数据库密码和邮箱授权码只保存在本地配置中，不应提交到公开仓库。
