"use strict";
var __createBinding = (this && this.__createBinding) || (Object.create ? (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    var desc = Object.getOwnPropertyDescriptor(m, k);
    if (!desc || ("get" in desc ? !m.__esModule : desc.writable || desc.configurable)) {
      desc = { enumerable: true, get: function() { return m[k]; } };
    }
    Object.defineProperty(o, k2, desc);
}) : (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    o[k2] = m[k];
}));
var __setModuleDefault = (this && this.__setModuleDefault) || (Object.create ? (function(o, v) {
    Object.defineProperty(o, "default", { enumerable: true, value: v });
}) : function(o, v) {
    o["default"] = v;
});
var __importStar = (this && this.__importStar) || function (mod) {
    if (mod && mod.__esModule) return mod;
    var result = {};
    if (mod != null) for (var k in mod) if (k !== "default" && Object.prototype.hasOwnProperty.call(mod, k)) __createBinding(result, mod, k);
    __setModuleDefault(result, mod);
    return result;
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.CompletionProvider = void 0;
const vscode = __importStar(require("vscode"));
class CompletionProvider {
    constructor(context, aiProvider) {
        this.context = context;
        this.aiProvider = aiProvider;
    }
    async provideCompletionItems(document, position, token, context) {
        try {
            // Get configuration
            const config = vscode.workspace.getConfiguration('cursor-ai-copilot');
            const autoComplete = config.get('autoComplete', true);
            const showInlineSuggestions = config.get('showInlineSuggestions', true);
            if (!autoComplete || !showInlineSuggestions) {
                return undefined;
            }
            // Check if AI provider is authenticated
            if (!this.aiProvider.isAuthenticated()) {
                return undefined;
            }
            // Get current line and context
            const line = document.lineAt(position.line);
            const textBeforeCursor = line.text.substring(0, position.character);
            const textAfterCursor = line.text.substring(position.character);
            // Only provide suggestions if we're in a good context
            if (!this.shouldProvideCompletion(textBeforeCursor, textAfterCursor)) {
                return undefined;
            }
            // Get surrounding context
            const contextLines = this.getContextLines(document, position, 3);
            const language = document.languageId;
            // Generate completion suggestion
            const completion = await this.generateCompletion(textBeforeCursor, textAfterCursor, contextLines, language);
            if (!completion) {
                return undefined;
            }
            // Create completion item
            const completionItem = new vscode.CompletionItem(completion, vscode.CompletionItemKind.Snippet);
            completionItem.detail = 'AI Suggestion';
            completionItem.documentation = new vscode.MarkdownString(`AI-generated code completion for ${language}`);
            completionItem.insertText = new vscode.SnippetString(completion);
            completionItem.sortText = '0'; // Sort at the top
            return [completionItem];
        }
        catch (error) {
            console.error('Completion provider error:', error);
            return undefined;
        }
    }
    shouldProvideCompletion(before, after) {
        // Don't provide completion if we're in a comment or string
        if (this.isInCommentOrString(before)) {
            return false;
        }
        // Don't provide completion if we're in the middle of a word
        if (before.match(/\\w$/) && after.match(/^\\w/)) {
            return false;
        }
        // Provide completion at the end of lines or after certain characters
        return before.match(/[\\s\\{\\(\\[\\,\\;\\:]$/) || before.trim() === '';
    }
    isInCommentOrString(text) {
        // Simple heuristic to detect if we're in a comment or string
        const commentMatches = text.match(/\\/, /.*$|\\/,  * . * ,  * , /$/);
        const stringMatches = text.match(/['"]/g);
        if (commentMatches)
            return true;
        if (stringMatches && stringMatches.length % 2 === 1)
            return true;
        return false;
    }
    getContextLines(document, position, lines) {
        const startLine = Math.max(0, position.line - lines);
        const endLine = Math.min(document.lineCount - 1, position.line + lines);
        const contextLines = [];
        for (let i = startLine; i <= endLine; i++) {
            contextLines.push(document.lineAt(i).text);
        }
        return contextLines.join('\\n');
    }
    async generateCompletion(before, after, context, language) {
        try {
            const prompt = ;
            `Complete this ${language} code. Provide only the completion, no explanations:

Context:
\`\`\`${language}
${context}
\`\`\`

Current position: \`${before}|${after}\`

Complete the code at the cursor position:\`;

            const completion = await this.aiProvider.chat(prompt);
            
            // Clean up the completion
            return this.cleanCompletion(completion);
        } catch (error) {
            console.error('Completion generation failed:', error);
            return null;
        }
    }

    private cleanCompletion(completion: string): string {
        // Remove markdown code blocks
        completion = completion.replace(/` ``[];
            s;
            S;
             *  ? `` `/g, '');
        
        // Remove explanations and keep only code
        const lines = completion.split('\\n');
        const codeLines: string[] = [];
        
        for (const line of lines) {
            // Skip lines that look like explanations
            if (line.match(/^(Complete|Here|The|This|Code|Result)/i)) {
                continue;
            }
            
            // Add lines that look like code
            if (line.trim() && !line.match(/^[A-Z][a-z].*:$/)) {
                codeLines.push(line);
            }
        }
        
        return codeLines.join('\\n').trim();
    }
}
             : ;
        }
        finally { }
    }
}
exports.CompletionProvider = CompletionProvider;
//# sourceMappingURL=CompletionProvider.js.map