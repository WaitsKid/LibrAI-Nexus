from __future__ import annotations

import json
import os
from dataclasses import dataclass
from pathlib import Path

from dotenv import load_dotenv


AGENT_DIR = Path(__file__).resolve().parent
PROJECT_DIR = AGENT_DIR.parent
load_dotenv(AGENT_DIR / ".env")


@dataclass(frozen=True)
class Settings:
    host: str
    port: int
    kimi_api_key: str
    kimi_base_url: str
    kimi_model: str
    thinking_enabled: bool
    max_completion_tokens: int
    max_agent_steps: int
    database_host: str
    database_port: int
    database_name: str
    database_user: str
    database_password: str


def _as_bool(value: str | None, default: bool) -> bool:
    if value is None:
        return default
    return value.strip().lower() in {"1", "true", "yes", "on"}


def _load_database_config() -> dict:
    configured_path = os.getenv("LIBRAI_DATABASE_CONFIG", "").strip()
    path = Path(configured_path) if configured_path else PROJECT_DIR / "Config" / "database.json"
    if not path.exists():
        path = PROJECT_DIR / "Config" / "database.example.json"
    if not path.exists():
        return {}
    with path.open("r", encoding="utf-8") as file:
        return json.load(file)


def load_settings() -> Settings:
    database = _load_database_config()
    return Settings(
        host=os.getenv("AGENT_HOST", "127.0.0.1"),
        port=int(os.getenv("AGENT_PORT", "8765")),
        kimi_api_key=os.getenv("KIMI_API_KEY", "").strip(),
        kimi_base_url=os.getenv("KIMI_BASE_URL", "https://api.kimi.com/coding/v1").rstrip("/"),
        kimi_model=os.getenv("KIMI_MODEL", "kimi-for-coding").strip(),
        thinking_enabled=_as_bool(os.getenv("KIMI_THINKING_ENABLED"), True),
        max_completion_tokens=int(os.getenv("KIMI_MAX_COMPLETION_TOKENS", "8192")),
        max_agent_steps=max(1, min(8, int(os.getenv("AGENT_MAX_STEPS", "5")))),
        database_host=os.getenv("DB_HOST", str(database.get("host", "127.0.0.1"))),
        database_port=int(os.getenv("DB_PORT", str(database.get("port", 3306)))),
        database_name=os.getenv("DB_NAME", str(database.get("database", "librai_nexus"))),
        database_user=os.getenv("DB_USER", str(database.get("username", "root"))),
        database_password=os.getenv("DB_PASSWORD", str(database.get("password", ""))),
    )


settings = load_settings()
