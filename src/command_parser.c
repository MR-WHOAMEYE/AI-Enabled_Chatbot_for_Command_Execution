#include "command_parser.h"
#include <string.h>
#include <stdlib.h>
#include <glib.h>
#include <ctype.h>

// Safe commands for Linux
static const char *LINUX_SAFE_COMMANDS[] = {
    "ls", "cat", "pwd", "echo", "grep", "find", "which", "head", "tail",
    "wc", "sort", "uniq", "diff", "file", "stat", "df", "du", "free",
    "ps", "top", "whoami", "hostname", "uname", "date", "cal", "uptime",
    NULL
};

// Caution commands for Linux
static const char *LINUX_CAUTION_COMMANDS[] = {
    "mkdir", "touch", "cp", "mv", "chmod", "chown", "ln", "tar", "gzip",
    "gunzip", "zip", "unzip", "wget", "curl", "git", "make", "npm", "pip",
    NULL
};

// Dangerous commands for Linux
static const char *LINUX_DANGEROUS_COMMANDS[] = {
    "rm", "sudo", "dd", "mkfs", "fdisk", "parted", "reboot", "shutdown",
    "halt", "poweroff", "kill", "killall", "pkill", "systemctl",
    NULL
};

// Safe commands for Windows (PowerShell cmdlets and aliases)
static const char *WINDOWS_SAFE_COMMANDS[] = {
    "Get-ChildItem", "Get-Content", "Get-Location", "Write-Output",
    "Select-String", "Get-Item", "Get-Process", "Get-Service",
    "Get-Date", "Get-Host", "Get-Command", "Get-Help",
    "dir", "type", "echo", "where", "findstr",
    NULL
};

// Caution commands for Windows
static const char *WINDOWS_CAUTION_COMMANDS[] = {
    "New-Item", "Copy-Item", "Move-Item", "Set-Content", "Add-Content",
    "Rename-Item", "Set-Location", "Invoke-WebRequest",
    "mkdir", "copy", "move", "ren", "cd", "md",
    NULL
};

// Dangerous commands for Windows
static const char *WINDOWS_DANGEROUS_COMMANDS[] = {
    "Remove-Item", "Stop-Computer", "Restart-Computer", "Stop-Process",
    "Format-Volume", "Clear-Disk", "Remove-Partition",
    "del", "rmdir", "rd", "format", "shutdown",
    NULL
};

// Check if command starts with any of the given prefixes
static bool starts_with_any(const char *command, const char **prefixes) {
    if (!command || !prefixes) return false;
    
    for (int i = 0; prefixes[i] != NULL; i++) {
        if (g_str_has_prefix(command, prefixes[i])) {
            // Check if it's a complete word (followed by space, pipe, or end)
            size_t len = strlen(prefixes[i]);
            char next = command[len];
            if (next == '\0' || next == ' ' || next == '\t' || 
                next == '|' || next == '>' || next == '<' || next == ';') {
                return true;
            }
        }
    }
    return false;
}

// Assess command risk level
RiskLevel command_parser_assess_risk(const char *command, OSType os) {
    if (!command || strlen(command) == 0) {
        return RISK_BLOCKED;
    }
    
    // Trim whitespace
    char *trimmed = g_strstrip(g_strdup(command));
    
    RiskLevel risk = RISK_CAUTION; // Default to caution
    
    if (os == OS_LINUX) {
        if (starts_with_any(trimmed, LINUX_SAFE_COMMANDS)) {
            risk = RISK_SAFE;
        } else if (starts_with_any(trimmed, LINUX_DANGEROUS_COMMANDS)) {
            risk = RISK_DANGEROUS;
        } else if (starts_with_any(trimmed, LINUX_CAUTION_COMMANDS)) {
            risk = RISK_CAUTION;
        }
        
        // Check for dangerous patterns
        if (strstr(trimmed, "rm -rf /") || strstr(trimmed, "rm -rf /*")) {
            risk = RISK_BLOCKED;
        }
    } else if (os == OS_WINDOWS) {
        if (starts_with_any(trimmed, WINDOWS_SAFE_COMMANDS)) {
            risk = RISK_SAFE;
        } else if (starts_with_any(trimmed, WINDOWS_DANGEROUS_COMMANDS)) {
            risk = RISK_DANGEROUS;
        } else if (starts_with_any(trimmed, WINDOWS_CAUTION_COMMANDS)) {
            risk = RISK_CAUTION;
        }
        
        // Check for dangerous patterns
        if (strstr(trimmed, "Remove-Item") && strstr(trimmed, "-Recurse") && 
            (strstr(trimmed, "C:\\") || strstr(trimmed, "C:/"))) {
            risk = RISK_BLOCKED;
        }
    }
    
    g_free(trimmed);
    return risk;
}

// Extract command from AI response
ParsedCommand* command_parser_extract(const char *ai_response, OSType os) {
    if (!ai_response) return NULL;
    
    ParsedCommand *result = g_malloc0(sizeof(ParsedCommand));
    result->original_text = g_strdup(ai_response);
    result->target_os = os;
    result->is_valid = false;
    
    // Look for code blocks
    const char *bash_start = strstr(ai_response, "```bash");
    const char *ps_start = strstr(ai_response, "```powershell");
    const char *code_start = NULL;
    const char *code_end_marker = "```";
    
    // Determine which code block to use based on OS
    if (os == OS_LINUX && bash_start) {
        code_start = bash_start + 7; // Skip "```bash"
    } else if (os == OS_WINDOWS && ps_start) {
        code_start = ps_start + 13; // Skip "```powershell"
    } else if (bash_start) {
        code_start = bash_start + 7;
    } else if (ps_start) {
        code_start = ps_start + 13;
    }
    
    if (code_start) {
        // Skip newline after code block marker
        while (*code_start == '\n' || *code_start == '\r') code_start++;
        
        // Find end of code block
        const char *code_end = strstr(code_start, code_end_marker);
        if (code_end) {
            // Extract command
            size_t cmd_len = code_end - code_start;
            char *cmd = g_strndup(code_start, cmd_len);
            
            // Trim whitespace
            result->command = g_strstrip(cmd);
            result->is_valid = (strlen(result->command) > 0);
            
            // Extract explanation (text before code block)
            if (bash_start) {
                size_t expl_len = bash_start - ai_response;
                result->explanation = g_strndup(ai_response, expl_len);
            } else if (ps_start) {
                size_t expl_len = ps_start - ai_response;
                result->explanation = g_strndup(ai_response, expl_len);
            }
            
            // Assess risk
            if (result->is_valid) {
                result->risk = command_parser_assess_risk(result->command, os);
            }
        }
    }
    
    return result;
}

// Free parsed command
void command_parser_free(ParsedCommand *cmd) {
    if (cmd) {
        g_free(cmd->original_text);
        g_free(cmd->command);
        g_free(cmd->explanation);
        g_free(cmd);
    }
}

// Get risk level name
const char* command_parser_risk_name(RiskLevel risk) {
    switch (risk) {
        case RISK_SAFE: return "Safe";
        case RISK_CAUTION: return "Caution";
        case RISK_DANGEROUS: return "Dangerous";
        case RISK_BLOCKED: return "Blocked";
        default: return "Unknown";
    }
}

// Get risk level color
const char* command_parser_risk_color(RiskLevel risk) {
    switch (risk) {
        case RISK_SAFE: return "#9ece6a"; // Green
        case RISK_CAUTION: return "#e0af68"; // Yellow
        case RISK_DANGEROUS: return "#f7768e"; // Red
        case RISK_BLOCKED: return "#db4b4b"; // Dark red
        default: return "#a9b1d6"; // Gray
    }
}

// Check if command is safe
bool command_parser_is_safe_command(const char *command, OSType os) {
    return command_parser_assess_risk(command, os) == RISK_SAFE;
}

// Check if command is dangerous
bool command_parser_is_dangerous_command(const char *command, OSType os) {
    RiskLevel risk = command_parser_assess_risk(command, os);
    return (risk == RISK_DANGEROUS || risk == RISK_BLOCKED);
}

// Get executable name from command
char* command_parser_get_executable(const char *command) {
    if (!command) return NULL;
    
    char *trimmed = g_strstrip(g_strdup(command));
    char *space = strchr(trimmed, ' ');
    
    if (space) {
        *space = '\0';
    }
    
    char *result = g_strdup(trimmed);
    g_free(trimmed);
    return result;
}

// Check if command contains pipe
bool command_parser_contains_pipe(const char *command) {
    return command && strchr(command, '|') != NULL;
}

// Check if command contains redirect
bool command_parser_contains_redirect(const char *command) {
    return command && (strchr(command, '>') != NULL || strchr(command, '<') != NULL);
}
