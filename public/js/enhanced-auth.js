/**
 * Basma Center - Enhanced Auth Module
 * Improved authentication with better validation and feedback
 */

const EnhancedAuth = {
    /**
     * Enhanced registration with real-time validation
     */
    setupRegisterForm(formElement) {
        if (!formElement) return;

        const fullNameInput = formElement.querySelector('[name="fullName"]');
        const emailInput = formElement.querySelector('[name="email"]');
        const phoneInput = formElement.querySelector('[name="phone"]');
        const passwordInput = formElement.querySelector('[name="password"]');
        const confirmPasswordInput = formElement.querySelector('[name="confirmPassword"]');
        const submitBtn = formElement.querySelector('button[type="submit"]');

        // Setup real-time validation
        if (fullNameInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(fullNameInput, (value) => {
                if (!value || value.trim().length < 2) {
                    return 'Name must be at least 2 characters';
                }
                if (value.length > 100) {
                    return 'Name is too long';
                }
                return '';
            });
        }

        if (emailInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(emailInput, (value) => {
                if (!value) return 'Email is required';
                const re = /^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$/;
                if (!re.test(value)) {
                    return 'Please enter a valid email address';
                }
                return '';
            });
        }

        if (phoneInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(phoneInput, (value) => {
                if (!value) return ''; // Optional field
                const cleaned = value.replace(/[\s-]/g, '');
                if (!/^(\+20|0020|20)?[0-9]{10,11}$/.test(cleaned)) {
                    return 'Please enter a valid Egyptian phone number';
                }
                return '';
            });
        }

        if (passwordInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(passwordInput, (value) => {
                if (!value) return 'Password is required';
                if (value.length < 8) return 'Password must be at least 8 characters';
                if (!/[A-Z]/.test(value)) return 'Password must contain an uppercase letter';
                if (!/[a-z]/.test(value)) return 'Password must contain a lowercase letter';
                if (!/[0-9]/.test(value)) return 'Password must contain a number';
                if (!/[!@#$%^&*(),.?":{}|<>]/.test(value)) return 'Password must contain a special character';
                return '';
            });
        }

        if (confirmPasswordInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(confirmPasswordInput, (value) => {
                if (!value) return 'Please confirm your password';
                if (passwordInput && value !== passwordInput.value) {
                    return 'Passwords do not match';
                }
                return '';
            });
        }

        // Handle form submission
        formElement.addEventListener('submit', async (e) => {
            e.preventDefault();

            if (!submitBtn) return;

            // Validate all fields
            const fields = {
                fullName: fullNameInput?.value || '',
                email: emailInput?.value || '',
                phone: phoneInput?.value || '',
                password: passwordInput?.value || '',
                confirmPassword: confirmPasswordInput?.value || ''
            };

            const errors = {};
            
            if (!fields.fullName || fields.fullName.trim().length < 2) {
                errors.fullName = 'Name is required';
            }
            if (!fields.email) {
                errors.email = 'Email is required';
            }
            if (!fields.password) {
                errors.password = 'Password is required';
            }
            if (fields.password !== fields.confirmPassword) {
                errors.confirmPassword = 'Passwords do not match';
            }

            if (Object.keys(errors).length > 0 && typeof APIErrorHandler !== 'undefined') {
                APIErrorHandler.showFormErrors(formElement, errors);
                return;
            }

            // Submit
            try {
                if (typeof UIFeedback !== 'undefined') {
                    UIFeedback.setButtonLoading(submitBtn, true);
                }

                if (typeof API !== 'undefined') {
                    const result = await API.register(
                        fields.email,
                        fields.password,
                        fields.fullName,
                        fields.phone
                    );

                    if (typeof UIFeedback !== 'undefined') {
                        UIFeedback.success('Registration successful! Redirecting...');
                    }

                    setTimeout(() => {
                        window.location.href = '/dashboard.html';
                    }, 1000);
                }
            } catch (error) {
                if (typeof APIErrorHandler !== 'undefined') {
                    const validationErrors = APIErrorHandler.handleValidationError(error);
                    if (validationErrors) {
                        APIErrorHandler.showFormErrors(formElement, validationErrors);
                    } else {
                        APIErrorHandler.handle(error, { showToast: true });
                    }
                }
            } finally {
                if (typeof UIFeedback !== 'undefined') {
                    UIFeedback.setButtonLoading(submitBtn, false);
                }
            }
        });
    },

    /**
     * Enhanced login form
     */
    setupLoginForm(formElement) {
        if (!formElement) return;

        const emailInput = formElement.querySelector('[name="email"]');
        const passwordInput = formElement.querySelector('[name="password"]');
        const submitBtn = formElement.querySelector('button[type="submit"]');

        // Setup real-time validation
        if (emailInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(emailInput, (value) => {
                if (!value) return 'Email is required';
                const re = /^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$/;
                if (!re.test(value)) {
                    return 'Please enter a valid email address';
                }
                return '';
            });
        }

        if (passwordInput && typeof UIFeedback !== 'undefined') {
            UIFeedback.setupFieldValidation(passwordInput, (value) => {
                if (!value) return 'Password is required';
                return '';
            });
        }

        // Handle form submission
        formElement.addEventListener('submit', async (e) => {
            e.preventDefault();

            if (!submitBtn) return;

            try {
                if (typeof UIFeedback !== 'undefined') {
                    UIFeedback.setButtonLoading(submitBtn, true);
                }

                if (typeof API !== 'undefined') {
                    const result = await API.login(
                        emailInput?.value || '',
                        passwordInput?.value || ''
                    );

                    if (typeof UIFeedback !== 'undefined') {
                        UIFeedback.success('Login successful! Redirecting...');
                    }

                    setTimeout(() => {
                        window.location.href = '/dashboard.html';
                    }, 1000);
                }
            } catch (error) {
                if (typeof APIErrorHandler !== 'undefined') {
                    APIErrorHandler.handle(error, { showToast: true });
                }
            } finally {
                if (typeof UIFeedback !== 'undefined') {
                    UIFeedback.setButtonLoading(submitBtn, false);
                }
            }
        });
    },

    /**
     * Setup password visibility toggle to comply with CSP (no inline scripts)
     */
    setupPasswordToggle(toggleId, inputId) {
        const toggle = document.getElementById(toggleId);
        const input = document.getElementById(inputId);

        if (!toggle || !input) return;
        
        // Ensure input starts as password type
        if (input.getAttribute('type') !== 'password') {
            input.setAttribute('type', 'password');
        }

        toggle.addEventListener('click', (e) => {
            e.preventDefault();
            const isPassword = input.getAttribute('type') === 'password';
            const type = isPassword ? 'text' : 'password';
            input.setAttribute('type', type);

            // Update Icon
            if (isPassword) {
                toggle.innerHTML = `<svg width="20" height="20" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path d="M17.94 17.94A10.07 10.07 0 0 1 12 20c-7 0-11-8-11-8a18.45 18.45 0 0 1 5.06-5.94M9.9 4.24A9.12 9.12 0 0 1 12 4c7 0 11 8 11 8a18.5 18.5 0 0 1-2.16 3.19m-6.72-1.07a3 3 0 1 1-4.24-4.24"></path><line x1="1" y1="1" x2="23" y2="23"></line></svg>`;
                toggle.title = "Hide Password";
            } else {
                toggle.innerHTML = `<svg width="20" height="20" fill="none" stroke="currentColor" stroke-width="2" viewBox="0 0 24 24"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"></path><circle cx="12" cy="12" r="3"></circle></svg>`;
                toggle.title = "Show Password";
            }
        });
    }
};

// Initialize on page load
document.addEventListener('DOMContentLoaded', () => {
    const registerForm = document.querySelector('#registerForm');
    const loginForm = document.querySelector('#loginForm');

    if (registerForm) {
        EnhancedAuth.setupRegisterForm(registerForm);
    }

    if (loginForm) {
        EnhancedAuth.setupLoginForm(loginForm);
    }

    // Setup password toggle for password field (if exists)
    const passwordToggle = document.getElementById('passwordToggle');
    const passwordInput = document.getElementById('password');
    if (passwordToggle && passwordInput) {
        EnhancedAuth.setupPasswordToggle('passwordToggle', 'password');
    }
    
    // Setup password toggle for confirm password field (if exists)
    const confirmPasswordToggle = document.getElementById('confirmPasswordToggle');
    const confirmPasswordInput = document.getElementById('confirmPassword');
    if (confirmPasswordToggle && confirmPasswordInput) {
        EnhancedAuth.setupPasswordToggle('confirmPasswordToggle', 'confirmPassword');
    }
});

// Expose globally
window.EnhancedAuth = EnhancedAuth;
