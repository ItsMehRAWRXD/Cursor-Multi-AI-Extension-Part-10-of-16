class AmazonQIDELegacy {
    constructor() {
        this.editorManager = null;
        this.fileManager = null;
        this.gitManager = null;
        this.terminalManager = null;
        this.debugManager = null;
        this.searchManager = null;
        this.tabManager = null;
        this.commandPalette = null;
        this.layoutManager = null;
        this.amazonQ = null;
        
        this.openTabs = new Map();
        this.activeTab = null;
    }

    async initialize() {
        try {
            console.log('Initializing Amazon Q IDE...');
            
            this.layoutManager = new LayoutManager(this);
            this.layoutManager.initialize();
            
            this.tabManager = new TabManager(this);
            this.tabManager.initialize();
            
            this.commandPalette = new CommandPalette(this);
            this.commandPalette.initialize();
            
            this.editorManager = new EditorManager(this);
            await this.editorManager.initialize();
            
            this.fileManager = new FileManager(this);
            this.fileManager.initialize();
            await this.fileManager.loadFileTree('d:\\');
            
            this.searchManager = new SearchManager(this);
            
            this.terminalManager = new TerminalManager(this);
            await this.terminalManager.initialize();
            
            this.terminalPanel = new TerminalPanel(this.terminalManager);
            this.terminalManager.createTerminal();
            
            this.debugManager = new DebugManager(this);
            
            this.gitManager = new GitManager();
            
            this.amazonQ = new AmazonQService(this);
            
            this.quickOpen = new QuickOpen(this);
            this.quickOpen.initialize();
            
            this.goToLine = new GoToLine(this);
            this.goToLine.initialize();
            
            this.contextMenu = new ContextMenu(this);
            this.contextMenu.initialize();
            
            this.copilotAPI = new CopilotAPI(this);
            window.copilot = this.copilotAPI;
            
            this.setupGlobalShortcuts();
            this.showWelcome();
            
            console.log('Amazon Q IDE initialized successfully');
        } catch (error) {
            console.error('Failed to initialize IDE:', error);
            this.showError('Failed to initialize IDE: ' + error.message);
        }
    }

    setupGlobalShortcuts() {
        document.addEventListener('keydown', (e) => {
            if ((e.ctrlKey || e.metaKey) && e.key === 's') {
                e.preventDefault();
                this.saveCurrentFile();
            }
            if ((e.ctrlKey || e.metaKey) && e.key === 'f') {
                e.preventDefault();
                this.showSearch();
            }
            if ((e.ctrlKey || e.metaKey) && e.key === 'n') {
                e.preventDefault();
                this.createNewFile();
            }
            if ((e.ctrlKey || e.metaKey) && e.key === 'w') {
                e.preventDefault();
                this.closeCurrentFile();
            }
            if ((e.ctrlKey || e.metaKey) && e.key === 'b') {
                e.preventDefault();
                this.toggleSidebar();
            }
            if ((e.ctrlKey || e.metaKey) && e.key === '`') {
                e.preventDefault();
                this.toggleTerminal();
            }
            if ((e.ctrlKey || e.metaKey) && e.shiftKey && e.key === 'F') {
                e.preventDefault();
                this.formatDocument();
            }
        });
    }

    async openFile(filePath, content = null) {
        const validation = Validator.validateFilePath(filePath);
        if (!validation.valid) {
            this.showError(validation.error);
            return;
        }

        if (!content) {
            try {
                const response = await fetch(`/api/files/${encodeURIComponent(filePath)}`);
                const data = await response.json();
                content = data.content || '';
            } catch (error) {
                this.showError(`Failed to open file: ${error.message}`);
                return;
            }
        }

        const language = this.getLanguageFromPath(filePath);
        this.tabManager.openTab(filePath, content, language);
        this.openTabs.set(filePath, { content, language, isDirty: false });
        this.activeTab = filePath;
    }

    async saveCurrentFile() {
        if (!this.activeTab) return;
        
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const content = editor.getValue();
        
        try {
            const response = await fetch('/api/files/save', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ path: this.activeTab, content })
            });

            const result = await response.json();
            if (result.success) {
                this.tabManager.markClean(this.activeTab);
                this.showSuccess(`Saved ${this.activeTab}`);
            }
        } catch (error) {
            this.showError(`Failed to save: ${error.message}`);
        }
    }

    async saveAllFiles() {
        const dirtyTabs = Array.from(this.openTabs.entries())
            .filter(([_, data]) => data.isDirty);

        for (const [filePath] of dirtyTabs) {
            const prevTab = this.activeTab;
            this.activeTab = filePath;
            await this.saveCurrentFile();
            this.activeTab = prevTab;
        }
    }

    createNewFile() {
        const fileName = prompt('Enter file name:');
        if (!fileName) return;

        this.openFile(fileName, '');
    }

    closeCurrentFile() {
        if (this.activeTab) {
            this.tabManager.closeTab(this.activeTab);
        }
    }

    async openFileDialog() {
        const filePath = prompt('Enter file path:');
        if (filePath) {
            await this.openFile(filePath);
        }
    }

    markFileAsDirty(filePath) {
        const tabData = this.openTabs.get(filePath);
        if (tabData) {
            tabData.isDirty = true;
            this.tabManager.markDirty(filePath);
        }
    }

    showSearch() {
        this.layoutManager.switchSidebarPanel('search');
        document.getElementById('search-input')?.focus();
    }

    showReplace() {
        this.showSearch();
    }

    formatDocument() {
        const editor = this.editorManager.getActiveEditor();
        if (editor) {
            editor.getAction('editor.action.formatDocument').run();
        }
    }

    toggleSidebar() {
        this.layoutManager.toggleSidebar();
    }

    toggleTerminal() {
        this.layoutManager.toggleTerminal();
    }

    newTerminal() {
        this.terminalManager.createTerminal();
    }

    splitTerminal() {
        this.terminalManager.splitTerminal();
    }

    toggleGitPanel() {
        this.layoutManager.switchSidebarPanel('git');
    }

    showAIChat() {
        this.showInfo('AI Chat integration coming soon');
    }

    async explainSelectedCode() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection);
        
        if (code && this.amazonQ) {
            await this.amazonQ.explainCode(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async optimizeSelectedCode() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection);
        
        if (code && this.amazonQ) {
            await this.amazonQ.optimizeCode(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async generateTests() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const code = editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.generateTests(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async explainError() {
        const error = prompt('Enter the error message:');
        if (!error) return;

        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.explainError(error, code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async refactorCode() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.refactorCode(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async generateDocumentation() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.generateDocumentation(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async improveCodeQuality() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.improveCodeQuality(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async awsBestPractices() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.awsBestPractices(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    async securityReview() {
        const editor = this.editorManager.getActiveEditor();
        if (!editor) return;

        const selection = editor.getSelection();
        const code = editor.getModel().getValueInRange(selection) || editor.getValue();
        
        if (code && this.amazonQ) {
            await this.amazonQ.securityReview(code, this.getLanguageFromPath(this.activeTab));
        }
    }

    goToLine(line) {
        const editor = this.editorManager.getActiveEditor();
        if (editor) {
            editor.revealLineInCenter(line);
            editor.setPosition({ lineNumber: line, column: 1 });
        }
    }

    getLanguageFromPath(filePath) {
        const ext = filePath.split('.').pop().toLowerCase();
        const langMap = {
            js: 'javascript', ts: 'typescript', jsx: 'javascript', tsx: 'typescript',
            py: 'python', java: 'java', cpp: 'cpp', c: 'c', cs: 'csharp',
            html: 'html', css: 'css', scss: 'scss', json: 'json',
            md: 'markdown', xml: 'xml', yaml: 'yaml', yml: 'yaml',
            sh: 'shell', bash: 'shell', sql: 'sql', php: 'php',
            rb: 'ruby', go: 'go', rs: 'rust', kt: 'kotlin'
        };
        return langMap[ext] || 'plaintext';
    }

    getLanguageName(ext) {
        const names = {
            js: 'JavaScript', ts: 'TypeScript', py: 'Python',
            java: 'Java', html: 'HTML', css: 'CSS', json: 'JSON'
        };
        return names[ext] || ext.toUpperCase();
    }

    showSuccess(message) {
        this.showNotification(message, 'success');
    }

    showError(message) {
        this.showNotification(message, 'error');
    }

    showInfo(message) {
        this.showNotification(message, 'info');
    }

    showNotification(message, type = 'info') {
        const notification = document.createElement('div');
        notification.className = `notification ${type}`;
        notification.textContent = message;
        document.body.appendChild(notification);

        setTimeout(() => {
            notification.style.opacity = '0';
            setTimeout(() => notification.remove(), 300);
        }, 5000);
    }

    showWelcome() {
        this.showInfo('Welcome to Amazon Q IDE - Press Ctrl+Shift+P for commands');
    }
}

// Initialization handled by main.js
