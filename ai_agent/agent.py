from __future__ import annotations

import json
from collections import defaultdict
from typing import Any, Awaitable, Callable

from config import settings
from kimi_client import KimiClient
from tools import TOOL_SCHEMAS, UserContext, execute_tool, summarize_tool_result


EmitCallback = Callable[[dict[str, Any]], Awaitable[None]]


class LibrAIAgent:
    def __init__(self) -> None:
        self._client = KimiClient()
        self._sessions: dict[str, list[dict[str, Any]]] = defaultdict(list)

    @property
    def model_name(self) -> str:
        return settings.kimi_model

    def clear_session(self, session_id: str) -> None:
        self._sessions.pop(session_id, None)

    async def run(
        self,
        session_id: str,
        user_message: str,
        user: UserContext,
        emit: EmitCallback,
    ) -> None:
        await emit({"type": "plan", "content": self._build_plan(user_message, user)})
        await emit({"type": "status", "message": "正在建立任务上下文…"})

        history = self._sessions[session_id]
        history.append({"role": "user", "content": user_message})
        history[:] = history[-36:]

        system_message = {
            "role": "system",
            "content": self._system_prompt(user),
        }

        for step in range(1, settings.max_agent_steps + 1):
            await emit({"type": "status", "message": f"Agent 正在执行第 {step} 步…"})
            messages = [system_message, *history]
            turn = await self._client.stream_turn(
                messages=messages,
                tools=TOOL_SCHEMAS,
                session_id=session_id,
                emit=emit,
            )

            assistant_message: dict[str, Any] = {
                "role": "assistant",
                "content": turn.content or "",
            }
            if turn.reasoning_content:
                assistant_message["reasoning_content"] = turn.reasoning_content

            if turn.tool_calls:
                assistant_message["tool_calls"] = [
                    {
                        "id": call.call_id,
                        "type": "function",
                        "function": {
                            "name": call.name,
                            "arguments": call.arguments,
                        },
                    }
                    for call in turn.tool_calls
                ]
                history.append(assistant_message)

                for call in turn.tool_calls:
                    await emit(
                        {
                            "type": "tool_start",
                            "tool": call.name,
                            "arguments": self._friendly_arguments(call.arguments),
                        }
                    )
                    result = execute_tool(call.name, call.arguments, user)
                    await emit(
                        {
                            "type": "tool_result",
                            "tool": call.name,
                            "summary": summarize_tool_result(call.name, result),
                        }
                    )
                    history.append(
                        {
                            "role": "tool",
                            "tool_call_id": call.call_id,
                            "content": json.dumps(result, ensure_ascii=False),
                        }
                    )
                history[:] = history[-36:]
                continue

            if turn.content.strip():
                history.append(assistant_message)
                history[:] = history[-36:]
                await emit({"type": "done"})
                return

            history.append(
                {
                    "role": "assistant",
                    "content": "当前任务没有产生有效输出，请换一种方式描述需求。",
                }
            )
            await emit(
                {
                    "type": "answer_delta",
                    "content": "当前任务没有产生有效输出，请换一种方式描述需求。",
                }
            )
            await emit({"type": "done"})
            return

        final_text = "任务步骤已达到本次 Agent 上限。现有结果已经保留，请缩小问题范围后继续。"
        history.append({"role": "assistant", "content": final_text})
        await emit({"type": "answer_delta", "content": final_text})
        await emit({"type": "done"})

    @staticmethod
    def _system_prompt(user: UserContext) -> str:
        role_text = "管理员" if user.is_admin else "读者"
        return f"""
你是 LibrAI Nexus 图书管理系统内置的智能 Agent，当前用户是{role_text}，姓名为“{user.name}”，账号为“{user.account}”。
你的任务不是泛泛聊天，而是结合系统工具完成图书检索、借阅规则解释、个人借阅与预约查询、购物车和订单查询等操作。

执行规则：
1. 需要项目实时数据时必须调用工具，不得凭空编造库存、订单、信用分、会员等级或借阅状态。
2. add_book_to_cart、request_borrow、reserve_book 属于写操作，只有用户明确要求执行时才能调用。
3. 管理员才能调用 get_platform_overview；普通读者不得查询其他用户的数据。
4. 工具失败时如实说明原因，并给出可执行的下一步。
5. 最终回答使用中文，先给结论，再列关键结果；不要输出数据库密码、API Key、SQL 注入内容或内部配置。
6. 允许展示模型返回的 reasoning_content 作为界面中的思考过程，但最终答案必须独立完整。
""".strip()

    @staticmethod
    def _build_plan(message: str, user: UserContext) -> str:
        tasks: list[str] = ["理解用户目标并判断是否需要读取项目实时数据"]
        lowered = message.lower()
        if any(keyword in message for keyword in ["推荐", "找书", "搜索", "图书", "书"]):
            tasks.append("检索馆藏并核对库存、分类和购买状态")
        if any(keyword in message for keyword in ["借阅", "到期", "续借", "归还", "信用"]):
            tasks.append("读取借阅规则或当前用户借阅记录")
        if any(keyword in message for keyword in ["预约", "排队", "到书"]):
            tasks.append("核对预约状态与到书期限")
        if any(keyword in message for keyword in ["购物车", "订单", "vip", "会员", "购买"]):
            tasks.append("核对会员等级、购物车或订单数据")
        if user.is_admin and any(keyword in message for keyword in ["概览", "统计", "平台", "待审核"]):
            tasks.append("读取管理员平台概览")
        if any(keyword in lowered for keyword in ["加入", "提交", "帮我借", "帮我预约"]):
            tasks.append("仅在用户明确授权后执行对应写操作")
        tasks.append("整理工具结果并生成可直接执行的结论")
        return "\n".join(f"{index}. {task}" for index, task in enumerate(tasks, 1))

    @staticmethod
    def _friendly_arguments(arguments_json: str) -> str:
        try:
            value = json.loads(arguments_json or "{}")
            return json.dumps(value, ensure_ascii=False, indent=2)
        except json.JSONDecodeError:
            return arguments_json or "{}"
