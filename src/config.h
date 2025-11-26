#ifndef CONFIG_H
#define CONFIG_H

// Application Configuration
#define APP_TITLE "AI Command Assistant"
#define APP_WIDTH 900
#define APP_HEIGHT 700
#define APP_ID "com.chatbot.assistant"

// UI Configuration
#define MAX_MESSAGE_LENGTH 4096
#define CHAT_HISTORY_MAX 1000

// Command Execution Configuration
#define COMMAND_PREFIX "run:"
#define COMMAND_TIMEOUT 30  // seconds
#define MAX_OUTPUT_LENGTH 8192

// Styling
#define CSS_FILE "assets/style.css"

// AI Configuration (placeholder for future integration)
#define AI_MODEL "gemini-1.5-flash"
#define AI_TEMPERATURE 0.7
#define API_TIMEOUT 30
#define API_MAX_RETRIES 3

// Environment variables
#define ENV_GEMINI_API_KEY "GEMINI_API_KEY"
#define ENV_GOOGLE_API_KEY "GOOGLE_API_KEY"

// Streaming Configuration
#define STREAMING_ENABLED 0  // Disabled - show responses immediately
#define STREAMING_CHAR_DELAY_MS 20  // 20ms between characters (~50 chars/second)

#endif // CONFIG_H
