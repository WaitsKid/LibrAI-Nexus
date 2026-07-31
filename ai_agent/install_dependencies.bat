@echo off
chcp 65001 >nul
cd /d "%~dp0"
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
if errorlevel 1 (
    echo.
    echo 依赖安装失败，请确认 PyCharm 当前解释器和 python 命令指向同一个环境。
    pause
    exit /b 1
)
echo.
echo Agent 依赖安装完成。
pause
