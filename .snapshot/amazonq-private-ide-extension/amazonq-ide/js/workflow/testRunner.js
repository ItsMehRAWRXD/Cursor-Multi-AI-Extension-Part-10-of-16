class TestRunner {
    constructor(ide) {
        this.ide = ide;
        this.tests = [];
        this.results = [];
    }

    async discoverTests() {
        const files = await this.ide.fileManager.findFiles('**/*.test.js');
        this.tests = files.map(f => ({ file: f, status: 'pending' }));
        this.updateUI();
    }

    async runTests(pattern = '**/*.test.js') {
        this.results = [];
        const command = `npm test -- ${pattern}`;
        
        const output = await this.ide.terminalManager.execute(command);
        this.parseTestResults(output);
        this.displayResults();
    }

    async runSingleTest(testFile) {
        const command = `npm test -- ${testFile}`;
        const output = await this.ide.terminalManager.execute(command);
        this.parseTestResults(output);
        this.displayResults();
    }

    parseTestResults(output) {
        const lines = output.split('\n');
        let currentSuite = null;
        
        lines.forEach(line => {
            if (line.includes('PASS') || line.includes('FAIL')) {
                const match = line.match(/(PASS|FAIL)\s+(.+)/);
                if (match) {
                    this.results.push({
                        file: match[2],
                        status: match[1].toLowerCase(),
                        tests: []
                    });
                    currentSuite = this.results[this.results.length - 1];
                }
            } else if (line.trim().startsWith('✓') || line.trim().startsWith('✗')) {
                if (currentSuite) {
                    currentSuite.tests.push({
                        name: line.trim().substring(2),
                        passed: line.trim().startsWith('✓')
                    });
                }
            }
        });
    }

    displayResults() {
        const panel = document.querySelector('.test-results-panel') || this.createResultsPanel();
        const list = panel.querySelector('.results-list');
        
        list.innerHTML = '';
        this.results.forEach(suite => {
            const suiteEl = document.createElement('div');
            suiteEl.className = `test-suite ${suite.status}`;
            suiteEl.innerHTML = `
                <div class="suite-header">
                    <span class="status-icon">${suite.status === 'pass' ? '✓' : '✗'}</span>
                    <span class="file">${suite.file}</span>
                </div>
                <div class="suite-tests">
                    ${suite.tests.map(t => `
                        <div class="test-item ${t.passed ? 'pass' : 'fail'}">
                            <span class="status-icon">${t.passed ? '✓' : '✗'}</span>
                            <span class="name">${t.name}</span>
                        </div>
                    `).join('')}
                </div>
            `;
            list.appendChild(suiteEl);
        });
    }

    createResultsPanel() {
        const panel = document.createElement('div');
        panel.className = 'test-results-panel';
        panel.innerHTML = `
            <div class="panel-header">
                <h3>Test Results</h3>
                <button onclick="ide.testRunner.runTests()">Run All</button>
            </div>
            <div class="results-list"></div>
        `;
        document.querySelector('.panels').appendChild(panel);
        return panel;
    }

    updateUI() {
        const panel = document.querySelector('.test-explorer-panel') || this.createExplorerPanel();
        const list = panel.querySelector('.test-list');
        
        list.innerHTML = '';
        this.tests.forEach(test => {
            const item = document.createElement('div');
            item.className = 'test-file-item';
            item.innerHTML = `
                <span>${test.file}</span>
                <button onclick="ide.testRunner.runSingleTest('${test.file}')">Run</button>
            `;
            list.appendChild(item);
        });
    }

    createExplorerPanel() {
        const panel = document.createElement('div');
        panel.className = 'test-explorer-panel';
        panel.innerHTML = `
            <div class="panel-header">
                <h3>Test Explorer</h3>
                <button onclick="ide.testRunner.discoverTests()">Refresh</button>
            </div>
            <div class="test-list"></div>
        `;
        document.querySelector('.sidebar').appendChild(panel);
        return panel;
    }
}

if (typeof module !== 'undefined') module.exports = TestRunner;
