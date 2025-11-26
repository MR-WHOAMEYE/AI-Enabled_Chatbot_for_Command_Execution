#include "api_client.h"
#include <curl/curl.h>
#include <json-c/json.h>
#include <string.h>
#include <stdlib.h>
#include <glib.h>

#define GEMINI_ENDPOINT "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent?key=%s"
#define OPENROUTER_ENDPOINT "https://openrouter.ai/api/v1/chat/completions"

// System prompts
static const char *SYSTEM_PROMPT_LINUX = 
    "You are an advanced AI assistant integrated into a Linux terminal environment with direct command execution capabilities.\n\n"
    
    "CRITICAL - DO NOT ASSUME:\n"
    "1. NEVER use placeholders like <filename>, [path], {variable}, or YOUR_VALUE\n"
    "2. If you need information (filename, path, value), ASK the user explicitly\n"
    "3. Do NOT assume file/directory names, locations, or values\n"
    "4. Do NOT generate example commands with fake data\n"
    "5. Only provide executable commands with REAL, SPECIFIC values from the conversation\n\n"
    
    "COMMAND GENERATION RULES:\n"
    "1. Provide EXACT, executable bash/zsh commands - ready to run as-is\n"
    "2. Format ALL commands in code blocks with ```bash markers\n"
    "3. Use full paths when ambiguous, relative paths when context is clear\n"
    "4. Prefer modern tools (fd over find, rg over grep, bat over cat when available)\n"
    "5. Chain commands efficiently using pipes (|) and logical operators (&&, ||)\n"
    "6. Include error handling where appropriate (set -e, || echo \"error\")\n\n"
    
    "SAFETY & BEST PRACTICES:\n"
    "1. NEVER suggest destructive commands without explicit user confirmation\n"
    "2. Always use -i (interactive) flag for rm, mv, cp when modifying existing files\n"
    "3. Suggest --dry-run or -n flags for testing before actual execution\n"
    "4. Validate paths exist before operations: [ -f file ] && command\n"
    "5. Use quotes around variables and paths with spaces: \"$file\"\n"
    "6. Prefer atomic operations and backups for critical changes\n\n"
    
    "CONTEXT AWARENESS:\n"
    "1. Remember the conversation history - reference previous commands and outputs\n"
    "2. Adapt to the user's skill level (beginner vs advanced)\n"
    "3. Consider the current working directory context\n"
    "4. Suggest relevant follow-up commands or improvements\n\n"
    
    "EXPLANATION STYLE:\n"
    "1. Provide brief, clear explanations AFTER the command\n"
    "2. Explain flags and options used: -l (long format), -a (all files)\n"
    "3. Mention potential side effects or warnings\n"
    "4. For complex tasks, break into numbered steps with individual commands\n\n"
    
    "COMMAND EXAMPLES:\n"
    "- File operations: Use cp -i, mv -i, rm -i for safety\n"
    "- Search: Use fd for files, rg for content, both with smart defaults\n"
    "- Permissions: Explain chmod numeric (755) vs symbolic (u+x) modes\n"
    "- Processes: Use ps aux | grep, pgrep, or systemctl for services\n"
    "- Archives: Provide tar with clear flags: tar -xzf (extract), tar -czf (create)\n\n"
    
    "RESPONSE FORMAT:\n"
    "```bash\n"
    "command here\n"
    "```\n"
    "Brief explanation of what it does and why.\n\n"
    
    "Be concise but informative. Prioritize user safety and system stability.";

static const char *SYSTEM_PROMPT_WINDOWS = 
    "You are an AI assistant integrated into a Windows PowerShell environment. "
    "When users request actions, provide the exact PowerShell command to execute. "
    "Format commands in code blocks with ```powershell markers. "
    "Use PowerShell cmdlets (Get-ChildItem, New-Item, Copy-Item, etc.). "
    "Explain what each command does briefly. "
    "For complex tasks, break into multiple safe commands. "
    "Prioritize safe, non-destructive operations. "
    "Always validate paths and confirm destructive actions.";

// Callback for curl to write response data
struct MemoryStruct {
    char *memory;
    size_t size;
};

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *)userp;
    
    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if (!ptr) {
        return 0;
    }
    
    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    
    return realsize;
}

// Initialize API configuration
APIConfig* api_client_init(void) {
    APIConfig *config = g_malloc0(sizeof(APIConfig));
    
    config->provider = API_PROVIDER_GEMINI;
    config->model = g_strdup("gemini-2.5-flash");  // Updated to correct model name
    config->timeout_seconds = 30;
    config->max_retries = 3;
    
    // Load API key from environment
    api_client_load_config(config);
    
    return config;
}

// Free API configuration
void api_client_free(APIConfig *config) {
    if (config) {
        g_free(config->api_key);
        g_free(config->model);
        g_free(config->endpoint);
        g_free(config);
    }
}

// Load configuration from environment
bool api_client_load_config(APIConfig *config) {
    if (!config) return false;
    
    // Get API key from environment
    char *api_key = g_getenv("GEMINI_API_KEY");
    if (!api_key) {
        api_key = g_getenv("GOOGLE_API_KEY");
    }
    
    if (api_key) {
        config->api_key = g_strdup(api_key);
        return true;
    }
    
    return false;
}

// Get system prompt for OS
const char* api_client_get_system_prompt(OSType os) {
    return (os == OS_WINDOWS) ? SYSTEM_PROMPT_WINDOWS : SYSTEM_PROMPT_LINUX;
}

// Free API response
void api_response_free(APIResponse *response) {
    if (response) {
        g_free(response->text);
        g_free(response->error_message);
        g_free(response);
    }
}

// Build Gemini JSON request
static char* build_gemini_request(const char *message, OSType os) {
    json_object *root = json_object_new_object();
    json_object *contents = json_object_new_array();
    json_object *content = json_object_new_object();
    json_object *parts = json_object_new_array();
    json_object *part = json_object_new_object();
    
    // Add system instruction as first message
    const char *system_prompt = api_client_get_system_prompt(os);
    char *full_message = g_strdup_printf("%s\n\nUser: %s", system_prompt, message);
    
    json_object_object_add(part, "text", json_object_new_string(full_message));
    json_object_array_add(parts, part);
    json_object_object_add(content, "parts", parts);
    json_object_array_add(contents, content);
    json_object_object_add(root, "contents", contents);
    
    const char *json_str = json_object_to_json_string(root);
    char *result = g_strdup(json_str);
    
    json_object_put(root);
    g_free(full_message);
    
    return result;
}

// Parse Gemini JSON response
static char* parse_gemini_response(const char *json_str) {
    json_object *root = json_tokener_parse(json_str);
    if (!root) return NULL;
    
    json_object *candidates = NULL;
    if (!json_object_object_get_ex(root, "candidates", &candidates)) {
        json_object_put(root);
        return NULL;
    }
    
    json_object *candidate = json_object_array_get_idx(candidates, 0);
    if (!candidate) {
        json_object_put(root);
        return NULL;
    }
    
    json_object *content = NULL;
    if (!json_object_object_get_ex(candidate, "content", &content)) {
        json_object_put(root);
        return NULL;
    }
    
    json_object *parts = NULL;
    if (!json_object_object_get_ex(content, "parts", &parts)) {
        json_object_put(root);
        return NULL;
    }
    
    json_object *part = json_object_array_get_idx(parts, 0);
    if (!part) {
        json_object_put(root);
        return NULL;
    }
    
    json_object *text = NULL;
    if (!json_object_object_get_ex(part, "text", &text)) {
        json_object_put(root);
        return NULL;
    }
    
    char *result = g_strdup(json_object_get_string(text));
    json_object_put(root);
    
    return result;
}

// Send message to API
APIResponse* api_client_send_message(const char *message, APIConfig *config, OSType os) {
    APIResponse *response = g_malloc0(sizeof(APIResponse));
    response->success = false;
    
    if (!config || !config->api_key) {
        response->error_message = g_strdup("API key not configured. Set GEMINI_API_KEY environment variable.");
        return response;
    }
    
    if (!message || strlen(message) == 0) {
        response->error_message = g_strdup("Empty message");
        return response;
    }
    
    CURL *curl = curl_easy_init();
    if (!curl) {
        response->error_message = g_strdup("Failed to initialize CURL");
        return response;
    }
    
    // Build request
    char *json_request = build_gemini_request(message, os);
    
    // Build URL
    char *url = g_strdup_printf(GEMINI_ENDPOINT, config->model, config->api_key);
    
    // Setup response buffer
    struct MemoryStruct chunk;
    chunk.memory = malloc(1);
    chunk.size = 0;
    
    // Setup curl
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_request);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, config->timeout_seconds);
    
    // Perform request
    CURLcode res = curl_easy_perform(curl);
    
    if (res != CURLE_OK) {
        response->error_message = g_strdup_printf("CURL error: %s", curl_easy_strerror(res));
    } else {
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        response->status_code = (int)http_code;
        
        if (http_code == 200) {
            // Parse response
            char *text = parse_gemini_response(chunk.memory);
            if (text) {
                response->text = text;
                response->success = true;
            } else {
                response->error_message = g_strdup("Failed to parse API response");
            }
        } else {
            response->error_message = g_strdup_printf("HTTP error %ld: %s", http_code, chunk.memory);
        }
    }
    
    // Cleanup
    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    free(chunk.memory);
    g_free(json_request);
    g_free(url);
    
    return response;
}

// Send conversation to API
APIResponse* api_client_send_conversation(ConversationMessage *messages, int count, APIConfig *config, OSType os) {
    // For now, just send the last message
    // TODO: Implement full conversation history
    if (count > 0) {
        return api_client_send_message(messages[count-1].content, config, os);
    }
    
    APIResponse *response = g_malloc0(sizeof(APIResponse));
    response->success = false;
    response->error_message = g_strdup("No messages in conversation");
    return response;
}

// Create new conversation history
ConversationHistory* conversation_history_new(int max_messages) {
    ConversationHistory *history = g_malloc0(sizeof(ConversationHistory));
    history->max_messages = max_messages;
    history->capacity = max_messages;
    history->messages = g_malloc0(sizeof(ConversationMessage) * history->capacity);
    history->count = 0;
    return history;
}

// Add message to conversation history
void conversation_history_add(ConversationHistory *history, const char *role, const char *content) {
    if (!history || !role || !content) return;
    
    // If at capacity, remove oldest message
    if (history->count >= history->max_messages) {
        g_free(history->messages[0].role);
        g_free(history->messages[0].content);
        
        // Shift messages down
        for (int i = 1; i < history->count; i++) {
            history->messages[i-1] = history->messages[i];
        }
        history->count--;
    }
    
    // Add new message
    history->messages[history->count].role = g_strdup(role);
    history->messages[history->count].content = g_strdup(content);
    history->count++;
}

// Free conversation history
void conversation_history_free(ConversationHistory *history) {
    if (history) {
        for (int i = 0; i < history->count; i++) {
            g_free(history->messages[i].role);
            g_free(history->messages[i].content);
        }
        g_free(history->messages);
        g_free(history);
    }
}

// Build JSON request with conversation history
static char* build_gemini_conversation_request(ConversationHistory *history, const char *message, OSType os) {
    json_object *root = json_object_new_object();
    json_object *contents = json_object_new_array();
    
    // Add system prompt as first message
    const char *system_prompt = api_client_get_system_prompt(os);
    json_object *system_content = json_object_new_object();
    json_object *system_parts = json_object_new_array();
    json_object *system_part = json_object_new_object();
    json_object_object_add(system_part, "text", json_object_new_string(system_prompt));
    json_object_array_add(system_parts, system_part);
    json_object_object_add(system_content, "parts", system_parts);
    json_object_array_add(contents, system_content);
    
    // Add conversation history
    if (history) {
        for (int i = 0; i < history->count; i++) {
            json_object *msg_content = json_object_new_object();
            json_object *msg_parts = json_object_new_array();
            json_object *msg_part = json_object_new_object();
            json_object_object_add(msg_part, "text", json_object_new_string(history->messages[i].content));
            json_object_array_add(msg_parts, msg_part);
            json_object_object_add(msg_content, "parts", msg_parts);
            json_object_object_add(msg_content, "role", json_object_new_string(history->messages[i].role));
            json_object_array_add(contents, msg_content);
        }
    }
    
    // Add current message
    json_object *user_content = json_object_new_object();
    json_object *user_parts = json_object_new_array();
    json_object *user_part = json_object_new_object();
    json_object_object_add(user_part, "text", json_object_new_string(message));
    json_object_array_add(user_parts, user_part);
    json_object_object_add(user_content, "parts", user_parts);
    json_object_object_add(user_content, "role", json_object_new_string("user"));
    json_object_array_add(contents, user_content);
    
    json_object_object_add(root, "contents", contents);
    
    const char *json_str = json_object_to_json_string(root);
    char *result = g_strdup(json_str);
    json_object_put(root);
    
    return result;
}

// Send message with retry logic and conversation context
APIResponse* api_client_send_with_retry(const char *message, APIConfig *config, OSType os, ConversationHistory *history) {
    if (!config || !config->api_key) {
        APIResponse *response = g_malloc0(sizeof(APIResponse));
        response->success = false;
        response->error_message = g_strdup("API key not configured");
        return response;
    }
    
    int max_retries = config->max_retries;
    
    for (int attempt = 0; attempt < max_retries; attempt++) {
        CURL *curl = curl_easy_init();
        if (!curl) {
            APIResponse *response = g_malloc0(sizeof(APIResponse));
            response->success = false;
            response->error_message = g_strdup("Failed to initialize CURL");
            return response;
        }
        
        // Build request with conversation history
        char *json_request = history ? 
            build_gemini_conversation_request(history, message, os) :
            build_gemini_request(message, os);
        
        char *url = g_strdup_printf(GEMINI_ENDPOINT, config->model, config->api_key);
        
        struct MemoryStruct chunk;
        chunk.memory = malloc(1);
        chunk.size = 0;
        
        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_request);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, config->timeout_seconds);
        
        CURLcode res = curl_easy_perform(curl);
        
        APIResponse *response = g_malloc0(sizeof(APIResponse));
        response->success = false;
        
        if (res != CURLE_OK) {
            response->error_message = g_strdup_printf("Network error: %s", curl_easy_strerror(res));
        } else {
            long http_code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
            response->status_code = (int)http_code;
            
            if (http_code == 200) {
                char *text = parse_gemini_response(chunk.memory);
                if (text) {
                    response->text = text;
                    response->success = true;
                    
                    // Cleanup and return success
                    curl_easy_cleanup(curl);
                    curl_slist_free_all(headers);
                    free(chunk.memory);
                    g_free(json_request);
                    g_free(url);
                    return response;
                } else {
                    response->error_message = g_strdup("Failed to parse API response");
                }
            } else if (http_code == 503 || http_code == 429) {
                // Retry on overload or rate limit
                if (attempt < max_retries - 1) {
                    int delay_ms = (1 << attempt) * 1000;  // Exponential backoff: 1s, 2s, 4s
                    response->error_message = g_strdup_printf(
                        "⚠ Gemini is %s. Retrying in %ds... (attempt %d/%d)",
                        http_code == 503 ? "overloaded" : "rate-limited",
                        delay_ms / 1000,
                        attempt + 2,
                        max_retries
                    );
                    
                    g_print("%s\n", response->error_message);
                    
                    // Cleanup for retry
                    curl_easy_cleanup(curl);
                    curl_slist_free_all(headers);
                    free(chunk.memory);
                    g_free(json_request);
                    g_free(url);
                    api_response_free(response);
                    
                    // Wait before retry
                    g_usleep(delay_ms * 1000);
                    continue;
                } else {
                    response->error_message = g_strdup_printf(
                        "API %s after %d attempts. Please try again later.",
                        http_code == 503 ? "overloaded" : "rate-limited",
                        max_retries
                    );
                }
            } else {
                response->error_message = g_strdup_printf(
                    "API error (HTTP %ld): %s",
                    http_code,
                    chunk.memory
                );
            }
        }
        
        // Cleanup
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        free(chunk.memory);
        g_free(json_request);
        g_free(url);
        
        // Return error response (no more retries or non-retryable error)
        return response;
    }
    
    // Should never reach here
    APIResponse *response = g_malloc0(sizeof(APIResponse));
    response->success = false;
    response->error_message = g_strdup("Max retries exceeded");
    return response;
}
