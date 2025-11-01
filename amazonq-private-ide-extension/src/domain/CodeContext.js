class CodeContext {
    constructor(code, language, filePath, selection) {
        this.code = code;
        this.language = language;
        this.filePath = filePath;
        this.selection = selection;
        this.lineCount = code.split('\n').length;
    }

    getPromptContext() {
        return `File: ${this.filePath}\nLanguage: ${this.language}\nLines: ${this.lineCount}`;
    }

    getFormattedCode() {
        return `\`\`\`${this.language}\n${this.code}\n\`\`\``;
    }
}

module.exports = CodeContext;
