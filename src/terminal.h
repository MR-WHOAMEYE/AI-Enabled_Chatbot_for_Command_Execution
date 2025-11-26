#ifndef TERMINAL_H
#define TERMINAL_H

#include <gtk/gtk.h>

// VTE is only available on Linux
#ifdef __linux__
#include <vte/vte.h>
#define HAS_VTE 1
#else
#define HAS_VTE 0
#endif

// Terminal widget wrapper
typedef struct {
#if HAS_VTE
    GtkWidget *terminal;     // VteTerminal widget (Linux)
    VtePty *pty;            // Pseudo-terminal
    GPid child_pid;         // Shell process ID
#else
    GtkWidget *text_view;    // GtkTextView (Windows fallback)
    GtkTextBuffer *buffer;   // Text buffer
#endif
    GtkWidget *scrollbar;    // Scrollbar
    GtkWidget *container;    // Container box
    gboolean is_running;    // Command running state
} TerminalWidget;

// Initialize terminal widget
TerminalWidget* terminal_widget_new(void);

// Free terminal widget
void terminal_widget_free(TerminalWidget *term);

// Execute command in terminal
void terminal_execute_command(TerminalWidget *term, const char *command);

// Clear terminal
void terminal_clear(TerminalWidget *term);

// Copy selected text
void terminal_copy_selection(TerminalWidget *term);

// Add output to terminal (Windows fallback only)
#if !HAS_VTE
void terminal_add_output(TerminalWidget *term, const char *output);
#endif

// Get terminal container widget
GtkWidget* terminal_get_widget(TerminalWidget *term);

#endif // TERMINAL_H
