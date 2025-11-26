#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <stdbool.h>
#include "platform.h"

// API provider types
typedef enum {
    API_PROVIDER_GEMINI,
    API_PROVIDER_OPENROUTER,
    API_PROVIDER_NONE
} APIProvider;

// API configuration
typedef struct {
    APIProvider provider;
    char *api_key;
    char *model;
    char *endpoint;
    int timeout_seconds;
    int max_retries;
} APIConfig;

// API response
typedef struct {
    char *text;
    bool success;
    char *error_message;
    int status_code;
} APIResponse;

// Conversation message
typedef struct {
    char *role;     // "user" or "model"
    char *content;
} ConversationMessage;

// Conversation history
typedef struct {
    ConversationMessage *messages;
    int count;
    int capacity;
    int max_messages;  // Maximum to keep (10)
} ConversationHistory;

// API client functions
APIConfig* api_client_init(void);
void api_client_free(APIConfig *config);

// Conversation management
ConversationHistory* conversation_history_new(int max_messages);
void conversation_history_add(ConversationHistory *history, const char *role, const char *content);
void conversation_history_free(ConversationHistory *history);

// Send message to API
APIResponse* api_client_send_message(const char *message, APIConfig *config, OSType os);
APIResponse* api_client_send_conversation(ConversationMessage *messages, int count, APIConfig *config, OSType os);
APIResponse* api_client_send_with_retry(const char *message, APIConfig *config, OSType os, ConversationHistory *history);

// Response handling
void api_response_free(APIResponse *response);

// Configuration
bool api_client_load_config(APIConfig *config);
const char* api_client_get_system_prompt(OSType os);

#endif // API_CLIENT_H
