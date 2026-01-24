/**
 * Basma Center - Auth Initialization
 * Handles redirection for login/register pages
 */
document.addEventListener('DOMContentLoaded', () => {
    // Redirect if already logged in
    if (typeof AuthStore !== 'undefined' && AuthStore.isAuthenticated()) {
        const redirect = new URLSearchParams(window.location.search).get('redirect') || '/dashboard.html';
        window.location.href = redirect;
    }
});
