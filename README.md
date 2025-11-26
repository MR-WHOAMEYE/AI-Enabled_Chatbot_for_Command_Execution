# AI Command Assistant 🤖

A powerful, cross-platform desktop application that bridges natural language and system commands using AI. Built with C, GTK4, and featuring a professional split-pane interface with integrated VTE terminal.

![AI Command Assistant](https://img.shields.io/badge/GTK-4.0-blue)
![Language](https://img.shields.io/badge/language-C-orange)
![VTE](https://img.shields.io/badge/VTE-2.91-green)
![License](https://img.shields.io/badge/license-MIT-green)

## ✨ Features

### 🧠 **AI-Powered Intelligence**
- **Google Gemini Integration** - Real AI responses using Gemini 2.5 Flash
- **Conversation Context** - Remembers last 10 messages for context-aware responses
- **Auto-Retry Logic** - Exponential backoff for API failures (503/429 errors)
- **Smart Command Parsing** - Automatically extracts commands from AI responses

### 🖥️ **Professional UI/UX**
- **Split-Pane Layout** - Resizable 60/40 split between chat and terminal
- **Real VTE Terminal** - Full shell integration on Linux (bash/zsh)
- **Animated Splash Screen** - Professional startup experience
- **Modern Dark Theme** - Vibrant colors, gradients, and glassmorphism effects
- **Message Bubbles** - Distinct styling for user, AI, system, and error messages

### 🛡️ **Safety & Auto-Execution**
- **Risk Assessment** - Classifies commands as SAFE, CAUTION, or DANGEROUS
- **Auto-Execution** - Automatically runs safe commands for streamlined workflow
- **User Confirmation** - Requires approval for dangerous commands (rm, sudo, etc.)
- **Blocked Commands** - Prevents execution of extremely dangerous operations

### 🔧 **Cross-Platform Support**
- **Linux** - Full VTE terminal with real shell, ANSI colors, 1000-line scrollback
- **Windows** - TextView fallback with command output display
- **Runtime Detection** - Automatically detects OS and adjusts behavior

## 📋 Prerequisites

### Required Dependencies

```bash
# Ubuntu/Debian
sudo apt install libgtk-4-dev libcurl4-openssl-dev libjson-c-dev libvte-2.91-gtk4-dev build-essential pkg-config

# Fedora
sudo dnf install gtk4-devel libcurl-devel json-c-devel vte291-gtk4-devel gcc make pkg-config

# Arch Linux
sudo pacman -S gtk4 curl json-c vte3 base-devel pkg-config
```

### API Key Setup

1. Get a free API key from [Google AI Studio](https://makersuite.google.com/app/apikey)
2. Create a `.env` file in the project root:

```bash
echo 'GEMINI_API_KEY="your_api_key_here"' > .env
```

## 🚀 Quick Start

```bash
# 1. Check dependencies
make check-deps

# 2. Build
make

# 3. Run
./chatbot
```

That's it! The application will automatically load your API key from `.env` and display the splash screen.

## 📖 Usage

### Natural Language Commands

Simply type what you want to do in plain English:

```
You: create a folder called myproject
AI: I'll help you create a folder...
    ```bash
    mkdir myproject
    ```
📋 Found command: mkdir myproject (Risk: Safe)
✓ Auto-executing: mkdir myproject
✓ Command sent to terminal
```

The command executes automatically in the VTE terminal on the right!

### Example Interactions

```
You: show me all python files
AI: [suggests: find . -name "*.py"]
Terminal: [executes and shows results]

You: what's in that file?
AI: [remembers context, asks which file or suggests cat command]
```

### Manual Command Execution

You can also execute commands directly:

```
You: run: ls -la
```

## 🏗️ Project Structure

```
chatbot/
├── src/
│   ├── main.c              # Entry point, GTK app initialization, splash screen
│   ├── chatbot.c/h         # Core logic, message management, .env loading
│   ├── ui.c/h              # GTK4 UI, split-pane layout, message bubbles
│   ├── splash.c/h          # Animated splash screen with loading messages
│   ├── terminal.c/h        # VTE terminal (Linux) / TextView (Windows)
│   ├── api_client.c/h      # Gemini API, conversation history, retry logic
│   ├── executor.c/h        # Command execution engine with safety checks
│   ├── command_parser.c/h  # Command extraction and risk assessment
│   ├── platform.c/h        # OS detection and platform utilities
│   └── config.h            # Application constants
├── assets/
│   └── style.css           # GTK CSS styling (dark theme, animations)
├── .env                    # Environment variables (API keys)
├── Makefile                # Build system
└── README.md               # This file
```

## ⚙️ Configuration

### Environment Variables (`.env`)

```bash
# Required
GEMINI_API_KEY="your_api_key_here"

# Optional
AI_MODEL="gemini-2.5-flash"
AUTO_EXECUTE_SAFE="true"
```

### Application Settings (`src/config.h`)

- Window dimensions
- Maximum message length
- Command timeout (30s default)
- Output size limits (10KB default)
- Conversation history size (10 messages)

## 🔒 Safety Features

1. **Risk Classification**
   - `SAFE`: Auto-executed (ls, pwd, echo, etc.)
   - `CAUTION`: Auto-executed (mkdir, touch, cp, etc.)
   - `DANGEROUS`: Requires confirmation (rm, sudo, chmod, etc.)
   - `BLOCKED`: Never executed (rm -rf /, dd, mkfs, etc.)

2. **Command Validation**
   - Input sanitization
   - Blacklist for dangerous operations
   - Output size limiting
   - Timeout protection (30s)

3. **Platform-Specific Rules**
   - Linux: bash/zsh command assessment
   - Windows: PowerShell cmdlet assessment

## 🛠️ Development

### Build Commands

```bash
make              # Compile
make clean        # Clean build artifacts
make debug        # Build with debug symbols (-g)
make run          # Build and run
make check-deps   # Verify all dependencies
```

### Code Style

- **Language**: C11 Standard
- **Indentation**: 4 spaces
- **Naming**: snake_case for functions, PascalCase for types
- **Comments**: Comprehensive documentation
- **Modularity**: Separation of concerns (UI, AI, Execution, Platform)

## 📊 Performance

- **Build Time**: ~3s (clean build)
- **Startup Time**: <1s (with splash screen)
- **Memory Usage**: ~45MB (with VTE)
- **API Response**: 1-3s (with retry logic)

## 🐛 Troubleshooting

### API Key Not Found
```bash
# Check .env file exists
ls -la .env

# Verify format (no spaces around =)
cat .env
```

### VTE Not Found (Linux)
```bash
# Install VTE library
sudo apt install libvte-2.91-gtk4-dev

# Verify installation
pkg-config --exists vte-2.91-gtk4 && echo "VTE found"
```

### Build Errors
```bash
# Check all dependencies
make check-deps

# Clean and rebuild
make clean && make
```

### Commands Not Executing
- Ensure command is not in blocked list
- Check terminal output for errors
- Verify API key is valid

## 🎯 Future Enhancements

- [ ] Streaming AI responses (character-by-character)
- [ ] Multiple AI model support (Claude, GPT-4, local LLMs)
- [ ] Terminal controls (clear, copy, stop buttons)
- [ ] Command history with autocomplete
- [ ] Syntax highlighting for code blocks
- [ ] Voice control (speech-to-text)
- [ ] Plugin system for custom extensions
- [ ] File drag-and-drop support

## 📄 License

MIT License - feel free to use and modify as needed.

## 🤝 Contributing

Contributions are welcome! Please feel free to submit issues or pull requests.

## 🙏 Acknowledgments

- **GTK Team** - For the excellent GTK4 framework
- **VTE Team** - For the terminal emulator library
- **Google** - For the Gemini API
- **Community** - For feedback and support

## 📞 Support

For issues, questions, or suggestions:
- Open an issue on GitHub
- Check existing documentation
- Review the code comments

---

**Built with ❤️ using C, GTK4, VTE, and AI**

*Version 1.0.0 - Production Ready*
