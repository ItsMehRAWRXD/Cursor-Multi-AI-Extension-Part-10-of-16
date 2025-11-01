class Logger {
    constructor(service = 'amazonq-ide') {
        this.service = service;
        this.logs = [];
    }

    log(level, message, meta = {}) {
        const entry = {
            timestamp: new Date().toISOString(),
            level,
            service: this.service,
            message,
            ...meta
        };

        this.logs.push(entry);
        
        if (this.logs.length > 1000) {
            this.logs.shift();
        }

        console[level === 'error' ? 'error' : 'log'](`[${level.toUpperCase()}] ${message}`, meta);
    }

    info(message, meta) {
        this.log('info', message, meta);
    }

    warn(message, meta) {
        this.log('warn', message, meta);
    }

    error(message, meta) {
        this.log('error', message, meta);
    }

    debug(message, meta) {
        this.log('debug', message, meta);
    }

    getLogs(level = null, limit = 100) {
        let filtered = this.logs;
        if (level) {
            filtered = this.logs.filter(log => log.level === level);
        }
        return filtered.slice(-limit);
    }

    async sendToCloudWatch(logGroupName = '/amazonq-ide/application') {
        if (typeof window !== 'undefined') return;
        
        const AWS = require('aws-sdk');
        const cloudwatchlogs = new AWS.CloudWatchLogs({ region: process.env.AWS_REGION || 'us-east-1' });
        
        const logStreamName = `${this.service}-${Date.now()}`;
        
        try {
            await cloudwatchlogs.createLogStream({
                logGroupName,
                logStreamName
            }).promise();

            const logEvents = this.logs.map(log => ({
                message: JSON.stringify(log),
                timestamp: new Date(log.timestamp).getTime()
            }));

            await cloudwatchlogs.putLogEvents({
                logGroupName,
                logStreamName,
                logEvents
            }).promise();

            this.logs = [];
        } catch (error) {
            console.error('Failed to send logs to CloudWatch:', error);
        }
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = Logger;
}
