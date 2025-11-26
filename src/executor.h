#ifndef EXECUTOR_H
#define EXECUTOR_H

#include <stdbool.h>

// Command execution result
typedef struct {
    char *output;
    int exit_code;
    bool success;
    char *error_message;
} CommandResult;

// Command execution functions
CommandResult* executor_run_command(const char *command);
void executor_result_free(CommandResult *result);
bool executor_is_safe_command(const char *command);
char* executor_sanitize_command(const char *command);

#endif // EXECUTOR_H
