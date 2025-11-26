#include "executor.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <glib.h>

// Dangerous commands that should be blocked
static const char *DANGEROUS_COMMANDS[] = {
    "rm -rf /",
    "mkfs",
    "dd if=/dev/zero",
    ":(){ :|:& };:",  // Fork bomb
    "> /dev/sda",
    "mv / /dev/null",
    NULL
};

// Check if command contains dangerous patterns
bool executor_is_safe_command(const char *command) {
    if (!command || strlen(command) == 0) return false;
    
    // Check against dangerous command list
    for (int i = 0; DANGEROUS_COMMANDS[i] != NULL; i++) {
        if (strstr(command, DANGEROUS_COMMANDS[i]) != NULL) {
            return false;
        }
    }
    
    // Additional safety checks
    if (strstr(command, "rm -rf") && strstr(command, "/")) {
        // Be extra careful with rm -rf commands
        if (strstr(command, "/*") || strstr(command, "/ ")) {
            return false;
        }
    }
    
    return true;
}

// Sanitize command (basic implementation)
char* executor_sanitize_command(const char *command) {
    if (!command) return NULL;
    
    // Remove leading/trailing whitespace
    char *sanitized = g_strstrip(g_strdup(command));
    
    return sanitized;
}

// Execute a command and capture output
CommandResult* executor_run_command(const char *command) {
    CommandResult *result = g_malloc0(sizeof(CommandResult));
    result->output = NULL;
    result->exit_code = -1;
    result->success = false;
    result->error_message = NULL;
    
    if (!command || strlen(command) == 0) {
        result->error_message = g_strdup("Empty command");
        return result;
    }
    
    // Sanitize command
    char *clean_cmd = executor_sanitize_command(command);
    
    // Safety check
    if (!executor_is_safe_command(clean_cmd)) {
        result->error_message = g_strdup("Command blocked for safety reasons");
        g_free(clean_cmd);
        return result;
    }
    
    // Execute command using popen
    FILE *fp = popen(clean_cmd, "r");
    if (!fp) {
        result->error_message = g_strdup("Failed to execute command");
        g_free(clean_cmd);
        return result;
    }
    
    // Read output
    GString *output = g_string_new("");
    char buffer[1024];
    size_t total_read = 0;
    
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        total_read += strlen(buffer);
        
        // Limit output size
        if (total_read > MAX_OUTPUT_LENGTH) {
            g_string_append(output, "\n... (output truncated)");
            break;
        }
        
        g_string_append(output, buffer);
    }
    
    // Get exit status
    int status = pclose(fp);
    
    if (WIFEXITED(status)) {
        result->exit_code = WEXITSTATUS(status);
        result->success = (result->exit_code == 0);
    } else {
        result->exit_code = -1;
        result->success = false;
    }
    
    // Set output
    if (output->len > 0) {
        result->output = g_string_free(output, FALSE);
    } else {
        g_string_free(output, TRUE);
        if (result->success) {
            result->output = g_strdup("Command executed successfully (no output)");
        } else {
            result->output = g_strdup("Command failed with no output");
        }
    }
    
    g_free(clean_cmd);
    return result;
}

// Free command result
void executor_result_free(CommandResult *result) {
    if (result) {
        g_free(result->output);
        g_free(result->error_message);
        g_free(result);
    }
}
