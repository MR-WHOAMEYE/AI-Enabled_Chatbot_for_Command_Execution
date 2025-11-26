#include "splash.h"
#include "config.h"
#include <string.h>

// Pulse the progress bar
static gboolean pulse_progress(gpointer user_data) {
    GtkWidget *spinner = GTK_WIDGET(user_data);
    gtk_spinner_start(GTK_SPINNER(spinner));
    return G_SOURCE_CONTINUE;
}

// Create and show splash screen
SplashScreen* splash_screen_new(void) {
    SplashScreen *splash = g_malloc0(sizeof(SplashScreen));
    
    // Create window
    splash->window = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(splash->window), "Loading...");
    gtk_window_set_default_size(GTK_WINDOW(splash->window), 400, 300);
    gtk_window_set_resizable(GTK_WINDOW(splash->window), FALSE);
    gtk_window_set_decorated(GTK_WINDOW(splash->window), FALSE);
    
    // Create main container
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(box, 40);
    gtk_widget_set_margin_bottom(box, 40);
    gtk_widget_set_margin_start(box, 40);
    gtk_widget_set_margin_end(box, 40);
    
    // Add app title with styling
    GtkWidget *title = gtk_label_new(NULL);
    char *markup = g_strdup_printf(
        "<span font='32' weight='bold' foreground='#00d4ff'>%s</span>",
        APP_TITLE
    );
    gtk_label_set_markup(GTK_LABEL(title), markup);
    g_free(markup);
    gtk_box_append(GTK_BOX(box), title);
    
    // Add subtitle
    GtkWidget *subtitle = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(subtitle), 
        "<span font='12' foreground='#888888'>AI-Powered Command Execution by Tharan</span>");
    gtk_box_append(GTK_BOX(box), subtitle);
    
    // Add spacer
    GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(box), spacer);
    
    // Add spinner
    splash->spinner = gtk_spinner_new();
    gtk_widget_set_size_request(splash->spinner, 48, 48);
    gtk_spinner_start(GTK_SPINNER(splash->spinner));
    gtk_box_append(GTK_BOX(box), splash->spinner);
    
    // Add loading label
    splash->label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(splash->label),
        "<span font='11' foreground='#666666'>Initializing...</span>");
    gtk_box_append(GTK_BOX(box), splash->label);
    
    // Add version info
    GtkWidget *version = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(version),
        "<span font='9' foreground='#555555'>v1.0.0 • Built with GTK4</span>");
    gtk_widget_set_margin_top(version, 20);
    gtk_box_append(GTK_BOX(box), version);
    
    // Set window content
    gtk_window_set_child(GTK_WINDOW(splash->window), box);
    
    // Apply CSS styling
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *css = 
        "window {"
        "  background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);"
        "  border-radius: 12px;"
        "}"
        "box {"
        "  background: transparent;"
        "}";
    gtk_css_provider_load_from_string(provider, css);
    
    GdkDisplay *display = gdk_display_get_default();
    gtk_style_context_add_provider_for_display(
        display,
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
    g_object_unref(provider);
    
    // Show window
    gtk_widget_set_visible(splash->window, TRUE);
    
    // Pulse the spinner
    splash->timeout_id = g_timeout_add(100, pulse_progress, splash->spinner);
    
    // Process events to show the window
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
    
    return splash;
}

// Update loading message
void splash_screen_set_message(SplashScreen *splash, const char *message) {
    if (!splash || !message) return;
    
    char *markup = g_strdup_printf(
        "<span font='11' foreground='#666666'>%s</span>",
        message
    );
    gtk_label_set_markup(GTK_LABEL(splash->label), markup);
    g_free(markup);
    
    // Process events to update display
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
}

// Close splash screen
void splash_screen_close(SplashScreen *splash) {
    if (!splash) return;
    
    if (splash->timeout_id > 0) {
        g_source_remove(splash->timeout_id);
        splash->timeout_id = 0;
    }
    
    gtk_spinner_stop(GTK_SPINNER(splash->spinner));
    gtk_window_close(GTK_WINDOW(splash->window));
    
    // Process events to close the window
    while (g_main_context_pending(NULL)) {
        g_main_context_iteration(NULL, FALSE);
    }
}

// Free splash screen
void splash_screen_free(SplashScreen *splash) {
    if (splash) {
        g_free(splash);
    }
}
