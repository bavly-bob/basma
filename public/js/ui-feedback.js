/**
 * Basma Center - UI Feedback System
 * Handles loading states, error messages, success messages, and notifications
 */

const UIFeedback = {
    /**
     * Show a toast notification
     */
    showToast(message, type = 'info', duration = 3000) {
        const icons = {
            success: '✅',
            error: '❌',
            warning: '⚠️',
            info: 'ℹ️'
        };

        const toast = document.createElement('div');
        toast.className = `toast toast-${type}`;
        toast.innerHTML = `
            <span class="toast-icon">${icons[type] || 'ℹ️'}</span>
            <span class="toast-message">${message}</span>
            <button class="toast-close">✕</button>
        `;

        document.body.appendChild(toast);

        const closeBtn = toast.querySelector('.toast-close');

        const closeToast = () => {
            toast.style.animation = 'slideOut 0.3s ease-in forwards';
            setTimeout(() => toast.remove(), 300);
        };

        closeBtn.addEventListener('click', closeToast);

        if (duration > 0) {
            setTimeout(closeToast, duration);
        }

        return toast;
    },

    /**
     * Show error toast
     */
    error(message, duration = 4000) {
        return this.showToast(message, 'error', duration);
    },

    /**
     * Show success toast
     */
    success(message, duration = 3000) {
        return this.showToast(message, 'success', duration);
    },

    /**
     * Show warning toast
     */
    warning(message, duration = 3000) {
        return this.showToast(message, 'warning', duration);
    },

    /**
     * Show info toast
     */
    info(message, duration = 3000) {
        return this.showToast(message, 'info', duration);
    },

    /**
     * Show loading overlay
     */
    showLoading(message = 'Loading...') {
        // Remove existing loading overlay
        const existing = document.querySelector('.loading-overlay');
        if (existing) existing.remove();

        const overlay = document.createElement('div');
        overlay.className = 'loading-overlay';
        overlay.id = 'loading-overlay';
        overlay.innerHTML = `
            <div class="loading-spinner">
                <div class="spinner"></div>
                <p>${message}</p>
            </div>
        `;

        document.body.appendChild(overlay);
        return overlay;
    },

    /**
     * Hide loading overlay
     */
    hideLoading() {
        const overlay = document.querySelector('.loading-overlay');
        if (overlay) {
            overlay.style.animation = 'fadeOut 0.2s ease-in-out';
            setTimeout(() => overlay.remove(), 200);
        }
    },

    /**
     * Set button loading state
     */
    setButtonLoading(button, isLoading = true) {
        if (isLoading) {
            button.setAttribute('data-loading', 'true');
            button.disabled = true;
        } else {
            button.removeAttribute('data-loading');
            button.disabled = false;
        }
    },

    /**
     * Show field error
     */
    showFieldError(input, message) {
        input.classList.add('error');
        input.classList.remove('success');

        // Remove existing error message
        const existing = input.parentElement.querySelector('.form-error');
        if (existing) existing.remove();

        const errorEl = document.createElement('div');
        errorEl.className = 'form-error';
        errorEl.textContent = message;
        input.parentElement.appendChild(errorEl);
    },

    /**
     * Show field success
     */
    showFieldSuccess(input) {
        input.classList.remove('error');
        input.classList.add('success');

        // Remove error message
        const errorEl = input.parentElement.querySelector('.form-error');
        if (errorEl) errorEl.remove();

        const successEl = document.createElement('div');
        successEl.className = 'form-success';
        successEl.textContent = 'Looks good!';
        input.parentElement.appendChild(successEl);
    },

    /**
     * Clear field state
     */
    clearFieldState(input) {
        input.classList.remove('error', 'success');

        const errorEl = input.parentElement.querySelector('.form-error');
        if (errorEl) errorEl.remove();

        const successEl = input.parentElement.querySelector('.form-success');
        if (successEl) successEl.remove();
    },

    /**
     * Display form errors
     */
    showFormErrors(form, errors) {
        // Clear all previous error states
        form.querySelectorAll('.form-input').forEach(input => {
            this.clearFieldState(input);
        });

        // Show new errors
        for (const [fieldName, message] of Object.entries(errors)) {
            const input = form.querySelector(`[name="${fieldName}"]`);
            if (input) {
                this.showFieldError(input, message);
            }
        }
    },

    /**
     * Setup real-time field validation
     */
    setupFieldValidation(input, validatorFn) {
        input.addEventListener('blur', () => {
            const error = validatorFn(input.value);
            if (error) {
                this.showFieldError(input, error);
            } else {
                this.showFieldSuccess(input);
            }
        });

        input.addEventListener('input', () => {
            const error = validatorFn(input.value);
            if (!error && input.classList.contains('error')) {
                this.clearFieldState(input);
            }
        });
    },

    /**
     * Show confirmation dialog
     */
    showConfirm(message, onConfirm, onCancel = null) {
        return new Promise((resolve) => {
            const dialog = document.createElement('div');
            dialog.className = 'loading-overlay';
            dialog.style.animation = 'fadeIn 0.2s ease-in-out';
            dialog.innerHTML = `
                <div class="loading-spinner" style="max-width: 400px; text-align: center;">
                    <p style="margin: 0 0 1.5rem 0; font-size: 1rem; color: var(--slate-700);">${message}</p>
                    <div style="display: flex; gap: 1rem; justify-content: center;">
                        <button class="btn btn-secondary" style="flex: 1;">Cancel</button>
                        <button class="btn btn-primary" style="flex: 1;">Confirm</button>
                    </div>
                </div>
            `;

            const cancelBtn = dialog.querySelector('.btn-secondary');
            const confirmBtn = dialog.querySelector('.btn-primary');

            cancelBtn.addEventListener('click', () => {
                dialog.remove();
                if (onCancel) onCancel();
                resolve(false);
            });

            confirmBtn.addEventListener('click', () => {
                dialog.remove();
                onConfirm();
                resolve(true);
            });

            document.body.appendChild(dialog);
        });
    },

    /**
     * Disable all form inputs
     */
    disableForm(form) {
        form.querySelectorAll('input, select, textarea, button').forEach(el => {
            el.disabled = true;
        });
    },

    /**
     * Enable all form inputs
     */
    enableForm(form) {
        form.querySelectorAll('input, select, textarea, button').forEach(el => {
            el.disabled = false;
        });
    }
};

// Expose globally
window.UIFeedback = UIFeedback;
