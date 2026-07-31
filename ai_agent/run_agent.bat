@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist ".env" (
    echo 缺少 ai_agent\.env，请先复制 .env.example 并填写 KIMI_API_KEY。
    pause
    exit /b 1
)
python main.py
if errorlevel 1 pause
