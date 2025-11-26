#include "terminal.h"
#include <string.h>
#include <stdlib.h>

// Terminal colors (Solarized Dark theme)
static const GdkRGBA TERMINAL_BG = {0.0, 0.17, 0.21, 1.0};      // #002b36
static const GdkRGBA TERMINAL_FG = {0.51, 0.58, 0.59, 1.0};     // #839496

#if HAS_VTE
// Linux: VTE Terminal implementation

// Initialize terminal widget with VTE
TerminalWidget* terminal_widget_new(void) {
    TerminalWidget *term = g_malloc0(sizeof(TerminalWidget));
    
    // Create VTE terminal
    term->terminal = vte_terminal_new();
    VteTerminal *vte = VTE_TERMINAL(term->terminal);
    
    // Configure terminal appearance
    vte_terminal_set_colors(vte, &TERMINAL_FG, &TERMINAL_BG, NULL, 0);
    vte_terminal_set_scrollback_lines(vte, 1000);
    vte_terminal_set_scroll_on_output(vte, TRUE);
    vte_terminal_set_scroll_on_keystroke(vte, TRUE);
    vte_terminal_set_mouse_autohide(vte, TRUE);
    vte_terminal_set_allow_hyperlink(vte, TRUE);
    
    // Set font
    PangoFontDescription *font = pango_font_description_from_string("Monospace 10");
    vte_terminal_set_font(vte, font);
    pango_font_description_free(font);
    
    // Create scrollbar
    GtkAdjustment *adj = gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(vte));
    term->scrollbar = gtk_scrollbar_new(GTK_ORIENTATION_VERTICAL, adj);
    
    // Create container
    term->container = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_append(GTK_BOX(term->container), term->terminal);
    gtk_box_append(GTK_BOX(term->container), term->scrollbar);
    
    // Set expand properties
    gtk_widget_set_hexpand(term->terminal, TRUE);
    gtk_widget_set_vexpand(term->terminal, TRUE);
    
    // Spawn shell
    char **argv = g_new0(char*, 2);
    argv[0] = g_strdup(g_getenv("SHELL") ? g_getenv("SHELL") : "/bin/bash");
    argv[1] = NULL;
    
    char **envp = g_get_environ();
    
    vte_terminal_spawn_async(
        vte,
        VTE_PTY_DEFAULT,
        NULL,  // working directory
        argv,
        envp,
        G_SPAWN_DEFAULT,
        NULL, NULL, NULL,
        -1,
        NULL,
        NULL,
        NULL
    );
    
    g_strfreev(argv);
    g_strfreev(envp);
    
    term->is_running = FALSE;
    
    return term;
}

// Execute command in VTE terminal
void terminal_execute_command(TerminalWidget *term, const char *command) {
    if (!term || !command) return;
    
    VteTerminal *vte = VTE_TERMINAL(term->terminal);
    
    // Send command to terminal
    char *cmd_with_newline = g_strdup_printf("%s\n", command);
    vte_terminal_feed_child(vte, cmd_with_newline, -1);
    g_free(cmd_with_newline);
    
    term->is_running = TRUE;
}

// Clear VTE terminal
void terminal_clear(TerminalWidget *term) {
    if (!term) return;
    
    VteTerminal *vte = VTE_TERMINAL(term->terminal);
    vte_terminal_reset(vte, TRUE, TRUE);
}

// Copy from VTE terminal
void terminal_copy_selection(TerminalWidget *term) {
    if (!term) return;
    
    VteTerminal *vte = VTE_TERMINAL(term->terminal);
    vte_terminal_copy_clipboard_format(vte, VTE_FORMAT_TEXT);
}

#else
// Windows: TextView fallback implementation

// Initialize terminal widget with TextView
TerminalWidget* terminal_widget_new(void) {
    TerminalWidget *term = g_malloc0(sizeof(TerminalWidget));
    
    // Create text view
    term->buffer = gtk_text_buffer_new(NULL);
    term->text_view = gtk_text_view_new_with_buffer(term->buffer);
    
    // Configure text view
    gtk_text_view_set_editable(GTK_TEXT_VIEW(term->text_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(term->text_view), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(term->text_view), GTK_WRAP_WORD_CHAR);
    
    // Set colors
    gtk_widget_add_css_class(term->text_view, "terminal-fallback");
    
    // Create scrolled window
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), term->text_view);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    
    term->container = scrolled;
    
    // Set expand properties
    gtk_widget_set_hexpand(term->container, TRUE);
    gtk_widget_set_vexpand(term->container, TRUE);
    
    // Add welcome message
    gtk_text_buffer_set_text(term->buffer, 
        "Terminal Output (Windows Mode)\n"
        "Commands will execute and output will appear here.\n\n", -1);
    
    term->is_running = FALSE;
    
    return term;
}

// Execute command in TextView (show command, output will be added separately)
void terminal_execute_command(TerminalWidget *term, const char *command) {
    if (!term || !command) return;
    
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(term->buffer, &end);
    
    char *cmd_line = g_strdup_printf("$ %s\n", command);
    gtk_text_buffer_insert(term->buffer, &end, cmd_line, -1);
    g_free(cmd_line);
    
    term->is_running = TRUE;
}

// Add output to TextView
void terminal_add_output(TerminalWidget *term, const char *output) {
    if (!term || !output) return;
    
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(term->buffer, &end);
    gtk_text_buffer_insert(term->buffer, &end, output, -1);
    gtk_text_buffer_insert(term->buffer, &end, "\n", -1);
}

// Clear TextView
void terminal_clear(TerminalWidget *term) {
    if (!term) return;
    
    gtk_text_buffer_set_text(term->buffer, "", -1);
}

// Copy from TextView
void terminal_copy_selection(TerminalWidget *term) {
    if (!term) return;
    
    GdkClipboard *clipboard = gtk_widget_get_clipboard(term->text_view);
    GtkTextIter start, end;
    
    if (gtk_text_buffer_get_selection_bounds(term->buffer, &start, &end)) {
        char *text = gtk_text_buffer_get_text(term->buffer, &start, &end, FALSE);
        gdk_clipboard_set_text(clipboard, text);
        g_free(text);
    }
}

#endif

// Free terminal widget (common)
void terminal_widget_free(TerminalWidget *term) {
    if (term) {
        g_free(term);
    }
}

// Get terminal container widget (common)
GtkWidget* terminal_get_widget(TerminalWidget *term) {
    return term ? term->container : NULL;
}
