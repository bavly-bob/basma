/**
 * Basma Center - Enhanced API Error Handler
 * Provides better error handling and user feedback
 */

const APIErrorHandler = {
    /**
     * Parse API error and show appropriate feedback
     */
    handle(error, options = {}) {
        const { 
            showToast = true, 
            showConsole = true,
            customMessages = {}
        } = options;

        if (showConsole) {
            console.error('API Error:', error);
        }

        // Default error messages
        const defaultMessages = {
            0: 'Network error. Please check your connection.',
            400: 'Invalid request. Please check your input.',
            401: 'Please log in to continue.',
            403: 'You do not have permission to perform this action.',
            404: 'Resource not found.',
            429: 'Too many requests. Please wait a moment and try again.',
            500: 'Server error. Please try again later.',
            503: 'Service unavailable. Please try again later.',
        };

        const messages = { ...defaultMessages, ...customMessages };
        const status = error.status || 0;
        const message = messages[status] || error.message || 'An error occurred';

        if (showToast && typeof UIFeedback !== 'undefined') {
            UIFeedback.error(message);
        }

        return {
            status,
            message,
            data: error.data || {}
        };
    },

    /**
     * Handle validation errors from API
     */
    handleValidationError(error) {
        if (error.data && error.data.errors) {
            return error.data.errors; // Return field errors
        }
        return null;
    },

    /**
     * Handle auth errors specifically
     */
    handleAuthError(error) {
        if (error.status === 401) {
            // Clear auth and redirect to login
            if (typeof AuthStore !== 'undefined') {
                AuthStore.clearAuth();
            }
            window.location.href = '/login.html';
            return true;
        }
        return false;
    },

    /**
     * Handle rate limiting
     */
    handleRateLimit(error, retryAfter = null) {
        const wait = retryAfter || 5;
        const message = `Too many requests. Please wait ${wait} seconds and try again.`;
        
        if (typeof UIFeedback !== 'undefined') {
            UIFeedback.warning(message, wait * 1000 + 1000);
        }

        return {
            shouldRetry: true,
            retryAfter: wait
        };
    },

    /**
     * Show validation errors on form
     */
    showFormErrors(formElement, validationErrors) {
        if (!formElement) return;

        // Clear existing errors
        formElement.querySelectorAll('.form-input').forEach(input => {
            if (typeof UIFeedback !== 'undefined') {
                UIFeedback.clearFieldState(input);
            }
        });

        // Show new errors
        for (const [fieldName, message] of Object.entries(validationErrors)) {
            const input = formElement.querySelector(`[name="${fieldName}"]`);
            if (input && typeof UIFeedback !== 'undefined') {
                UIFeedback.showFieldError(input, message);
            }
        }
    }
};

// Enhanced API request wrapper
const apiWithErrorHandling = async (fn, errorOptions = {}) => {
    try {
        return await fn();
    } catch (error) {
        const handled = APIErrorHandler.handle(error, errorOptions);
        throw error;
    }
};

// Expose globally
window.APIErrorHandler = APIErrorHandler;
window.apiWithErrorHandling = apiWithErrorHandling;
