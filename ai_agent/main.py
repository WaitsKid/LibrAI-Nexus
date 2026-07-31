from __future__ import annotations

import asyncio
from typing import Any

import uvicorn
from fastapi import FastAPI, WebSocket, WebSocketDisconnect

from agent import LibrAIAgent
from config import settings
from tools import UserContext


app = FastAPI(title="LibrAI Nexus Agent", version="1.0.0")
agent = LibrAIAgent()


@app.get("/health")
async def health() -> dict[str, Any]:
    return {
        "status": "ok",
        "model": agent.model_name,
        "websocket": "/ws/agent",
        "api_key_configured": bool(settings.kimi_api_key),
    }


@app.websocket("/ws/agent")
async def agent_socket(websocket: WebSocket) -> None:
    await websocket.accept()
    await websocket.send_json(
        {
            "type": "hello",
            "message": "LibrAI Agent WebSocket 已连接",
            "model": agent.model_name,
        }
    )

    current_task: asyncio.Task[None] | None = None

    async def emit(event: dict[str, Any]) -> None:
        await websocket.send_json(event)

    async def run_chat(payload: dict[str, Any]) -> None:
        session_id = str(payload.get("session_id", "")).strip()
        message = str(payload.get("message", "")).strip()
        user_data = payload.get("user") or {}
        if not session_id or not message:
            await emit({"type": "error", "message": "会话编号或消息内容为空。"})
            return

        user = UserContext(
            user_id=int(user_data.get("id", 0)),
            account=str(user_data.get("account", "")),
            name=str(user_data.get("name", "用户")),
            role=str(user_data.get("role", "reader")),
        )
        try:
            await agent.run(session_id, message, user, emit)
        except asyncio.CancelledError:
            await emit({"type": "cancelled"})
            raise
        except Exception as error:
            await emit({"type": "error", "message": _friendly_error(error)})

    try:
        while True:
            payload = await websocket.receive_json()
            message_type = str(payload.get("type", ""))

            if message_type == "chat":
                if current_task and not current_task.done():
                    await emit({"type": "error", "message": "上一项任务仍在执行，请先停止或等待完成。"})
                    continue
                current_task = asyncio.create_task(run_chat(payload))
                continue

            if message_type == "cancel":
                if current_task and not current_task.done():
                    current_task.cancel()
                else:
                    await emit({"type": "cancelled"})
                continue

            if message_type == "clear":
                session_id = str(payload.get("session_id", "")).strip()
                if current_task and not current_task.done():
                    current_task.cancel()
                if session_id:
                    agent.clear_session(session_id)
                await emit({"type": "status", "message": "服务端对话上下文已清空。"})
                continue

            if message_type == "ping":
                await emit({"type": "pong"})
    except WebSocketDisconnect:
        pass
    finally:
        if current_task and not current_task.done():
            current_task.cancel()


def _friendly_error(error: Exception) -> str:
    text = str(error).strip() or error.__class__.__name__
    lowered = text.lower()
    if "401" in lowered or "unauthorized" in lowered or "invalid api key" in lowered:
        return "Kimi API Key 无效或没有访问权限，请检查 ai_agent/.env。"
    if "connection" in lowered and "mysql" in lowered:
        return "Agent 无法连接 MySQL，请检查 Config/database.json 和 MySQL 服务。"
    if "doesn't exist" in lowered or "unknown column" in lowered:
        return "数据库结构不完整，请按 database/README.md 完成迁移。"
    return text


if __name__ == "__main__":
    uvicorn.run("main:app", host=settings.host, port=settings.port, reload=False)
