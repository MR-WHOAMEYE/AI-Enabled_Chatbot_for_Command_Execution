#!/bin/bash
# Kill any running chatbot instances
pkill -f "./chatbot" 2>/dev/null

# Load environment
source .env

# Run with debug output
echo "=== Starting Chatbot with Debug Output ==="
echo "API Key: ${GEMINI_API_KEY:0:10}..."
echo ""

./chatbot 2>&1 | tee chatbot_debug.log
