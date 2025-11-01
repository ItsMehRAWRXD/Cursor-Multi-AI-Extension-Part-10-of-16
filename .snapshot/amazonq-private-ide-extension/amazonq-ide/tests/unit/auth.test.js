const AuthManager = require('../../js/security/auth');

describe('AuthManager', () => {
    let authManager;

    beforeEach(() => {
        authManager = new AuthManager();
        localStorage.clear();
    });

    test('login stores token and user', async () => {
        global.fetch = jest.fn(() =>
            Promise.resolve({
                json: () => Promise.resolve({ token: 'test-token', user: { id: 1, name: 'Test' } })
            })
        );

        const result = await authManager.login({ username: 'test', password: 'pass' });
        expect(result.success).toBe(true);
        expect(authManager.token).toBe('test-token');
        expect(localStorage.getItem('auth_token')).toBe('test-token');
    });

    test('logout clears token and user', async () => {
        authManager.token = 'test-token';
        authManager.user = { id: 1 };
        localStorage.setItem('auth_token', 'test-token');

        await authManager.logout();
        expect(authManager.token).toBeNull();
        expect(authManager.user).toBeNull();
        expect(localStorage.getItem('auth_token')).toBeNull();
    });

    test('verifyToken returns false for missing token', async () => {
        const result = await authManager.verifyToken();
        expect(result).toBe(false);
    });

    test('getAuthHeader returns empty object when no token', () => {
        const header = authManager.getAuthHeader();
        expect(header).toEqual({});
    });

    test('getAuthHeader returns authorization header with token', () => {
        authManager.token = 'test-token';
        const header = authManager.getAuthHeader();
        expect(header).toEqual({ 'Authorization': 'Bearer test-token' });
    });
});
