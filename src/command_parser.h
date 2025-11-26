#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdbool.h>
#include "platform.h"

// Risk levels for command execution
typedef enum {
    RISK_SAFE,       // Auto-execute (read-only operations)
    RISK_CAUTION,    // Confirm first (file modifications)
    RISK_DANGEROUS,  // Require explicit approval (destructive operations)
    RISK_BLOCKED     // Never execute (extremely dangerous)
} RiskLevel;

// Parsed command structure
typedef struct {
    char *original_text;      // Original AI response
    char *command;            // Extracted command
    char *explanation;        // AI's explanation
    RiskLevel risk;           // Assessed risk level
    OSType target_os;         // Target OS for this command
    bool is_valid;            // Whether command was successfully extracted
} ParsedCommand;

// Command parser functions
ParsedCommand* command_parser_extract(const char *ai_response, OSType os);
void command_parser_free(ParsedCommand *cmd);

// Risk assessment
RiskLevel command_parser_assess_risk(const char *command, OSType os);
const char* command_parser_risk_name(RiskLevel risk);
const char* command_parser_risk_color(RiskLevel risk);

// Command validation
bool command_parser_is_safe_command(const char *command, OSType os);
bool command_parser_is_dangerous_command(const char *command, OSType os);

// Utility functions
char* command_parser_get_executable(const char *command);
bool command_parser_contains_pipe(const char *command);
bool command_parser_contains_redirect(const char *command);

#endif // COMMAND_PARSER_H
