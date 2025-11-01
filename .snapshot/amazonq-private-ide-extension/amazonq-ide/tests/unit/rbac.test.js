const RBACManager = require('../../js/security/rbac');

describe('RBACManager', () => {
    let rbac;

    beforeEach(() => {
        rbac = new RBACManager();
    });

    test('setUserRole accepts valid role', () => {
        expect(rbac.setUserRole('admin')).toBe(true);
        expect(rbac.userRole).toBe('admin');
    });

    test('setUserRole rejects invalid role', () => {
        expect(rbac.setUserRole('invalid')).toBe(false);
        expect(rbac.userRole).toBeNull();
    });

    test('admin has all permissions', () => {
        rbac.setUserRole('admin');
        expect(rbac.hasPermission('read')).toBe(true);
        expect(rbac.hasPermission('write')).toBe(true);
        expect(rbac.hasPermission('delete')).toBe(true);
        expect(rbac.hasPermission('manage_users')).toBe(true);
    });

    test('viewer has only read permission', () => {
        rbac.setUserRole('viewer');
        expect(rbac.hasPermission('read')).toBe(true);
        expect(rbac.hasPermission('write')).toBe(false);
        expect(rbac.hasPermission('delete')).toBe(false);
    });

    test('canAccess checks resource permissions', () => {
        rbac.setUserRole('developer');
        expect(rbac.canAccess('files', 'read')).toBe(true);
        expect(rbac.canAccess('files', 'write')).toBe(true);
        expect(rbac.canAccess('users', 'write')).toBe(false);
    });
});
