class BaseService {
    constructor(dependencies = {}) {
        this.logger = dependencies.logger || console;
        this.config = dependencies.config || {};
        this.eventEmitter = dependencies.eventEmitter;
    }

    emit(event, data) {
        if (this.eventEmitter) {
            this.eventEmitter.emit(event, data);
        }
    }

    log(level, message, meta = {}) {
        this.logger[level](`[${this.constructor.name}] ${message}`, meta);
    }

    async executeWithRetry(fn, retries = 3, delay = 1000) {
        for (let i = 0; i < retries; i++) {
            try {
                return await fn();
            } catch (error) {
                if (i === retries - 1) throw error;
                await this.sleep(delay * Math.pow(2, i));
            }
        }
    }

    sleep(ms) {
        return new Promise(resolve => setTimeout(resolve, ms));
    }
}

module.exports = BaseService;
