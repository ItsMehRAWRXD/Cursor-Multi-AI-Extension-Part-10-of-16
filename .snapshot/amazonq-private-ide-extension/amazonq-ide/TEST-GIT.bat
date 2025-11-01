@echo off
echo Testing Git Integration
echo =======================
echo.

echo [1/11] Git Status
curl -s http://localhost:3000/api/git/status
echo.
echo.

echo [2/11] Stage File
curl -s -X POST http://localhost:3000/api/git/stage -H "Content-Type: application/json" -d "{\"file\":\"test.js\"}"
echo.
echo.

echo [3/11] Git Status After Stage
curl -s http://localhost:3000/api/git/status
echo.
echo.

echo [4/11] Commit Changes
curl -s -X POST http://localhost:3000/api/git/commit -H "Content-Type: application/json" -d "{\"message\":\"Test commit\",\"author\":\"Test User\"}"
echo.
echo.

echo [5/11] Get Branches
curl -s http://localhost:3000/api/git/branches
echo.
echo.

echo [6/11] Create Branch
curl -s -X POST http://localhost:3000/api/git/branch -H "Content-Type: application/json" -d "{\"name\":\"feature-test\",\"action\":\"create\"}"
echo.
echo.

echo [7/11] Switch Branch
curl -s -X POST http://localhost:3000/api/git/branch -H "Content-Type: application/json" -d "{\"name\":\"feature-test\",\"action\":\"switch\"}"
echo.
echo.

echo [8/11] Get History
curl -s http://localhost:3000/api/git/history?limit=10
echo.
echo.

echo [9/11] Get Diff
curl -s http://localhost:3000/api/git/diff/test.js
echo.
echo.

echo [10/11] Get Blame
curl -s http://localhost:3000/api/git/blame/test.js
echo.
echo.

echo [11/11] Unstage File
curl -s -X POST http://localhost:3000/api/git/unstage -H "Content-Type: application/json" -d "{\"file\":\"test.js\"}"
echo.
echo.

echo =======================
echo Git integration tests complete
ping 127.0.0.1 -n 3 >nul
exit /b 0
