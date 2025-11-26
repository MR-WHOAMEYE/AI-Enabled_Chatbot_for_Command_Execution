#include <gtk/gtk.h>
#include "chatbot.h"
#include "ui.h"
#include "splash.h"
#include <unistd.h>

// Custom log handler to filter out specific GTK warnings
static void custom_log_handler(const gchar *log_domain,
                               GLogLevelFlags log_level,
                               const gchar *message,
                               gpointer user_data) {
    (void)user_data;  // Unused parameter
    
    // Filter out the popover menu warning
    if (message && strstr(message, "Broken accounting of active state")) {
        return;  // Suppress this specific warning
    }
    
    // Let all other messages through to the default handler
    g_log_default_handler(log_domain, log_level, message, NULL);
}


static void on_activate(GtkApplication *app, gpointer user_data) {
    (void)app;  // Unused parameter
    ChatbotApp *chatbot = (ChatbotApp*)user_data;
    
    // Show splash screen
    SplashScreen *splash = splash_screen_new();
    
    // Simulate loading steps with messages
    usleep(300000); // 300ms
    splash_screen_set_message(splash, "Loading configuration...");
    
    usleep(200000); // 200ms
    splash_screen_set_message(splash, "Initializing AI engine...");
    
    // Initialize chatbot
    chatbot_init(chatbot);
    
    usleep(200000); // 200ms
    splash_screen_set_message(splash, "Setting up terminal...");
    
    usleep(200000); // 200ms
    splash_screen_set_message(splash, "Preparing interface...");
    
    // Initialize UI
    ui_init(chatbot);
    
    usleep(100000); // 100ms
    splash_screen_set_message(splash, "Ready!");
    
    usleep(200000); // 200ms
    
    // Close splash screen
    splash_screen_close(splash);
    splash_screen_free(splash);
}

int main(int argc, char *argv[]) {
    // Install custom log handler to filter specific GTK warnings
    g_log_set_handler("Gtk", G_LOG_LEVEL_WARNING, custom_log_handler, NULL);
    
    ChatbotApp app = {0};
    
    GtkApplication *gtk_app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(on_activate), &app);
    
    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    
    g_object_unref(gtk_app);
    
    return status;
}
