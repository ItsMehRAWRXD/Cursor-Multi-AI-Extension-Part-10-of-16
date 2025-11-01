#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

typedef struct Plugin {
    char name[64];
    void* handle;
    void (*init)(void);
    void (*cleanup)(void);
    int (*handle_command)(const char* cmd);
    struct Plugin* next;
} Plugin;

static Plugin* g_plugins = NULL;

int load_plugin(const char* path) {
    void* handle = dlopen(path, RTLD_LAZY);
    if (!handle) {
        printf("Failed to load plugin %s: %s\n", path, dlerror());
        return -1;
    }
    
    Plugin* plugin = malloc(sizeof(Plugin));
    plugin->handle = handle;
    plugin->next = g_plugins;
    
    // Extract plugin name from path
    const char* name = strrchr(path, '/');
    name = name ? name + 1 : path;
    strncpy(plugin->name, name, sizeof(plugin->name) - 1);
    
    // Load plugin functions
    plugin->init = dlsym(handle, "plugin_init");
    plugin->cleanup = dlsym(handle, "plugin_cleanup");
    plugin->handle_command = dlsym(handle, "plugin_handle_command");
    
    if (plugin->init) {
        plugin->init();
        printf("Loaded plugin: %s\n", plugin->name);
    }
    
    g_plugins = plugin;
    return 0;
}

void unload_plugins() {
    Plugin* current = g_plugins;
    while (current) {
        Plugin* next = current->next;
        
        if (current->cleanup) {
            current->cleanup();
        }
        
        dlclose(current->handle);
        free(current);
        current = next;
    }
    g_plugins = NULL;
}

int execute_plugin_command(const char* cmd) {
    Plugin* current = g_plugins;
    while (current) {
        if (current->handle_command && current->handle_command(cmd)) {
            return 1; // Command handled
        }
        current = current->next;
    }
    return 0; // Command not handled
}

// Built-in AI plugin interface
int ai_query(const char* service, const char* prompt) {
    char cmd[1024];
    char response[4096];
    
    // Format curl command for Multi-AI server
    snprintf(cmd, sizeof(cmd), 
        "curl -s -X POST http://localhost:3003/api/query "
        "-H 'Content-Type: application/json' "
        "-d '{\"service\":\"%s\",\"prompt\":\"%s\"}'",
        service, prompt);
    
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return -1;
    
    size_t total = 0;
    char buffer[256];
    
    while (fgets(buffer, sizeof(buffer), pipe) && total < sizeof(response) - 1) {
        size_t len = strlen(buffer);
        if (total + len < sizeof(response) - 1) {
            strcpy(response + total, buffer);
            total += len;
        }
    }
    
    response[total] = '\0';
    pclose(pipe);
    
    printf("AI Response (%s):\n%s\n", service, response);
    return 0;
}

void list_plugins() {
    printf("\nLoaded Plugins:\n");
    Plugin* current = g_plugins;
    int count = 0;
    
    while (current) {
        printf("  %d. %s\n", ++count, current->name);
        current = current->next;
    }
    
    if (count == 0) {
        printf("  No plugins loaded\n");
    }
}