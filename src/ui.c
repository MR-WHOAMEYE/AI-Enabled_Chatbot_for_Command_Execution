#include "ui.h"
#include "chatbot.h"
#include "executor.h"
#include "command_parser.h"
#include "platform.h"
#include "terminal.h"
#include <string.h>

// Global reference for API access
ChatbotApp *g_current_app = NULL;

// Load CSS styling
void ui_load_css(GtkWidget *window) {
    (void)window;  // Unused parameter
    
    GtkCssProvider *provider = gtk_css_provider_new();
    GdkDisplay *display = gdk_display_get_default();
    
    // Load CSS file (GTK4 API)
    gtk_css_provider_load_from_path(provider, CSS_FILE);
    
    gtk_style_context_add_provider_for_display(
        display,
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
    
    g_object_unref(provider);
}

// Scroll to bottom of chat
void ui_scroll_to_bottom(ChatbotApp *app) {
    GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(
        GTK_SCROLLED_WINDOW(app->scroll_window)
    );
    
    gtk_adjustment_set_value(adj, gtk_adjustment_get_upper(adj));
}

// Callback wrapper for scroll
static gboolean ui_scroll_callback(gpointer user_data) {
    ChatbotApp *app = (ChatbotApp*)user_data;
    ui_scroll_to_bottom(app);
    return G_SOURCE_REMOVE;
}

// Enable/disable input
void ui_set_input_enabled(ChatbotApp *app, gboolean enabled) {
    gtk_widget_set_sensitive(app->input_entry, enabled);
    gtk_widget_set_sensitive(app->send_button, enabled);
    app->waiting_for_response = !enabled;
}

// Add a message bubble to the chat
void ui_add_message_bubble(ChatbotApp *app, const char *content, MessageType type) {
    // Create a box for the message
    GtkWidget *message_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_margin_top(message_row, 8);
    gtk_widget_set_margin_bottom(message_row, 8);
    gtk_widget_set_margin_start(message_row, 12);
    gtk_widget_set_margin_end(message_row, 12);
    
    // Create message label
    GtkWidget *message_label = gtk_label_new(content);
    gtk_label_set_wrap(GTK_LABEL(message_label), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(message_label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(message_label), 60);
    gtk_label_set_xalign(GTK_LABEL(message_label), 0.0);
    gtk_label_set_selectable(GTK_LABEL(message_label), TRUE);
    
    // Create message bubble container
    GtkWidget *bubble = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_top(bubble, 8);
    gtk_widget_set_margin_bottom(bubble, 8);
    gtk_widget_set_margin_start(bubble, 12);
    gtk_widget_set_margin_end(bubble, 12);
    gtk_box_append(GTK_BOX(bubble), message_label);
    
    // Set CSS class based on message type
    const char *css_class = NULL;
    switch (type) {
        case MSG_USER:
            css_class = "user-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_END);
            break;
        case MSG_AI:
            css_class = "ai-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_START);
            break;
        case MSG_COMMAND_OUTPUT:
            css_class = "command-output";
            gtk_widget_set_halign(bubble, GTK_ALIGN_FILL);
            break;
        case MSG_ERROR:
            css_class = "error-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_CENTER);
            break;
        case MSG_SYSTEM:
            css_class = "system-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_CENTER);
            break;
    }
    
    if (css_class) {
        gtk_widget_add_css_class(bubble, css_class);
    }
    
    // Add bubble to message row
    gtk_box_append(GTK_BOX(message_row), bubble);
    
    // Add to chat box
    gtk_box_append(GTK_BOX(app->chat_box), message_row);
    
    // Scroll to bottom after a short delay to ensure rendering is complete
    g_timeout_add(100, ui_scroll_callback, app);
}

// Streaming timeout callback - adds one character at a time
static gboolean streaming_timeout_callback(gpointer user_data) {
    StreamingState *state = (StreamingState*)user_data;
    
    if (!state || !state->full_text || !state->label) {
        return G_SOURCE_REMOVE;
    }
    
    // Check if we've reached the end
    if (state->current_position >= strlen(state->full_text)) {
        state->completed = TRUE;
        
        // Remove streaming class to hide cursor
        if (state->bubble) {
            gtk_widget_remove_css_class(state->bubble, "streaming");
        }
        
        // Re-enable input when streaming completes
        if (state->app) {
            ui_set_input_enabled(state->app, TRUE);
            gtk_widget_grab_focus(state->app->input_entry);
        }
        
        return G_SOURCE_REMOVE;
    }
    
    // Get next character (handle UTF-8 properly)
    const char *text = state->full_text;
    size_t pos = state->current_position;
    
    // Find next UTF-8 character boundary
    size_t next_pos = pos + 1;
    while (next_pos < strlen(text) && (text[next_pos] & 0xC0) == 0x80) {
        next_pos++;
    }
    
    // Extract substring up to current position
    char *current_text = g_strndup(text, next_pos);
    gtk_label_set_text(GTK_LABEL(state->label), current_text);
    g_free(current_text);
    
    state->current_position = next_pos;
    
    // Scroll to bottom
    if (state->app) {
        ui_scroll_to_bottom(state->app);
    }
    
    return G_SOURCE_CONTINUE;
}

// Stop streaming and cleanup
void ui_stop_streaming(ChatbotApp *app) {
    if (!app || !app->streaming_state) return;
    
    StreamingState *state = (StreamingState*)app->streaming_state;
    
    // Remove timeout if still active
    if (state->timer_id > 0) {
        g_source_remove(state->timer_id);
        state->timer_id = 0;
    }
    
    // Free resources
    g_free(state->full_text);
    g_free(state);
    app->streaming_state = NULL;
}

// Start streaming a message
void ui_start_streaming(ChatbotApp *app, const char *text, MessageType type) {
    if (!app || !text) return;
    
    // Stop any existing streaming
    ui_stop_streaming(app);
    
    // Create message bubble with empty text
    GtkWidget *message_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_margin_top(message_row, 8);
    gtk_widget_set_margin_bottom(message_row, 8);
    gtk_widget_set_margin_start(message_row, 12);
    gtk_widget_set_margin_end(message_row, 12);
    
    // Create message label (initially empty)
    GtkWidget *message_label = gtk_label_new("");
    gtk_label_set_wrap(GTK_LABEL(message_label), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(message_label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(message_label), 60);
    gtk_label_set_xalign(GTK_LABEL(message_label), 0.0);
    gtk_label_set_selectable(GTK_LABEL(message_label), TRUE);
    
    // Create message bubble container
    GtkWidget *bubble = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_top(bubble, 8);
    gtk_widget_set_margin_bottom(bubble, 8);
    gtk_widget_set_margin_start(bubble, 12);
    gtk_widget_set_margin_end(bubble, 12);
    gtk_box_append(GTK_BOX(bubble), message_label);
    
    // Set CSS class based on message type
    const char *css_class = NULL;
    switch (type) {
        case MSG_USER:
            css_class = "user-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_END);
            break;
        case MSG_AI:
            css_class = "ai-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_START);
            break;
        case MSG_COMMAND_OUTPUT:
            css_class = "command-output";
            gtk_widget_set_halign(bubble, GTK_ALIGN_FILL);
            break;
        case MSG_ERROR:
            css_class = "error-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_CENTER);
            break;
        case MSG_SYSTEM:
            css_class = "system-message";
            gtk_widget_set_halign(bubble, GTK_ALIGN_CENTER);
            break;
    }
    
    if (css_class) {
        gtk_widget_add_css_class(bubble, css_class);
    }
    
    // Add streaming indicator class
    gtk_widget_add_css_class(bubble, "streaming");
    
    // Add bubble to message row
    gtk_box_append(GTK_BOX(message_row), bubble);
    
    // Add to chat box
    gtk_box_append(GTK_BOX(app->chat_box), message_row);
    
    // Create streaming state
    StreamingState *state = g_malloc0(sizeof(StreamingState));
    state->full_text = g_strdup(text);
    state->current_position = 0;
    state->label = message_label;
    state->bubble = bubble;
    state->app = app;
    state->completed = FALSE;
    
    // Start streaming timer
    state->timer_id = g_timeout_add(STREAMING_CHAR_DELAY_MS, streaming_timeout_callback, state);
    
    app->streaming_state = state;
    
    // Scroll to bottom
    g_timeout_add(100, ui_scroll_callback, app);
}

// Add a streaming message bubble (wrapper for backward compatibility)
void ui_add_streaming_message_bubble(ChatbotApp *app, const char *content, MessageType type) {
    #if STREAMING_ENABLED
    ui_start_streaming(app, content, type);
    #else
    ui_add_message_bubble(app, content, type);
    #endif
}

// Process user input
static void process_user_input(ChatbotApp *app, const char *input) {
    if (!input || strlen(input) == 0) return;
    
    // Disable input while processing
    ui_set_input_enabled(app, FALSE);
    
    // Add user message
    chatbot_add_message(app, input, MSG_USER);
    ui_add_message_bubble(app, input, MSG_USER);
    
    // Check if it's a command
    if (chatbot_is_command(input)) {
        char *command = chatbot_extract_command(input);
        
        if (command) {
            // Add system message
            char *msg = g_strdup_printf("Executing: %s", command);
            ui_add_message_bubble(app, msg, MSG_SYSTEM);
            g_free(msg);
            
            // Execute command
            CommandResult *result = executor_run_command(command);
            
            if (result->error_message) {
                // Show error
                char *error_msg = g_strdup_printf("Error: %s", result->error_message);
                chatbot_add_message(app, error_msg, MSG_ERROR);
                ui_add_message_bubble(app, error_msg, MSG_ERROR);
                g_free(error_msg);
            } else if (result->output) {
                // Show output
                chatbot_add_message(app, result->output, MSG_COMMAND_OUTPUT);
                ui_add_message_bubble(app, result->output, MSG_COMMAND_OUTPUT);
                
                // Add status message
                if (result->success) {
                    ui_add_message_bubble(app, "✓ Command completed successfully", MSG_SYSTEM);
                } else {
                    char *status = g_strdup_printf("⚠ Command exited with code %d", result->exit_code);
                    ui_add_message_bubble(app, status, MSG_ERROR);
                    g_free(status);
                }
            }
            
            executor_result_free(result);
            g_free(command);
        }
    } else {
        // Generate AI response
        char *response = chatbot_generate_response(input);
        chatbot_add_message(app, response, MSG_AI);
        
        // Use streaming display for AI responses
        ui_add_streaming_message_bubble(app, response, MSG_AI);
        
        // Check if AI response contains a command to execute
        extern ChatbotApp *g_current_app;
        if (g_current_app && g_current_app->platform_info) {
            PlatformInfo *platform = (PlatformInfo*)g_current_app->platform_info;
            ParsedCommand *cmd = command_parser_extract(response, platform->os);
            
            if (cmd && cmd->is_valid) {
                // Show what command was found
                char *cmd_msg = g_strdup_printf("📋 Found command: %s (Risk: %s)", 
                                               cmd->command, 
                                               command_parser_risk_name(cmd->risk));
                ui_add_message_bubble(app, cmd_msg, MSG_SYSTEM);
                g_free(cmd_msg);
                
                // Execute based on risk level
                if (cmd->risk == RISK_SAFE || cmd->risk == RISK_CAUTION) {
                    // Auto-execute safe and caution commands
                    const char *risk_emoji = (cmd->risk == RISK_SAFE) ? "✓" : "⚠";
                    char *exec_msg = g_strdup_printf("%s Auto-executing: %s", risk_emoji, cmd->command);
                    ui_add_message_bubble(app, exec_msg, MSG_SYSTEM);
                    g_free(exec_msg);
                    
                    #if HAS_VTE
                    // Linux: Execute in VTE terminal (real shell)
                    if (app->terminal) {
                        TerminalWidget *term = (TerminalWidget*)app->terminal;
                        terminal_execute_command(term, cmd->command);
                        ui_add_message_bubble(app, "✓ Command sent to terminal", MSG_SYSTEM);
                    }
                    #else
                    // Windows: Use executor and show output in TextView
                    CommandResult *result = executor_run_command(cmd->command);
                    
                    if (result->error_message) {
                        char *error_msg = g_strdup_printf("Error: %s", result->error_message);
                        ui_add_message_bubble(app, error_msg, MSG_ERROR);
                        g_free(error_msg);
                    } else if (result->output) {
                        // Add output to terminal TextView
                        if (app->terminal) {
                            TerminalWidget *term = (TerminalWidget*)app->terminal;
                            terminal_add_output(term, result->output);
                        }
                        
                        ui_add_message_bubble(app, result->output, MSG_COMMAND_OUTPUT);
                        
                        if (result->success) {
                            ui_add_message_bubble(app, "✓ Command completed successfully", MSG_SYSTEM);
                        } else {
                            char *status = g_strdup_printf("⚠ Command exited with code %d", result->exit_code);
                            ui_add_message_bubble(app, status, MSG_ERROR);
                            g_free(status);
                        }
                    }
                    
                    executor_result_free(result);
                    #endif
                } else if (cmd->risk == RISK_DANGEROUS || cmd->risk == RISK_BLOCKED) {
                    // Ask for confirmation on dangerous commands
                    char *confirm_msg = g_strdup_printf("🛑 DANGEROUS command detected: %s\n\nThis command could harm your system. Do you want to run it?\nType 'run: %s' to execute.", cmd->command, cmd->command);
                    ui_add_message_bubble(app, confirm_msg, MSG_ERROR);
                    g_free(confirm_msg);
                }
                
                command_parser_free(cmd);
            }
        }
        
        g_free(response);
        
        // Re-enable input after AI response
        #if STREAMING_ENABLED
        // Note: Input will be re-enabled when streaming completes
        // (handled by streaming_timeout_callback)
        return;
        #else
        // Streaming disabled - re-enable input immediately
        ui_set_input_enabled(app, TRUE);
        gtk_widget_grab_focus(app->input_entry);
        return;
        #endif
    }
    
    // Re-enable input (for command execution path)
    ui_set_input_enabled(app, TRUE);
    gtk_widget_grab_focus(app->input_entry);
}

// Send button clicked
void on_send_clicked(GtkButton *button, gpointer user_data) {
    (void)button;  // Unused parameter
    ChatbotApp *app = (ChatbotApp*)user_data;
    
    GtkEntryBuffer *buffer = gtk_entry_get_buffer(GTK_ENTRY(app->input_entry));
    const char *text = gtk_entry_buffer_get_text(buffer);
    
    if (text && strlen(text) > 0) {
        char *input = g_strdup(text);
        gtk_entry_buffer_set_text(buffer, "", 0);
        process_user_input(app, input);
        g_free(input);
    }
}

// Input entry activated (Enter pressed)
void on_input_activate(GtkEntry *entry, gpointer user_data) {
    (void)entry;  // Unused parameter
    ChatbotApp *app = (ChatbotApp*)user_data;
    on_send_clicked(NULL, app);
}

// Window destroy
void on_window_destroy(GtkWidget *widget, gpointer user_data) {
    (void)widget;  // Unused parameter
    ChatbotApp *app = (ChatbotApp*)user_data;
    chatbot_cleanup(app);
}

// Build the user interface
void ui_build_interface(ChatbotApp *app) {
    // Main vertical box
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(app->window), main_box);
    
    // Header bar
    GtkWidget *header = gtk_header_bar_new();
    gtk_header_bar_set_show_title_buttons(GTK_HEADER_BAR(header), TRUE);
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(header), 
        gtk_label_new(APP_TITLE));
    gtk_window_set_titlebar(GTK_WINDOW(app->window), header);
    
    // Create terminal widget
    TerminalWidget *term_widget = terminal_widget_new();
    app->terminal = term_widget;
    
    // Chat area (scrolled window)
    app->scroll_window = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->scroll_window),
                                   GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(app->scroll_window, TRUE);
    gtk_widget_add_css_class(app->scroll_window, "chat-area");
    
    // Chat box (vertical box for messages)
    app->chat_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_top(app->chat_box, 12);
    gtk_widget_set_margin_bottom(app->chat_box, 12);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(app->scroll_window), app->chat_box);
    
    // Create split pane (horizontal)
    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_paned_set_start_child(GTK_PANED(paned), app->scroll_window);
    gtk_paned_set_end_child(GTK_PANED(paned), terminal_get_widget(term_widget));
    gtk_paned_set_position(GTK_PANED(paned), 800);  // 60/40 split at 1280px width
    gtk_paned_set_resize_start_child(GTK_PANED(paned), TRUE);
    gtk_paned_set_resize_end_child(GTK_PANED(paned), TRUE);
    gtk_paned_set_shrink_start_child(GTK_PANED(paned), FALSE);
    gtk_paned_set_shrink_end_child(GTK_PANED(paned), FALSE);
    
    gtk_box_append(GTK_BOX(main_box), paned);
    
    // Input area
    GtkWidget *input_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_top(input_box, 12);
    gtk_widget_set_margin_bottom(input_box, 12);
    gtk_widget_set_margin_start(input_box, 12);
    gtk_widget_set_margin_end(input_box, 12);
    gtk_widget_add_css_class(input_box, "input-area");
    
    // Input entry
    app->input_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->input_entry), 
        "Type a message or 'run: command' to execute...");
    gtk_widget_set_hexpand(app->input_entry, TRUE);
    gtk_widget_add_css_class(app->input_entry, "message-input");
    g_signal_connect(app->input_entry, "activate", 
                     G_CALLBACK(on_input_activate), app);
    
    // Send button
    app->send_button = gtk_button_new_with_label("Send");
    gtk_widget_add_css_class(app->send_button, "send-button");
    g_signal_connect(app->send_button, "clicked", 
                     G_CALLBACK(on_send_clicked), app);
    
    gtk_box_append(GTK_BOX(input_box), app->input_entry);
    gtk_box_append(GTK_BOX(input_box), app->send_button);
    
    gtk_box_append(GTK_BOX(main_box), input_box);
    
    // Add welcome message
    ui_add_message_bubble(app, 
        "👋 Welcome to AI Command Assistant!\n\n"
        "I can help you execute commands and answer questions.\n"
        "Try typing 'help' to see what I can do, or use 'run: <command>' to execute a shell command.",
        MSG_AI);
}

// Initialize UI
void ui_init(ChatbotApp *app) {
    // Set global reference for API access
    g_current_app = app;
    
    // Create main window
    app->window = gtk_application_window_new(GTK_APPLICATION(g_application_get_default()));
    gtk_window_set_title(GTK_WINDOW(app->window), APP_TITLE);
    gtk_window_set_default_size(GTK_WINDOW(app->window), APP_WIDTH, APP_HEIGHT);
    
    // Load CSS
    ui_load_css(app->window);
    
    // Build interface
    ui_build_interface(app);
    
    // Connect destroy signal
    g_signal_connect(app->window, "destroy", 
                     G_CALLBACK(on_window_destroy), app);
    
    // Show window
    gtk_window_present(GTK_WINDOW(app->window));
}
