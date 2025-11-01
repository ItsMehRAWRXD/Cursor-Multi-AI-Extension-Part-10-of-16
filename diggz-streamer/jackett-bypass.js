const axios = require('axios');

class JackettBypass {
    constructor() {
        this.jackettUrl = 'http://localhost:9117';
        this.apiKey = process.env.JACKETT_API_KEY || 'YOUR_API_KEY_HERE';
        this.indexers = ['1337x', 'rarbg', 'thepiratebay', 'kickasstorrents'];
    }

    async search(query, category = 'movies') {
        try {
            const response = await axios.get(`${this.jackettUrl}/api/v2.0/indexers/all/results`, {
                params: {
                    apikey: this.apiKey,
                    Query: query,
                    Category: category === 'movies' ? '2000' : '5000'
                },
                timeout: 10000
            });

            return response.data.Results.map(result => ({
                title: result.Title,
                size: result.Size,
                seeders: result.Seeders,
                magnet: result.MagnetUri,
                indexer: result.Tracker
            }));
        } catch (error) {
            console.log('Jackett unavailable, using fallback');
            return this.getFallbackResults(query);
        }
    }

    getFallbackResults(query) {
        return [
            {
                title: `${query} (2023) 1080p`,
                size: '2.1 GB',
                seeders: 150,
                magnet: 'magnet:?xt=urn:btih:sample',
                indexer: 'fallback'
            }
        ];
    }
}

module.exports = JackettBypass;