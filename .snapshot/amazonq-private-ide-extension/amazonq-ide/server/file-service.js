/**
 * File Service
 * Backend file operations, workspace management, and system integration
 */

const fs = require('fs').promises;
const path = require('path');
const { exec } = require('child_process');
const { promisify } = require('util');
const chokidar = require('chokidar');

const execAsync = promisify(exec);

class FileService {
    constructor() {
        this.watchers = new Map();
        this.settings = new Map();
        this.extensions = new Map();
        
        // Initialize default settings
        this.initializeDefaultSettings();
    }

    initializeDefaultSettings() {
        this.settings.set('default', {
            theme: 'dark-theme',
            fontSize: 14,
            fontFamily: 'Fira Code, Consolas, monospace',
            tabSize: 2,
            insertSpaces: true,
            wordWrap: false,
            minimap: true,
            autoSave: true,
            autoSaveDelay: 1000,
            copilot: {
                enabled: true,
                autoComplete: true,
                inlineSuggestions: true
            },
            ai: {
                enabled: true,
                model: 'anthropic.claude-3-haiku-20240307-v1:0',
                maxTokens: 1000,
                temperature: 0.1
            }
        });
    }

    // Workspace Operations
    async getWorkspaceStructure(workspacePath) {
        try {
            const stats = await fs.stat(workspacePath);
            
            if (!stats.isDirectory()) {
                throw new Error('Path is not a directory');
            }

            const structure = await this.buildDirectoryTree(workspacePath, workspacePath);
            return structure;
            
        } catch (error) {
            console.error('Error getting workspace structure:', error);
            throw new Error(`Failed to get workspace structure: ${error.message}`);
        }
    }

    async buildDirectoryTree(dirPath, rootPath, maxDepth = 10, currentDepth = 0) {
        if (currentDepth >= maxDepth) {
            return null;
        }

        try {
            const items = await fs.readdir(dirPath);
            const tree = [];

            for (const item of items) {
                // Skip hidden files and common ignore patterns
                if (this.shouldIgnore(item)) {
                    continue;
                }

                const itemPath = path.join(dirPath, item);
                const stats = await fs.stat(itemPath);
                const relativePath = path.relative(rootPath, itemPath);

                if (stats.isDirectory()) {
                    const children = await this.buildDirectoryTree(itemPath, rootPath, maxDepth, currentDepth + 1);
                    tree.push({
                        name: item,
                        path: relativePath,
                        type: 'directory',
                        size: stats.size,
                        modified: stats.mtime,
                        children: children || []
                    });
                } else {
                    const extension = path.extname(item);
                    const language = this.getLanguageFromExtension(extension);
                    
                    tree.push({
                        name: item,
                        path: relativePath,
                        type: 'file',
                        size: stats.size,
                        modified: stats.mtime,
                        extension,
                        language,
                        mimeType: this.getMimeType(extension)
                    });
                }
            }

            return tree.sort((a, b) => {
                // Directories first, then files
                if (a.type !== b.type) {
                    return a.type === 'directory' ? -1 : 1;
                }
                return a.name.localeCompare(b.name);
            });

        } catch (error) {
            console.error(`Error reading directory ${dirPath}:`, error);
            return null;
        }
    }

    shouldIgnore(itemName) {
        const ignorePatterns = [
            'node_modules',
            '.git',
            '.vscode',
            '.idea',
            'dist',
            'build',
            'coverage',
            '.env',
            '.DS_Store',
            'Thumbs.db',
            '*.log',
            '*.tmp'
        ];

        return ignorePatterns.some(pattern => {
            if (pattern.includes('*')) {
                const regex = new RegExp(pattern.replace(/\*/g, '.*'));
                return regex.test(itemName);
            }
            return itemName === pattern || itemName.startsWith(pattern + '.');
        });
    }

    getLanguageFromExtension(extension) {
        const languageMap = {
            '.js': 'javascript',
            '.ts': 'typescript',
            '.jsx': 'javascript',
            '.tsx': 'typescript',
            '.py': 'python',
            '.java': 'java',
            '.cpp': 'cpp',
            '.c': 'c',
            '.cs': 'csharp',
            '.php': 'php',
            '.rb': 'ruby',
            '.go': 'go',
            '.rs': 'rust',
            '.html': 'html',
            '.css': 'css',
            '.scss': 'scss',
            '.sass': 'sass',
            '.less': 'less',
            '.json': 'json',
            '.xml': 'xml',
            '.yaml': 'yaml',
            '.yml': 'yaml',
            '.md': 'markdown',
            '.sql': 'sql',
            '.sh': 'bash',
            '.bash': 'bash',
            '.ps1': 'powershell',
            '.dockerfile': 'dockerfile',
            '.tf': 'terraform',
            '.hcl': 'hcl'
        };

        return languageMap[extension.toLowerCase()] || 'text';
    }

    getMimeType(extension) {
        const mimeMap = {
            '.js': 'application/javascript',
            '.ts': 'application/typescript',
            '.jsx': 'application/javascript',
            '.tsx': 'application/typescript',
            '.py': 'text/x-python',
            '.html': 'text/html',
            '.css': 'text/css',
            '.json': 'application/json',
            '.xml': 'application/xml',
            '.yaml': 'application/x-yaml',
            '.yml': 'application/x-yaml',
            '.md': 'text/markdown',
            '.txt': 'text/plain'
        };

        return mimeMap[extension.toLowerCase()] || 'text/plain';
    }

    // File Operations
    async readFile(filePath) {
        try {
            const content = await fs.readFile(filePath, 'utf8');
            return content;
        } catch (error) {
            console.error('Error reading file:', error);
            throw new Error(`Failed to read file: ${error.message}`);
        }
    }

    async saveFile(filePath, content) {
        try {
            // Ensure directory exists
            const dir = path.dirname(filePath);
            await fs.mkdir(dir, { recursive: true });
            
            // Write file
            await fs.writeFile(filePath, content, 'utf8');
            
            console.log(`File saved: ${filePath}`);
        } catch (error) {
            console.error('Error saving file:', error);
            throw new Error(`Failed to save file: ${error.message}`);
        }
    }

    async createFile(filePath, content = '', type = 'file') {
        try {
            if (type === 'directory') {
                await fs.mkdir(filePath, { recursive: true });
            } else {
                // Ensure directory exists
                const dir = path.dirname(filePath);
                await fs.mkdir(dir, { recursive: true });
                
                // Create file
                await fs.writeFile(filePath, content, 'utf8');
            }
            
            console.log(`${type === 'directory' ? 'Directory' : 'File'} created: ${filePath}`);
        } catch (error) {
            console.error(`Error creating ${type}:`, error);
            throw new Error(`Failed to create ${type}: ${error.message}`);
        }
    }

    async deleteFile(filePath) {
        try {
            const stats = await fs.stat(filePath);
            
            if (stats.isDirectory()) {
                await fs.rmdir(filePath, { recursive: true });
            } else {
                await fs.unlink(filePath);
            }
            
            console.log(`Deleted: ${filePath}`);
        } catch (error) {
            console.error('Error deleting file:', error);
            throw new Error(`Failed to delete file: ${error.message}`);
        }
    }

    async moveFile(sourcePath, destinationPath) {
        try {
            // Ensure destination directory exists
            const destDir = path.dirname(destinationPath);
            await fs.mkdir(destDir, { recursive: true });
            
            await fs.rename(sourcePath, destinationPath);
            console.log(`Moved: ${sourcePath} -> ${destinationPath}`);
        } catch (error) {
            console.error('Error moving file:', error);
            throw new Error(`Failed to move file: ${error.message}`);
        }
    }

    async copyFile(sourcePath, destinationPath) {
        try {
            // Ensure destination directory exists
            const destDir = path.dirname(destinationPath);
            await fs.mkdir(destDir, { recursive: true });
            
            await fs.copyFile(sourcePath, destinationPath);
            console.log(`Copied: ${sourcePath} -> ${destinationPath}`);
        } catch (error) {
            console.error('Error copying file:', error);
            throw new Error(`Failed to copy file: ${error.message}`);
        }
    }

    // File Watching
    watchFile(filePath, callback) {
        try {
            if (this.watchers.has(filePath)) {
                return; // Already watching
            }

            const watcher = chokidar.watch(filePath, {
                persistent: true,
                ignoreInitial: true,
                depth: 10
            });

            watcher.on('change', (path) => {
                callback('changed', path);
            });

            watcher.on('add', (path) => {
                callback('added', path);
            });

            watcher.on('unlink', (path) => {
                callback('removed', path);
            });

            this.watchers.set(filePath, watcher);
            console.log(`Started watching: ${filePath}`);

        } catch (error) {
            console.error('Error setting up file watcher:', error);
            throw new Error(`Failed to watch file: ${error.message}`);
        }
    }

    unwatchFile(filePath) {
        const watcher = this.watchers.get(filePath);
        if (watcher) {
            watcher.close();
            this.watchers.delete(filePath);
            console.log(`Stopped watching: ${filePath}`);
        }
    }

    // Search Operations
    async searchFiles(query, searchPath, type = 'all') {
        try {
            const results = [];
            
            await this.searchInDirectory(query, searchPath, results, type);
            
            return results;
        } catch (error) {
            console.error('Error searching files:', error);
            throw new Error(`Failed to search files: ${error.message}`);
        }
    }

    async searchInDirectory(query, dirPath, results, type) {
        try {
            const items = await fs.readdir(dirPath);
            
            for (const item of items) {
                if (this.shouldIgnore(item)) {
                    continue;
                }

                const itemPath = path.join(dirPath, item);
                const stats = await fs.stat(itemPath);
                
                if (stats.isDirectory()) {
                    await this.searchInDirectory(query, itemPath, results, type);
                } else if (stats.isFile()) {
                    if (type === 'all' || this.getLanguageFromExtension(path.extname(item)) === type) {
                        const content = await this.readFile(itemPath);
                        
                        if (content.toLowerCase().includes(query.toLowerCase())) {
                            const matches = this.findMatches(content, query);
                            
                            results.push({
                                file: itemPath,
                                name: item,
                                matches,
                                lineCount: content.split('\n').length,
                                size: stats.size,
                                modified: stats.mtime
                            });
                        }
                    }
                }
            }
        } catch (error) {
            console.error(`Error searching in directory ${dirPath}:`, error);
        }
    }

    findMatches(content, query) {
        const lines = content.split('\n');
        const matches = [];
        const queryLower = query.toLowerCase();
        
        lines.forEach((line, index) => {
            const lineLower = line.toLowerCase();
            if (lineLower.includes(queryLower)) {
                const matchIndex = lineLower.indexOf(queryLower);
                matches.push({
                    line: index + 1,
                    content: line,
                    matchStart: matchIndex,
                    matchEnd: matchIndex + query.length
                });
            }
        });
        
        return matches;
    }

    // Git Operations
    async getGitStatus(repoPath) {
        try {
            const { stdout } = await execAsync('git status --porcelain', {
                cwd: repoPath
            });
            
            const lines = stdout.trim().split('\n').filter(line => line.length > 0);
            const status = {
                modified: [],
                added: [],
                deleted: [],
                untracked: [],
                clean: lines.length === 0
            };
            
            lines.forEach(line => {
                const statusCode = line.substring(0, 2);
                const filePath = line.substring(3);
                
                if (statusCode.includes('M')) {
                    status.modified.push(filePath);
                }
                if (statusCode.includes('A')) {
                    status.added.push(filePath);
                }
                if (statusCode.includes('D')) {
                    status.deleted.push(filePath);
                }
                if (statusCode.includes('?') || statusCode === '??') {
                    status.untracked.push(filePath);
                }
            });
            
            return status;
        } catch (error) {
            console.error('Error getting git status:', error);
            throw new Error(`Failed to get git status: ${error.message}`);
        }
    }

    async commitChanges(repoPath, message, files = []) {
        try {
            const commands = [];
            
            // Add files
            if (files.length > 0) {
                commands.push(`git add ${files.join(' ')}`);
            } else {
                commands.push('git add .');
            }
            
            // Commit
            commands.push(`git commit -m "${message}"`);
            
            // Execute commands
            for (const command of commands) {
                await execAsync(command, { cwd: repoPath });
            }
            
            return { success: true, message: 'Changes committed successfully' };
        } catch (error) {
            console.error('Error committing changes:', error);
            throw new Error(`Failed to commit changes: ${error.message}`);
        }
    }

    async getGitBranches(repoPath) {
        try {
            const { stdout } = await execAsync('git branch -a', { cwd: repoPath });
            const branches = stdout.split('\n')
                .map(line => line.trim())
                .filter(line => line.length > 0)
                .map(line => line.replace(/^\*?\s*/, ''));
            
            return branches;
        } catch (error) {
            console.error('Error getting git branches:', error);
            throw new Error(`Failed to get git branches: ${error.message}`);
        }
    }

    async switchBranch(repoPath, branchName) {
        try {
            await execAsync(`git checkout ${branchName}`, { cwd: repoPath });
            return { success: true, message: `Switched to branch ${branchName}` };
        } catch (error) {
            console.error('Error switching branch:', error);
            throw new Error(`Failed to switch branch: ${error.message}`);
        }
    }

    // Terminal Operations
    async executeCommand(command, workingDirectory = process.cwd()) {
        try {
            const { stdout, stderr } = await execAsync(command, { 
                cwd: workingDirectory,
                timeout: 30000 // 30 second timeout
            });
            
            return {
                stdout,
                stderr,
                exitCode: stderr ? 1 : 0,
                command,
                workingDirectory,
                timestamp: new Date().toISOString()
            };
        } catch (error) {
            return {
                stdout: '',
                stderr: error.message,
                exitCode: error.code || 1,
                command,
                workingDirectory,
                timestamp: new Date().toISOString()
            };
        }
    }

    // Settings Management
    async getSettings() {
        try {
            const settingsFile = path.join(process.cwd(), '.amazonq-ide', 'settings.json');
            const settings = await fs.readFile(settingsFile, 'utf8');
            return JSON.parse(settings);
        } catch (error) {
            // Return default settings if file doesn't exist
            return Object.fromEntries(this.settings);
        }
    }

    async saveSettings(settings) {
        try {
            const settingsDir = path.join(process.cwd(), '.amazonq-ide');
            await fs.mkdir(settingsDir, { recursive: true });
            
            const settingsFile = path.join(settingsDir, 'settings.json');
            await fs.writeFile(settingsFile, JSON.stringify(settings, null, 2), 'utf8');
            
            // Update in-memory settings
            Object.entries(settings).forEach(([key, value]) => {
                this.settings.set(key, value);
            });
            
            console.log('Settings saved successfully');
        } catch (error) {
            console.error('Error saving settings:', error);
            throw new Error(`Failed to save settings: ${error.message}`);
        }
    }

    // Extensions Management
    async getInstalledExtensions() {
        try {
            const extensionsDir = path.join(process.cwd(), '.amazonq-ide', 'extensions');
            
            try {
                await fs.access(extensionsDir);
            } catch {
                // Extensions directory doesn't exist
                return [];
            }
            
            const extensions = await fs.readdir(extensionsDir);
            const extensionList = [];
            
            for (const extension of extensions) {
                const extensionPath = path.join(extensionsDir, extension);
                const manifestPath = path.join(extensionPath, 'extension.json');
                
                try {
                    const manifest = await fs.readFile(manifestPath, 'utf8');
                    const extensionData = JSON.parse(manifest);
                    
                    extensionList.push({
                        id: extension,
                        name: extensionData.displayName || extensionData.name,
                        version: extensionData.version,
                        description: extensionData.description,
                        path: extensionPath,
                        enabled: true
                    });
                } catch (error) {
                    console.error(`Error reading extension manifest for ${extension}:`, error);
                }
            }
            
            return extensionList;
        } catch (error) {
            console.error('Error getting extensions:', error);
            throw new Error(`Failed to get extensions: ${error.message}`);
        }
    }

    async installExtension(extensionId, version = 'latest') {
        try {
            // This is a simplified implementation
            // In a real scenario, you would download from a marketplace
            
            const extensionsDir = path.join(process.cwd(), '.amazonq-ide', 'extensions');
            await fs.mkdir(extensionsDir, { recursive: true });
            
            const extensionDir = path.join(extensionsDir, extensionId);
            await fs.mkdir(extensionDir, { recursive: true });
            
            // Create a basic extension manifest
            const manifest = {
                name: extensionId,
                displayName: extensionId,
                version: version,
                description: `Extension ${extensionId}`,
                main: 'index.js',
                activationEvents: ['onCommand'],
                contributes: {
                    commands: []
                }
            };
            
            const manifestPath = path.join(extensionDir, 'extension.json');
            await fs.writeFile(manifestPath, JSON.stringify(manifest, null, 2), 'utf8');
            
            console.log(`Extension ${extensionId} installed successfully`);
            return { success: true, message: `Extension ${extensionId} installed` };
            
        } catch (error) {
            console.error('Error installing extension:', error);
            throw new Error(`Failed to install extension: ${error.message}`);
        }
    }

    async uninstallExtension(extensionId) {
        try {
            const extensionDir = path.join(process.cwd(), '.amazonq-ide', 'extensions', extensionId);
            await fs.rmdir(extensionDir, { recursive: true });
            
            console.log(`Extension ${extensionId} uninstalled successfully`);
            return { success: true, message: `Extension ${extensionId} uninstalled` };
            
        } catch (error) {
            console.error('Error uninstalling extension:', error);
            throw new Error(`Failed to uninstall extension: ${error.message}`);
        }
    }

    // Utility Methods
    async getFileInfo(filePath) {
        try {
            const stats = await fs.stat(filePath);
            const extension = path.extname(filePath);
            
            return {
                name: path.basename(filePath),
                path: filePath,
                size: stats.size,
                modified: stats.mtime,
                created: stats.birthtime,
                extension,
                language: this.getLanguageFromExtension(extension),
                mimeType: this.getMimeType(extension),
                isDirectory: stats.isDirectory(),
                isFile: stats.isFile()
            };
        } catch (error) {
            console.error('Error getting file info:', error);
            throw new Error(`Failed to get file info: ${error.message}`);
        }
    }

    async getDiskUsage(path) {
        try {
            const { stdout } = await execAsync(`du -sh "${path}"`);
            const usage = stdout.trim().split('\t')[0];
            return usage;
        } catch (error) {
            console.error('Error getting disk usage:', error);
            return 'Unknown';
        }
    }

    // Cleanup
    async cleanup() {
        // Close all file watchers
        for (const [path, watcher] of this.watchers) {
            watcher.close();
        }
        this.watchers.clear();
        
        console.log('File service cleanup completed');
    }
}

module.exports = FileService;
