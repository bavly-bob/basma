/**
 * Basma Center - Register Page Controller
 */
document.addEventListener('DOMContentLoaded', () => {
    // Redirect if already logged in
    if (typeof AuthStore !== 'undefined' && AuthStore.isAuthenticated()) {
        window.location.href = '/dashboard.html';
    }

    const passwordInput = document.getElementById('password');
    const strengthBar = document.getElementById('strengthBar');
    const reqLength = document.getElementById('req-length');
    const reqComplex = document.getElementById('req-complex');

    // Setup password toggles
    if (typeof EnhancedAuth !== 'undefined') {
        EnhancedAuth.setupPasswordToggle('passwordToggle', 'password');
        EnhancedAuth.setupPasswordToggle('confirmPasswordToggle', 'confirmPassword');
    }

    // Password strength logic
    if (passwordInput && strengthBar) {
        passwordInput.addEventListener('input', () => {
            const val = passwordInput.value;
            let strength = 0;

            if (val.length >= 8) {
                strength += 40;
                reqLength?.classList.add('met');
            } else {
                reqLength?.classList.remove('met');
            }

            const hasUpper = /[A-Z]/.test(val);
            const hasLower = /[a-z]/.test(val);
            const hasNumber = /[0-9]/.test(val);
            const hasSpecial = /[^A-Za-z0-9]/.test(val);

            let complexCount = [hasUpper, hasLower, hasNumber, hasSpecial].filter(Boolean).length;
            strength += (complexCount * 15);

            if (complexCount >= 3) {
                reqComplex?.classList.add('met');
            } else {
                reqComplex?.classList.remove('met');
            }

            strengthBar.style.width = strength + '%';

            if (strength < 40) strengthBar.style.backgroundColor = '#ef4444';
            else if (strength < 70) strengthBar.style.backgroundColor = '#fbbf24';
            else strengthBar.style.backgroundColor = '#16a34a';
        });
    }
});
