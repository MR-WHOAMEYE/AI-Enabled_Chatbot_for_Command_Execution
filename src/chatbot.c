#include "chatbot.h"
#include "executor.h"
#include "api_client.h"
#include "platform.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <glib.h>

// Load .env file and set environment variables
static void load_env_file(void) {
    FILE *file = fopen(".env", "r");
    if (!file) {
        // Try parent directory
        file = fopen("../.env", "r");
        if (!file) return;
    }
    
    char line[512];
    while (fgets(line, sizeof(line), file)) {
        // Skip comments and empty lines
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        
        // Remove newline and carriage return
        line[strcspn(line, "\r\n")] = 0;
        
        // Skip empty lines after trimming
        if (strlen(line) == 0) continue;
        
        // Remove 'export ' prefix if present
        char *start = line;
        if (strncmp(line, "export ", 7) == 0) {
            start = line + 7;
        }
        
        // Find '=' separator
        char *equals = strchr(start, '=');
        if (!equals) continue;
        
        // Split into key and value
        *equals = '\0';
        char *key = start;
        char *value = equals + 1;
        
        // Remove quotes from value if present
        if (value[0] == '"' || value[0] == '\'') {
            value++;
            size_t len = strlen(value);
            if (len > 0 && (value[len-1] == '"' || value[len-1] == '\'')) {
                value[len-1] = '\0';
            }
        }
        
        // Set environment variable
        setenv(key, value, 1);
    }
    
    fclose(file);
}

// Initialize chatbot application
void chatbot_init(ChatbotApp *app) {
    app->messages = NULL;
    app->waiting_for_response = FALSE;
    
    // Load .env file first
    load_env_file();
    
    // Initialize platform detection
    app->platform_info = platform_init();
    
    // Initialize API client
    app->api_config = api_client_init();
    
    // Initialize conversation history (keep last 10 messages)
    app->conversation = conversation_history_new(10);
    
    // Debug: Check if API key was loaded
    APIConfig *config = (APIConfig*)app->api_config;
    if (config && config->api_key) {
        char *key_preview = g_strndup(config->api_key, 10);
        g_print("✓ API initialized with key: %s...\n", key_preview);
        g_free(key_preview);
    } else {
        g_print("⚠ API key not found in environment\n");
        g_print("  Set GEMINI_API_KEY environment variable or create .env file\n");
    }
}

// Cleanup chatbot resources
void chatbot_cleanup(ChatbotApp *app) {
    g_list_free_full(app->messages, (GDestroyNotify)message_free);
    app->messages = NULL;
    
    // Cleanup API and platform
    if (app->api_config) {
        api_client_free((APIConfig*)app->api_config);
        app->api_config = NULL;
    }
    if (app->platform_info) {
        platform_free((PlatformInfo*)app->platform_info);
        app->platform_info = NULL;
    }
    if (app->conversation) {
        conversation_history_free((ConversationHistory*)app->conversation);
        app->conversation = NULL;
    }
}

// Create a new message
Message* message_new(const char *content, MessageType type) {
    Message *msg = g_malloc(sizeof(Message));
    msg->content = g_strdup(content);
    msg->type = type;
    msg->timestamp = time(NULL);
    return msg;
}

// Free a message
void message_free(Message *msg) {
    if (msg) {
        g_free(msg->content);
        g_free(msg);
    }
}

// Add a message to the chat
void chatbot_add_message(ChatbotApp *app, const char *content, MessageType type) {
    Message *msg = message_new(content, type);
    app->messages = g_list_append(app->messages, msg);
    
    // Limit message history
    if (g_list_length(app->messages) > CHAT_HISTORY_MAX) {
        Message *old_msg = (Message*)app->messages->data;
        app->messages = g_list_remove(app->messages, old_msg);
        message_free(old_msg);
    }
}

// Check if input is a command
gboolean chatbot_is_command(const char *input) {
    if (!input) return FALSE;
    
    // Trim leading whitespace
    while (*input == ' ' || *input == '\t') input++;
    
    return g_str_has_prefix(input, COMMAND_PREFIX);
}

// Extract command from input
char* chatbot_extract_command(const char *input) {
    if (!chatbot_is_command(input)) return NULL;
    
    const char *cmd_start = strstr(input, COMMAND_PREFIX);
    if (!cmd_start) return NULL;
    
    cmd_start += strlen(COMMAND_PREFIX);
    
    // Skip whitespace after prefix
    while (*cmd_start == ' ' || *cmd_start == '\t') cmd_start++;
    
    return g_strdup(cmd_start);
}

// Generate AI response (now using real API)
char* chatbot_generate_response(const char *user_input) {
    if (!user_input || strlen(user_input) == 0) {
        return g_strdup("I didn't receive any input. How can I help you?");
    }
    
    // Try to use API first
    extern ChatbotApp *g_current_app; // Global reference set in ui.c
    if (g_current_app && g_current_app->api_config && g_current_app->platform_info) {
        APIConfig *config = (APIConfig*)g_current_app->api_config;
        PlatformInfo *platform = (PlatformInfo*)g_current_app->platform_info;
        ConversationHistory *history = (ConversationHistory*)g_current_app->conversation;
        
        // Check if API key is configured
        if (config->api_key) {
            g_print("DEBUG: Sending request to API with conversation context...\n");
            
            // Use retry logic with conversation history
            APIResponse *response = api_client_send_with_retry(user_input, config, platform->os, history);
            
            g_print("DEBUG: API response - success: %d, text: %s, error: %s\n", 
                    response->success, 
                    response->text ? "YES" : "NO",
                    response->error_message ? response->error_message : "none");
            
            if (response->success && response->text) {
                // Add to conversation history
                conversation_history_add(history, "user", user_input);
                conversation_history_add(history, "model", response->text);
                
                char *result = g_strdup(response->text);
                api_response_free(response);
                return result;
            } else {
                // API failed, show error and fall back to placeholder
                char *error_msg = g_strdup_printf("API Error: %s\n\nFalling back to placeholder mode.", 
                                                 response->error_message ? response->error_message : "Unknown error");
                g_print("ERROR: %s\n", error_msg);
                api_response_free(response);
                
                // Still return a helpful message
                g_free(error_msg);
            }
        } else {
            g_print("DEBUG: No API key found\n");
        }
    } else {
        g_print("DEBUG: App or config not initialized\n");
    }
    
    // Fallback to placeholder responses if API not available
    // Check if it's a command
    if (chatbot_is_command(user_input)) {
        return g_strdup("I'll execute that command for you.");
    }
    
    // Simple pattern matching for demonstration
    char *lower_input = g_ascii_strdown(user_input, -1);
    char *response = NULL;
    
    if (strstr(lower_input, "hello") || strstr(lower_input, "hi")) {
        response = g_strdup("Hello! I'm your AI Command Assistant. I can help you execute commands and answer questions about your development environment. Try typing 'run: ls' to list files!");
    } else if (strstr(lower_input, "help")) {
        response = g_strdup("I can help you with:\n"
                          "• Execute commands: Type 'run: <command>' (e.g., 'run: ls -la')\n"
                          "• Answer questions about your development environment\n"
                          "• Provide assistance with common tasks\n\n"
                          "What would you like to do?");
    } else if (strstr(lower_input, "what can you do") || strstr(lower_input, "capabilities")) {
        response = g_strdup("I'm an AI-powered command assistant that can:\n"
                          "✓ Execute shell commands safely\n"
                          "✓ Help with development tasks\n"
                          "✓ Provide information about your system\n"
                          "✓ Assist with common workflows\n\n"
                          "Try asking me to run a command or ask a question!");
    } else if (strstr(lower_input, "thank")) {
        response = g_strdup("You're welcome! Let me know if you need anything else.");
    } else {
        // Default response with helpful suggestions
        response = g_strdup_printf("I understand you said: \"%s\"\n\n"
                                  "Note: Set GEMINI_API_KEY environment variable for AI responses.\n"
                                  "To execute commands, use the format: run: <your command>\n\n"
                                  "For example: run: pwd", user_input);
    }
    
    g_free(lower_input);
    return response;
}
