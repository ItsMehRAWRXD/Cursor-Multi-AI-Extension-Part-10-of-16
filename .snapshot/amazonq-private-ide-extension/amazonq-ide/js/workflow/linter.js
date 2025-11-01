class Linter {
    constructor(ide) {
        this.ide = ide;
        this.rules = new Map();
        this.diagnostics = [];
        this.setupDefaultRules();
    }

    setupDefaultRules() {
        this.rules.set('no-console', { severity: 'warning', message: 'Unexpected console statement' });
        this.rules.set('no-debugger', { severity: 'error', message: 'Debugger statement not allowed' });
        this.rules.set('no-unused-vars', { severity: 'warning', message: 'Variable declared but never used' });
        this.rules.set('no-var', { severity: 'warning', message: 'Use let or const instead of var' });
    }

    async lint(code, language = 'javascript') {
        this.diagnostics = [];
        
        if (language === 'javascript') {
            this.lintJavaScript(code);
        }
        
        this.displayDiagnostics();
        return this.diagnostics;
    }

    lintJavaScript(code) {
        const lines = code.split('\n');
        
        lines.forEach((line, index) => {
            if (line.includes('console.')) {
                this.addDiagnostic(index, 'no-console');
            }
            if (line.includes('debugger')) {
                this.addDiagnostic(index, 'no-debugger');
            }
            if (line.trim().startsWith('var ')) {
                this.addDiagnostic(index, 'no-var');
            }
        });
    }

    addDiagnostic(line, ruleId) {
        const rule = this.rules.get(ruleId);
        if (!rule) return;
        
        this.diagnostics.push({
            line,
            severity: rule.severity,
            message: rule.message,
            ruleId
        });
    }

    displayDiagnostics() {
        const panel = document.querySelector('.diagnostics-panel') || this.createDiagnosticsPanel();
        const list = panel.querySelector('.diagnostics-list');
        
        list.innerHTML = '';
        this.diagnostics.forEach(diag => {
            const item = document.createElement('div');
            item.className = `diagnostic-item ${diag.severity}`;
            item.innerHTML = `
                <span class="line">Line ${diag.line + 1}</span>
                <span class="message">${diag.message}</span>
            `;
            item.onclick = () => this.goToLine(diag.line);
            list.appendChild(item);
        });
    }

    createDiagnosticsPanel() {
        const panel = document.createElement('div');
        panel.className = 'diagnostics-panel';
        panel.innerHTML = `
            <div class="panel-header">
                <h3>Problems</h3>
                <span class="count">${this.diagnostics.length}</span>
            </div>
            <div class="diagnostics-list"></div>
        `;
        document.querySelector('.panels').appendChild(panel);
        return panel;
    }

    goToLine(line) {
        const editor = this.ide.editorManager.getActiveEditor();
        if (editor) {
            editor.setCursor({ line, ch: 0 });
            editor.focus();
        }
    }

    async autoFix() {
        const editor = this.ide.editorManager.getActiveEditor();
        let code = editor.getValue();
        
        code = code.replace(/\bvar\b/g, 'const');
        code = code.replace(/console\.\w+\([^)]*\);?\n?/g, '');
        code = code.replace(/debugger;?\n?/g, '');
        
        editor.setValue(code);
        await this.lint(code);
    }
}

if (typeof module !== 'undefined') module.exports = Linter;
