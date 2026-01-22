/**
 * Basma Center - Input Validation
 * Client-side validation matching server-side rules
 */

const Validation = {
    // Email validation
    isValidEmail(email) {
        if (!email || email.length > 254) return false;
        const re = /^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$/;
        return re.test(email);
    },

    // Password validation
    isValidPassword(password) {
        if (!password || password.length < 8 || password.length > 128) return false;
        const hasUpper = /[A-Z]/.test(password);
        const hasLower = /[a-z]/.test(password);
        const hasDigit = /[0-9]/.test(password);
        const hasSpecial = /[!@#$%^&*(),.?":{}|<>]/.test(password);
        return hasUpper && hasLower && hasDigit && hasSpecial;
    },

    getPasswordFeedback(password) {
        if (!password || password.length < 8) {
            return 'كلمة المرور يجب أن تكون 8 أحرف على الأقل';
        }
        if (!/[A-Z]/.test(password)) {
            return 'يجب أن تحتوي على حرف كبير واحد على الأقل';
        }
        if (!/[a-z]/.test(password)) {
            return 'يجب أن تحتوي على حرف صغير واحد على الأقل';
        }
        if (!/[0-9]/.test(password)) {
            return 'يجب أن تحتوي على رقم واحد على الأقل';
        }
        if (!/[!@#$%^&*(),.?":{}|<>]/.test(password)) {
            return 'يجب أن تحتوي على رمز خاص واحد على الأقل';
        }
        return '';
    },

    // Phone validation (Egyptian)
    isValidPhone(phone) {
        if (!phone) return true; // Optional
        const cleaned = phone.replace(/[\s-]/g, '');
        return /^(\+20|0020|20)?[0-9]{10,11}$/.test(cleaned);
    },

    // Name validation
    isValidFullName(name) {
        if (!name || name.length > 100) return false;
        return name.trim().length >= 2;
    },

    // Escape HTML to prevent XSS
    escapeHTML(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    },

    // Sanitize input
    sanitize(input, maxLength = 1000) {
        if (!input) return '';
        return input.trim().substring(0, maxLength);
    }
};

// Form validation helper
function validateForm(form, rules) {
    const errors = {};

    for (const [field, validators] of Object.entries(rules)) {
        const input = form.querySelector(`[name="${field}"]`);
        if (!input) continue;

        const value = input.value;

        for (const validator of validators) {
            const error = validator(value);
            if (error) {
                errors[field] = error;
                break;
            }
        }
    }

    return errors;
}

// Show form errors
function showFormErrors(form, errors) {
    // Clear previous errors
    form.querySelectorAll('.form-error').forEach(el => el.remove());
    form.querySelectorAll('.form-input.error').forEach(el => el.classList.remove('error'));

    for (const [field, message] of Object.entries(errors)) {
        const input = form.querySelector(`[name="${field}"]`);
        if (input) {
            input.classList.add('error');
            const errorEl = document.createElement('div');
            errorEl.className = 'form-error';
            errorEl.textContent = message;
            input.parentNode.appendChild(errorEl);
        }
    }
}

// Expose globally
window.Validation = Validation;
window.validateForm = validateForm;
window.showFormErrors = showFormErrors;
