#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>

// Operating system types
typedef enum {
    OS_LINUX,
    OS_WINDOWS,
    OS_UNKNOWN
} OSType;

// Shell types
typedef enum {
    SHELL_BASH,
    SHELL_ZSH,
    SHELL_POWERSHELL,
    SHELL_CMD,
    SHELL_UNKNOWN
} ShellType;

// Platform information
typedef struct {
    OSType os;
    ShellType shell;
    char *shell_path;
    char path_separator;
    char *line_ending;
} PlatformInfo;

// Platform detection and initialization
PlatformInfo* platform_init(void);
void platform_free(PlatformInfo *info);

// Platform utilities
OSType platform_get_os(void);
ShellType platform_get_shell(void);
const char* platform_get_shell_path(void);
char platform_get_path_separator(void);
const char* platform_get_line_ending(void);

// Environment variables
char* platform_get_env(const char *name);
bool platform_set_env(const char *name, const char *value);

// Path utilities
char* platform_normalize_path(const char *path);
char* platform_join_path(const char *base, const char *component);

// OS-specific strings
const char* platform_os_name(OSType os);
const char* platform_shell_name(ShellType shell);

#endif // PLATFORM_H
