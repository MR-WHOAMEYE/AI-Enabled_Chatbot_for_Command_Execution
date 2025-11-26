#ifndef CHATBOT_H
#define CHATBOT_H

#include <gtk/gtk.h>
#include <time.h>
#include "config.h"

// Message types
typedef enum {
    MSG_USER,
    MSG_AI,
    MSG_SYSTEM,
    MSG_ERROR,
    MSG_COMMAND_OUTPUT
} MessageType;

// Message structure
typedef struct {
    char *content;
    MessageType type;
    time_t timestamp;
} Message;

// Main chatbot application structure
typedef struct {
    GtkWidget *window;
    GtkWidget *chat_box;
    GtkWidget *scroll_window;
    GtkWidget *input_entry;
    GtkWidget *send_button;
    
    GList *messages;
    gboolean waiting_for_response;
    
    // API and platform support
    void *api_config;      // APIConfig pointer
    void *platform_info;   // PlatformInfo pointer
    void *conversation;    // ConversationHistory pointer
    void *terminal;        // TerminalWidget pointer
    void *streaming_state; // StreamingState pointer
} ChatbotApp;

// Core chatbot functions
void chatbot_init(ChatbotApp *app);
void chatbot_cleanup(ChatbotApp *app);
void chatbot_add_message(ChatbotApp *app, const char *content, MessageType type);
char* chatbot_generate_response(const char *user_input);
gboolean chatbot_is_command(const char *input);
char* chatbot_extract_command(const char *input);

// Message management
Message* message_new(const char *content, MessageType type);
void message_free(Message *msg);

#endif // CHATBOT_H
