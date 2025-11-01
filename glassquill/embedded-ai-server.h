#pragma once
#include <windows.h>
#include <http.h>
#include <string>
#include <thread>

#pragma comment(lib, "httpapi.lib")

class EmbeddedAIServer {
private:
    HANDLE hReqQueue = NULL;
    std::thread serverThread;
    bool running = false;

    static std::string GenerateResponse(const std::string& prompt) {
        // Minimal AI response - replace with actual model inference
        return "{\"response\":\"" + prompt + " [AI processed]\"}";
    }

    void ServerLoop() {
        HTTP_REQUEST_ID reqId;
        HTTP_SET_NULL_ID(&reqId);
        
        while (running) {
            HTTP_REQUEST_V2 req;
            ULONG bytesRead;
            ULONG result = HttpReceiveHttpRequest(hReqQueue, reqId, 0, (PHTTP_REQUEST)&req, sizeof(req), &bytesRead, NULL);
            
            if (result == NO_ERROR) {
                if (strcmp(req.pRawUrl, "/chat/chatgpt") == 0 && req.Verb == HttpVerbPOST) {
                    char body[8192];
                    ULONG bodyRead;
                    HttpReceiveRequestEntityBody(hReqQueue, req.RequestId, 0, body, sizeof(body), &bodyRead, NULL);
                    body[bodyRead] = 0;
                    
                    std::string response = GenerateResponse(body);
                    HTTP_RESPONSE resp = {0};
                    resp.StatusCode = 200;
                    resp.pReason = "OK";
                    resp.ReasonLength = 2;
                    
                    HTTP_DATA_CHUNK dataChunk;
                    dataChunk.DataChunkType = HttpDataChunkFromMemory;
                    dataChunk.FromMemory.pBuffer = (PVOID)response.c_str();
                    dataChunk.FromMemory.BufferLength = response.length();
                    resp.EntityChunkCount = 1;
                    resp.pEntityChunks = &dataChunk;
                    
                    HttpSendHttpResponse(hReqQueue, req.RequestId, 0, &resp, NULL, NULL, NULL, 0, NULL, NULL);
                }
                HTTP_SET_NULL_ID(&reqId);
            }
        }
    }

public:
    bool Start(int port = 3003) {
        HttpInitialize(HTTPAPI_VERSION_2, HTTP_INITIALIZE_SERVER, NULL);
        HttpCreateHttpHandle(&hReqQueue, 0);
        
        wchar_t url[256];
        swprintf(url, 256, L"http://localhost:%d/chat/chatgpt", port);
        HttpAddUrl(hReqQueue, url, NULL);
        
        running = true;
        serverThread = std::thread(&EmbeddedAIServer::ServerLoop, this);
        return true;
    }

    void Stop() {
        running = false;
        if (serverThread.joinable()) serverThread.join();
        if (hReqQueue) {
            HttpRemoveUrl(hReqQueue, L"http://localhost:3003/chat/chatgpt");
            CloseHandle(hReqQueue);
        }
        HttpTerminate(HTTP_INITIALIZE_SERVER, NULL);
    }
};
