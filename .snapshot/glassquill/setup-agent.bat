@echo off
echo Installing Ollama...
winget install Ollama.Ollama

echo.
echo Pulling qwen2.5-coder:7b model...
ollama pull qwen2.5-coder:7b

echo.
echo Installing Node.js dependencies...
npm install

echo.
echo Setup complete!
echo.
echo Usage: node agent.js "your prompt here"
echo Example: node agent.js "add a save button to GlassQuill"
