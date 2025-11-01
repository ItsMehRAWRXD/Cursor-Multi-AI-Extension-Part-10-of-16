#include <windows.h>
#include <wininet.h>
#include <string>

#pragma comment(lib, "wininet.lib")

std::string ollamaRequest(const std::string& prompt) {
    HINTERNET hInternet = InternetOpen(L"NativeIDE", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) return "Error: Internet connection failed";
    
    HINTERNET hConnect = InternetConnect(hInternet, L"localhost", 11434, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return "Error: Cannot connect to Ollama";
    }
    
    std::string jsonData = "{\"model\":\"codellama:7b\",\"prompt\":\"" + prompt + "\",\"stream\":false}";
    
    HINTERNET hRequest = HttpOpenRequest(hConnect, L"POST", L"/api/generate", NULL, NULL, NULL, 0, 0);
    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return "Error: Request failed";
    }
    
    const char* headers = "Content-Type: application/json\r\n";
    BOOL result = HttpSendRequestA(hRequest, headers, strlen(headers), (LPVOID)jsonData.c_str(), jsonData.length());
    
    if (!result) {
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return "Error: Send request failed";
    }
    
    char buffer[4096];
    DWORD bytesRead;
    std::string response;
    
    while (InternetReadFile(hRequest, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        response += buffer;
    }
    
    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    
    // Extract response from JSON (simple parsing)
    size_t start = response.find("\"response\":\"");
    if (start != std::string::npos) {
        start += 12;
        size_t end = response.find("\"", start);
        if (end != std::string::npos) {
            return response.substr(start, end - start);
        }
    }
    
    return "Ollama response received";
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static HWND hEdit, hOutput;
    
    switch (uMsg) {
        case WM_CREATE: {
            CreateWindow(L"STATIC", L"🤖 Native IDE with Ollama AI", WS_CHILD | WS_VISIBLE | SS_CENTER,
                10, 10, 600, 30, hwnd, NULL, NULL, NULL);
            
            CreateWindow(L"BUTTON", L"Ask Ollama", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                10, 50, 100, 30, hwnd, (HMENU)1001, NULL, NULL);
            
            CreateWindow(L"BUTTON", L"Explain Code", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                120, 50, 100, 30, hwnd, (HMENU)1002, NULL, NULL);
            
            CreateWindow(L"BUTTON", L"Generate Code", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                230, 50, 100, 30, hwnd, (HMENU)1003, NULL, NULL);
            
            hEdit = CreateWindow(L"EDIT", L"// Ask Ollama to help with your code\n#include <iostream>\nint main() {\n    std::cout << \"Hello Ollama!\";\n    return 0;\n}",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | WS_VSCROLL | WS_HSCROLL,
                10, 90, 580, 200, hwnd, NULL, NULL, NULL);
            
            CreateWindow(L"STATIC", L"Ollama Response:", WS_CHILD | WS_VISIBLE,
                10, 300, 150, 20, hwnd, NULL, NULL, NULL);
            
            hOutput = CreateWindow(L"EDIT", L"Ollama AI ready! Click buttons above to interact.",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                10, 320, 580, 150, hwnd, NULL, NULL, NULL);
            break;
        }
        
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case 1001: { // Ask Ollama
                    char buffer[1024];
                    GetWindowTextA(hEdit, buffer, sizeof(buffer));
                    std::string prompt = "Explain this code: " + std::string(buffer);
                    std::string response = ollamaRequest(prompt);
                    SetWindowTextA(hOutput, response.c_str());
                    break;
                }
                case 1002: { // Explain Code
                    char buffer[1024];
                    GetWindowTextA(hEdit, buffer, sizeof(buffer));
                    std::string prompt = "Explain what this code does step by step: " + std::string(buffer);
                    SetWindowTextA(hOutput, "Asking Ollama to explain code...");
                    std::string response = ollamaRequest(prompt);
                    SetWindowTextA(hOutput, response.c_str());
                    break;
                }
                case 1003: { // Generate Code
                    std::string prompt = "Write a simple C++ hello world program with comments";
                    SetWindowTextA(hOutput, "Generating code with Ollama...");
                    std::string response = ollamaRequest(prompt);
                    SetWindowTextA(hEdit, response.c_str());
                    break;
                }
            }
            break;
            
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"OllamaIDE";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    
    RegisterClass(&wc);
    
    HWND hwnd = CreateWindow(L"OllamaIDE", L"Native IDE with Ollama", WS_OVERLAPPEDWINDOW,
        100, 100, 620, 520, NULL, NULL, hInstance, NULL);
    
    ShowWindow(hwnd, nCmdShow);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}