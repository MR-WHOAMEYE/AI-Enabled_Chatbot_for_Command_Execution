#ifndef UI_H
#define UI_H

#include <gtk/gtk.h>
#include "chatbot.h"

// Streaming state structure
typedef struct {
    char *full_text;           // Complete text to display
    size_t current_position;   // Current character position
    GtkWidget *label;          // Label widget being updated
    GtkWidget *bubble;         // Bubble container
    guint timer_id;            // GLib timeout ID
    ChatbotApp *app;           // Reference to app for callbacks
    gboolean completed;        // Whether streaming is complete
} StreamingState;

// UI initialization and setup
void ui_init(ChatbotApp *app);
void ui_build_interface(ChatbotApp *app);
void ui_load_css(GtkWidget *window);

// Message display functions
void ui_add_message_bubble(ChatbotApp *app, const char *content, MessageType type);
void ui_add_streaming_message_bubble(ChatbotApp *app, const char *content, MessageType type);
void ui_scroll_to_bottom(ChatbotApp *app);
void ui_set_input_enabled(ChatbotApp *app, gboolean enabled);

// Streaming functions
void ui_start_streaming(ChatbotApp *app, const char *text, MessageType type);
void ui_stop_streaming(ChatbotApp *app);

// Event handlers
void on_send_clicked(GtkButton *button, gpointer user_data);
void on_input_activate(GtkEntry *entry, gpointer user_data);
void on_window_destroy(GtkWidget *widget, gpointer user_data);

#endif // UI_H
