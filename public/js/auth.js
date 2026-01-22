/**
 * Basma Center - Authentication UI Handler
 */

// Check authentication status and update UI
function checkAuth() {
    const navAuth = document.getElementById('navAuth');
    const navUser = document.getElementById('navUser');

    if (!navAuth || !navUser) return;

    if (AuthStore.isAuthenticated()) {
        navAuth.style.display = 'none';
        navUser.style.display = 'flex';
    } else {
        navAuth.style.display = 'flex';
        navUser.style.display = 'none';
    }
}

// Logout handler
document.addEventListener('DOMContentLoaded', function () {
    const logoutBtn = document.getElementById('logoutBtn');
    if (logoutBtn) {
        logoutBtn.addEventListener('click', async function () {
            try {
                await API.logout();
                window.location.href = '/';
            } catch (error) {
                console.error('Logout error:', error);
                // Clear anyway
                AuthStore.clearAuth();
                window.location.href = '/';
            }
        });
    }

    checkAuth();
});

// Require authentication for protected pages
function requireAuth() {
    if (!AuthStore.isAuthenticated()) {
        window.location.href = '/login.html?redirect=' + encodeURIComponent(window.location.pathname);
        return false;
    }
    return true;
}

// Redirect if already authenticated
function redirectIfAuth(destination = '/dashboard.html') {
    if (AuthStore.isAuthenticated()) {
        window.location.href = destination;
        return true;
    }
    return false;
}

// Expose globally
window.checkAuth = checkAuth;
window.requireAuth = requireAuth;
window.redirectIfAuth = redirectIfAuth;
