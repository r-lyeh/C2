@echo off
cd /d "%~dp0..\.."
python tests\cross_check\cross_check.py
pause
