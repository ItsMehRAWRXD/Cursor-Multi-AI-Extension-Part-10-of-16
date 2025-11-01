class AIChatContext {
    constructor(contextManager, indexer) {
        this.contextManager = contextManager;
        this.indexer = indexer;
        this.conversationHistory = [];
    }

    async sendMessage(message, currentFile) {
        const context = this.buildContext(currentFile);
        const fullPrompt = this.formatPrompt(message, context);
        
        this.conversationHistory.push({ role: 'user', content: message });
        
        const response = await this.queryAI(fullPrompt);
        this.conversationHistory.push({ role: 'assistant', content: response });
        
        return response;
    }

    buildContext(currentFile) {
        const fileContext = this.contextManager.getContext(currentFile);
        const symbols = this.indexer.findSymbol(currentFile);
        
        return {
            currentFile: fileContext.currentFile,
            relatedFiles: fileContext.relatedFiles.map(f => ({
                path: f.path,
                preview: f.content.substring(0, 500)
            })),
            symbols: symbols.slice(0, 10),
            recentEdits: fileContext.recentEdits
        };
    }

    formatPrompt(message, context) {
        let prompt = `Current file: ${context.currentFile?.content?.substring(0, 1000) || 'None'}\n\n`;
        
        if (context.relatedFiles.length > 0) {
            prompt += `Related files:\n${context.relatedFiles.map(f => `- ${f.path}`).join('\n')}\n\n`;
        }
        
        if (this.conversationHistory.length > 0) {
            prompt += `Previous conversation:\n${this.conversationHistory.slice(-4).map(m => `${m.role}: ${m.content}`).join('\n')}\n\n`;
        }
        
        prompt += `User question: ${message}`;
        return prompt;
    }

    async queryAI(prompt) {
        try {
            const response = await fetch('/api/ai/chat', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ prompt })
            });
            const data = await response.json();
            return data.response;
        } catch (error) {
            return 'Error communicating with AI service';
        }
    }

    clearHistory() {
        this.conversationHistory = [];
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = AIChatContext;
}
