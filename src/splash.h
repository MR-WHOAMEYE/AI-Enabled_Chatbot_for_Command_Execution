#ifndef SPLASH_H
#define SPLASH_H

#include <gtk/gtk.h>

// Splash screen widget
typedef struct {
    GtkWidget *window;
    GtkWidget *spinner;
    GtkWidget *label;
    guint timeout_id;
} SplashScreen;

// Create and show splash screen
SplashScreen* splash_screen_new(void);

// Close splash screen
void splash_screen_close(SplashScreen *splash);

// Free splash screen
void splash_screen_free(SplashScreen *splash);

#endif // SPLASH_H
