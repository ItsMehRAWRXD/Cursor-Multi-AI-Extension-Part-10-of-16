#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Zero-config compilation using reverse-tool
int compile_with_reverse_tool(const char* source_file) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "reverse-tool.bat \"%s\"", source_file);
    
    printf("π Compiling with zero-config toolchain...\n");
    int result = system(cmd);
    
    if (result == 0) {
        // Extract output filename
        char output[256];
        strncpy(output, source_file, sizeof(output) - 1);
        char* dot = strrchr(output, '.');
        if (dot) {
            strcpy(dot, ".exe");
            printf("π Compiled successfully: %s\n", output);
        }
        return 0;
    } else {
        printf("Compilation failed with reverse-tool\n");
        return -1;
    }
}

// Multi-language compilation dispatcher
int compile_any_language(const char* file) {
    const char* ext = strrchr(file, '.');
    if (!ext) {
        printf("No file extension found\n");
        return -1;
    }
    
    printf("π Detected language: %s\n", ext);
    
    // All languages use the same zero-config tool
    return compile_with_reverse_tool(file);
}

// Create template files for different languages
void create_templates() {
    printf("π Creating language templates...\n");
    
    // C template
    FILE* f = fopen("template.c", "w");
    fprintf(f, "#include <stdio.h>\n\nint main() {\n    printf(\"Hello from C!\\n\");\n    return 0;\n}\n");
    fclose(f);
    
    // Rust template
    f = fopen("template.rs", "w");
    fprintf(f, "fn main() {\n    println!(\"Hello from Rust!\");\n}\n");
    fclose(f);
    
    // Go template
    f = fopen("template.go", "w");
    fprintf(f, "package main\n\nimport \"fmt\"\n\nfunc main() {\n    fmt.Println(\"Hello from Go!\")\n}\n");
    fclose(f);
    
    // Python template
    f = fopen("template.py", "w");
    fprintf(f, "#!/usr/bin/env python3\nprint(\"Hello from Python!\")\n");
    fclose(f);
    
    printf("π Templates created: template.{c,rs,go,py}\n");
}

// Test all language compilation
void test_all_languages() {
    create_templates();
    
    const char* files[] = {"template.c", "template.rs", "template.go", "template.py", NULL};
    
    for (int i = 0; files[i]; i++) {
        printf("\nπ Testing %s...\n", files[i]);
        if (compile_any_language(files[i]) == 0) {
            printf("✓ %s compilation successful\n", files[i]);
        } else {
            printf("✗ %s compilation failed\n", files[i]);
        }
    }
}

// IDE integration commands
void toolchain_commands() {
    printf("\nπ Zero-Config Toolchain Commands:\n");
    printf("  compile <file>      - Compile any language (C/Rust/Go/Python)\n");
    printf("  templates           - Create language templates\n");
    printf("  test-all           - Test compilation of all languages\n");
    printf("  toolchain-info     - Show toolchain information\n");
}

void show_toolchain_info() {
    printf("\nπ Zero-Config Toolchain Information:\n");
    printf("  Tool: reverse-tool.bat\n");
    printf("  Languages: C, C++, Rust, Go, Python\n");
    printf("  Dependencies: None (self-contained)\n");
    printf("  Output: Static executables\n");
    printf("  Sandbox: User-namespace isolation\n");
    printf("  Size: ~90MB (unpacked once)\n");
    
    // Check if toolchain is available
    int result = system("reverse-tool.bat --unpack-only >nul 2>&1");
    if (result == 0) {
        printf("  Status: ✓ Ready\n");
    } else {
        printf("  Status: ✗ Not found (run build.bat to download)\n");
    }
}