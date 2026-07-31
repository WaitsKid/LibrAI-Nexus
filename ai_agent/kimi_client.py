from __future__ import annotations

from dataclasses import dataclass
from typing import Any, Awaitable, Callable

from openai import AsyncOpenAI

from config import settings


EmitCallback = Callable[[dict[str, Any]], Awaitable[None]]


@dataclass
class ToolCall:
    call_id: str
    name: str
    arguments: str


@dataclass
class TurnResult:
    content: str
    reasoning_content: str
    tool_calls: list[ToolCall]
    finish_reason: str


class KimiClient:
    def __init__(self) -> None:
        self._client = AsyncOpenAI(
            api_key=settings.kimi_api_key or "missing-key",
            base_url=settings.kimi_base_url,
            timeout=90.0,
            max_retries=1,
        )

    async def stream_turn(
        self,
        messages: list[dict[str, Any]],
        tools: list[dict[str, Any]],
        session_id: str,
        emit: EmitCallback,
    ) -> TurnResult:
        if not settings.kimi_api_key:
            raise RuntimeError("KIMI_API_KEY 尚未配置。请复制 ai_agent/.env.example 为 .env 后填写 API Key。")

        request: dict[str, Any] = {
            "model": settings.kimi_model,
            "messages": messages,
            "tools": tools,
            "tool_choice": "auto",
            "stream": True,
            "max_tokens": settings.max_completion_tokens,
        }

        model_lower = settings.kimi_model.lower()
        if settings.thinking_enabled and (
            model_lower.startswith("kimi-k2.6")
            or model_lower.startswith("kimi-k2.5")
        ):
            request["extra_body"] = {
                "thinking": {"type": "enabled", "keep": "all"}
            }

        stream = await self._client.chat.completions.create(**request)
        content_parts: list[str] = []
        reasoning_parts: list[str] = []
        tool_fragments: dict[int, dict[str, str]] = {}
        finish_reason = ""

        async for chunk in stream:
            if not chunk.choices:
                continue
            choice = chunk.choices[0]
            finish_reason = choice.finish_reason or finish_reason
            delta = choice.delta

            content = getattr(delta, "content", None)
            if content:
                content_parts.append(content)
                await emit({"type": "answer_delta", "content": content})

            reasoning = getattr(delta, "reasoning_content", None)
            if not reasoning:
                model_extra = getattr(delta, "model_extra", None) or {}
                reasoning = model_extra.get("reasoning_content")
            if reasoning:
                reasoning_parts.append(reasoning)
                await emit({"type": "reasoning_delta", "content": reasoning})

            for fragment in getattr(delta, "tool_calls", None) or []:
                index = int(fragment.index or 0)
                current = tool_fragments.setdefault(
                    index,
                    {"id": "", "name": "", "arguments": ""},
                )
                if fragment.id:
                    current["id"] += fragment.id
                if fragment.function:
                    if fragment.function.name:
                        current["name"] += fragment.function.name
                    if fragment.function.arguments:
                        current["arguments"] += fragment.function.arguments

        tool_calls = [
            ToolCall(
                call_id=value["id"] or f"tool_call_{index}",
                name=value["name"],
                arguments=value["arguments"] or "{}",
            )
            for index, value in sorted(tool_fragments.items())
            if value["name"]
        ]
        return TurnResult(
            content="".join(content_parts),
            reasoning_content="".join(reasoning_parts),
            tool_calls=tool_calls,
            finish_reason=finish_reason,
        )
