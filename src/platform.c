#include "platform.h"
#include <stdlib.h>
#include <string.h>
#include <glib.h>

#ifdef _WIN32
#include <windows.h>
#define IS_WINDOWS 1
#else
#include <unistd.h>
#define IS_WINDOWS 0
#endif

static PlatformInfo *g_platform_info = NULL;

// Detect operating system
OSType platform_get_os(void) {
#ifdef _WIN32
    return OS_WINDOWS;
#elif defined(__linux__)
    return OS_LINUX;
#else
    return OS_UNKNOWN;
#endif
}

// Detect default shell
ShellType platform_get_shell(void) {
    OSType os = platform_get_os();
    
    if (os == OS_WINDOWS) {
        // Check for PowerShell
        char *ps_path = g_find_program_in_path("pwsh");
        if (!ps_path) {
            ps_path = g_find_program_in_path("powershell");
        }
        
        if (ps_path) {
            g_free(ps_path);
            return SHELL_POWERSHELL;
        }
        return SHELL_CMD;
    } else if (os == OS_LINUX) {
        // Check SHELL environment variable
        char *shell_env = g_getenv("SHELL");
        if (shell_env) {
            if (g_str_has_suffix(shell_env, "zsh")) {
                return SHELL_ZSH;
            } else if (g_str_has_suffix(shell_env, "bash")) {
                return SHELL_BASH;
            }
        }
        
        // Default to bash on Linux
        return SHELL_BASH;
    }
    
    return SHELL_UNKNOWN;
}

// Get shell executable path
const char* platform_get_shell_path(void) {
    if (!g_platform_info) return NULL;
    return g_platform_info->shell_path;
}

// Get path separator
char platform_get_path_separator(void) {
    if (!g_platform_info) {
        return platform_get_os() == OS_WINDOWS ? '\\' : '/';
    }
    return g_platform_info->path_separator;
}

// Get line ending
const char* platform_get_line_ending(void) {
    if (!g_platform_info) {
        return platform_get_os() == OS_WINDOWS ? "\r\n" : "\n";
    }
    return g_platform_info->line_ending;
}

// Initialize platform information
PlatformInfo* platform_init(void) {
    if (g_platform_info) {
        return g_platform_info;
    }
    
    g_platform_info = g_malloc0(sizeof(PlatformInfo));
    
    // Detect OS
    g_platform_info->os = platform_get_os();
    
    // Detect shell
    g_platform_info->shell = platform_get_shell();
    
    // Set shell path
    if (g_platform_info->shell == SHELL_POWERSHELL) {
        char *ps_path = g_find_program_in_path("pwsh");
        if (!ps_path) {
            ps_path = g_find_program_in_path("powershell");
        }
        g_platform_info->shell_path = ps_path ? ps_path : g_strdup("powershell");
    } else if (g_platform_info->shell == SHELL_BASH) {
        g_platform_info->shell_path = g_strdup("/bin/bash");
    } else if (g_platform_info->shell == SHELL_ZSH) {
        g_platform_info->shell_path = g_strdup("/bin/zsh");
    } else if (g_platform_info->shell == SHELL_CMD) {
        g_platform_info->shell_path = g_strdup("cmd.exe");
    } else {
        g_platform_info->shell_path = g_strdup("/bin/sh");
    }
    
    // Set path separator
    g_platform_info->path_separator = (g_platform_info->os == OS_WINDOWS) ? '\\' : '/';
    
    // Set line ending
    g_platform_info->line_ending = (g_platform_info->os == OS_WINDOWS) ? "\r\n" : "\n";
    
    return g_platform_info;
}

// Free platform information
void platform_free(PlatformInfo *info) {
    if (info) {
        g_free(info->shell_path);
        g_free(info);
    }
    
    if (g_platform_info == info) {
        g_platform_info = NULL;
    }
}

// Get environment variable
char* platform_get_env(const char *name) {
    return g_strdup(g_getenv(name));
}

// Set environment variable
bool platform_set_env(const char *name, const char *value) {
    return g_setenv(name, value, TRUE);
}

// Normalize path for current platform
char* platform_normalize_path(const char *path) {
    if (!path) return NULL;
    
    char sep = platform_get_path_separator();
    char *normalized = g_strdup(path);
    
    // Replace separators
    for (char *p = normalized; *p; p++) {
        if (*p == '/' || *p == '\\') {
            *p = sep;
        }
    }
    
    return normalized;
}

// Join path components
char* platform_join_path(const char *base, const char *component) {
    if (!base || !component) return NULL;
    
    char sep = platform_get_path_separator();
    
    // Remove trailing separator from base
    char *base_copy = g_strdup(base);
    size_t len = strlen(base_copy);
    if (len > 0 && (base_copy[len-1] == '/' || base_copy[len-1] == '\\')) {
        base_copy[len-1] = '\0';
    }
    
    // Remove leading separator from component
    const char *comp = component;
    while (*comp == '/' || *comp == '\\') comp++;
    
    char *result = g_strdup_printf("%s%c%s", base_copy, sep, comp);
    g_free(base_copy);
    
    return result;
}

// Get OS name string
const char* platform_os_name(OSType os) {
    switch (os) {
        case OS_LINUX: return "Linux";
        case OS_WINDOWS: return "Windows";
        default: return "Unknown";
    }
}

// Get shell name string
const char* platform_shell_name(ShellType shell) {
    switch (shell) {
        case SHELL_BASH: return "Bash";
        case SHELL_ZSH: return "Zsh";
        case SHELL_POWERSHELL: return "PowerShell";
        case SHELL_CMD: return "CMD";
        default: return "Unknown";
    }
}
