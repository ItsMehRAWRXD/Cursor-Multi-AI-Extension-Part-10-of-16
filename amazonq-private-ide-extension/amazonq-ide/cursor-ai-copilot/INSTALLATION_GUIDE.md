# Cursor AI Copilot - Installation Guide

## Quick Installation

### Method 1: Manual Installation (Recommended)

1. **Open PowerShell as Administrator** and run:
   ```powershell
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
   ```

2. **Navigate to the extension directory:**
   ```bash
   cd "D:\cursor-multi-ai-extension\amazonq-private-ide-extension\amazonq-ide\cursor-ai-copilot"
   ```

3. **Install dependencies:**
   ```bash
   npm install
   ```

4. **Build the extension:**
   ```bash
   npm run compile
   ```

5. **Package the extension:**
   ```bash
   npx vsce package
   ```

6. **Install in Cursor:**
   - Open Cursor IDE
   - Press `Ctrl+Shift+X` to open Extensions
   - Click the "..." menu (three dots)
   - Select "Install from VSIX..."
   - Navigate to the extension folder and select the `.vsix` file

### Method 2: Using the Build Script

1. **Run the build script:**
   ```bash
   .\build.bat
   ```

2. **Follow the installation instructions** that appear after the build completes.

## After Installation

### First Time Setup

1. **Activate the extension:**
   - Press `Ctrl+Shift+P`
   - Type "Activate AI Copilot" and run it

2. **Authenticate with ChatGPT:**
   - Press `Ctrl+Shift+P`
   - Type "Authenticate with ChatGPT" and run it
   - Complete the login process in the browser window that opens

3. **Start using AI features:**
   - Press `Ctrl+Shift+A` to open AI chat
   - Select code and right-click for AI actions

## Features Available

### 🤖 AI Chat
- Press `Ctrl+Shift+A` to open the chat panel
- Ask questions about your code
- Get explanations and suggestions

### 💡 Code Actions
- **Explain Code**: Select code and right-click → "Explain Code"
- **Refactor Code**: Select code and right-click → "Refactor Code"
- **Generate Code**: Right-click → "Generate Code"
- **Optimize Code**: Select code and right-click → "Optimize Code"

### ⌨️ Keyboard Shortcuts
- `Ctrl+Shift+A` - Open AI Chat
- `Ctrl+Shift+E` - Explain selected code
- `Ctrl+Shift+R` - Refactor selected code

### 🔧 Configuration

Open Cursor settings and search for "cursor-ai-copilot" to configure:

- **Provider**: Choose AI provider (ChatGPT, Claude, etc.)
- **Model**: Select AI model (gpt-4, gpt-3.5-turbo, etc.)
- **Auto Complete**: Enable/disable automatic code completion
- **Temperature**: Control AI creativity (0-2)

## Troubleshooting

### Common Issues

1. **PowerShell Execution Policy Error:**
   ```powershell
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
   ```

2. **Authentication Fails:**
   - Make sure you're logged into ChatGPT in your browser
   - Try logging out and logging back in
   - Check that the browser window completed the login process

3. **Extension Not Working:**
   - Restart Cursor after installation
   - Check that you're authenticated
   - Verify the extension is enabled in Extensions panel

4. **AI Requests Fail:**
   - Check your internet connection
   - Try re-authenticating
   - Verify you're logged into ChatGPT

### Debug Mode

Enable debug logging in settings:
```json
{
  "cursor-ai-copilot.debug": true
}
```

## Support

If you encounter issues:

1. Check the troubleshooting section above
2. Verify your Cursor version is up to date
3. Try reinstalling the extension
4. Check the Cursor developer console for errors

## Features Overview

### 🎯 What This Extension Does

- **AI-Powered Chat**: Interactive conversations with AI models
- **Code Explanation**: Get detailed explanations of your code
- **Code Refactoring**: AI-powered code improvement suggestions
- **Code Generation**: Create code from natural language
- **Code Optimization**: Performance and quality improvements
- **Intelligent Completion**: Context-aware code suggestions
- **Hover Analysis**: Get information about code elements

### 🚀 Why Use This Extension

- **No API Key Required**: Uses web authentication with ChatGPT
- **Context-Aware**: Understands your code and provides relevant suggestions
- **Multi-Language Support**: Works with any programming language
- **Real-Time Assistance**: Get help as you code
- **Professional Quality**: Enterprise-grade AI assistance

## Next Steps

After installation:

1. **Try the AI Chat**: Press `Ctrl+Shift+A` and ask "How do I create a React component?"
2. **Test Code Explanation**: Select some code and press `Ctrl+Shift+E`
3. **Experiment with Code Generation**: Right-click and select "Generate Code"
4. **Explore Settings**: Customize the extension to your preferences

Enjoy your new AI-powered coding experience! 🚀
