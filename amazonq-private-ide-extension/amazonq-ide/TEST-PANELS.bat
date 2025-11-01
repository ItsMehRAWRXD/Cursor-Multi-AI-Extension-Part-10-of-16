@echo off
echo Testing Amazon Q IDE Panel Endpoints
echo =====================================
echo.

echo [1/9] Health Check
curl -s http://localhost:3000/api/health
echo.
echo.

echo [2/9] Server Status
curl -s http://localhost:3000/api/status
echo.
echo.

echo [3/9] All Panels
curl -s http://localhost:3000/api/panels
echo.
echo.

echo [4/9] Chat Panel Status
curl -s http://localhost:3000/api/chat
echo.
echo.

echo [5/9] Send Chat Message
curl -s -X POST http://localhost:3000/api/chat/message -H "Content-Type: application/json" -d "{\"message\":\"Hello Amazon Q\",\"provider\":\"amazonq\"}"
echo.
echo.

echo [6/9] File Explorer Panel
curl -s http://localhost:3000/api/files
echo.
echo.

echo [7/9] Terminal Panel Status
curl -s http://localhost:3000/api/terminal
echo.
echo.

echo [8/9] Settings Panel
curl -s http://localhost:3000/api/settings
echo.
echo.

echo [9/9] Update Settings
curl -s -X PUT http://localhost:3000/api/settings -H "Content-Type: application/json" -d "{\"theme\":\"dark\",\"fontSize\":16}"
echo.
echo.

echo =====================================
echo All panel tests complete
timeout /t 3 /nobreak >nul
exit /b 0
