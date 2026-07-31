from __future__ import annotations

import sys


def main() -> int:
    try:
        from config import settings
        from database import database_connection
    except ModuleNotFoundError as error:
        print(f"[失败] 缺少 Python 依赖：{error.name}")
        print("请先执行：python -m pip install -r requirements.txt")
        return 1

    print(f"[信息] Python: {sys.version.split()[0]}")
    print(f"[信息] WebSocket: ws://{settings.host}:{settings.port}/ws/agent")
    print(f"[信息] Kimi model: {settings.kimi_model}")
    print("[通过] KIMI_API_KEY 已配置" if settings.kimi_api_key else "[提醒] KIMI_API_KEY 尚未配置")

    try:
        with database_connection() as connection, connection.cursor() as cursor:
            cursor.execute("SELECT DATABASE() AS database_name, VERSION() AS version")
            row = cursor.fetchone() or {}
        print(f"[通过] MySQL 已连接：{row.get('database_name', settings.database_name)}")
        print(f"[信息] MySQL version: {row.get('version', 'unknown')}")
    except Exception as error:
        print(f"[失败] MySQL 连接失败：{error}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
