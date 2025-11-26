#include <stdio.h>
#include <stdlib.h>
#include "src/api_client.h"
#include "src/platform.h"

int main() {
    // Initialize platform
    PlatformInfo *platform = platform_init();
    printf("Platform: %s\n", platform_os_name(platform->os));
    
    // Initialize API
    APIConfig *config = api_client_init();
    
    if (config->api_key) {
        printf("API Key: %s...\n", g_strndup(config->api_key, 10));
        
        // Test API call
        printf("\nSending test message to API...\n");
        APIResponse *response = api_client_send_message("Say hello in one word", config, platform->os);
        
        printf("Success: %d\n", response->success);
        if (response->success) {
            printf("Response: %s\n", response->text);
        } else {
            printf("Error: %s\n", response->error_message);
        }
        
        api_response_free(response);
    } else {
        printf("No API key found!\n");
    }
    
    api_client_free(config);
    platform_free(platform);
    
    return 0;
}
