/**
 * Basma Center - API Client
 * Handles all API communications with CSRF protection
 */

const API_BASE = '/api';

// Store for authentication
const AuthStore = {
    token: localStorage.getItem('basma_token'),
    user: JSON.parse(localStorage.getItem('basma_user') || 'null'),
    csrfToken: null,
    
    setAuth(token, user) {
        this.token = token;
        this.user = user;
        localStorage.setItem('basma_token', token);
        localStorage.setItem('basma_user', JSON.stringify(user));
    },
    
    clearAuth() {
        this.token = null;
        this.user = null;
        this.csrfToken = null;
        localStorage.removeItem('basma_token');
        localStorage.removeItem('basma_user');
    },
    
    isAuthenticated() {
        return !!this.token;
    },
    
    getCSRFToken() {
        // Get from cookie
        const cookies = document.cookie.split(';');
        for (const cookie of cookies) {
            const [name, value] = cookie.trim().split('=');
            if (name === 'csrf_token') {
                return value;
            }
        }
        return this.csrfToken;
    }
};

/**
 * Make an API request
 */
async function apiRequest(endpoint, options = {}) {
    const url = `${API_BASE}${endpoint}`;
    
    const headers = {
        'Content-Type': 'application/json',
        ...options.headers
    };
    
    // Add auth token if available
    if (AuthStore.token) {
        headers['Authorization'] = `Bearer ${AuthStore.token}`;
    }
    
    // Add CSRF token for mutating requests
    if (['POST', 'PUT', 'DELETE', 'PATCH'].includes(options.method?.toUpperCase())) {
        const csrfToken = AuthStore.getCSRFToken();
        if (csrfToken) {
            headers['X-CSRF-Token'] = csrfToken;
        }
    }
    
    try {
        const response = await fetch(url, {
            ...options,
            headers,
            credentials: 'include' // Include cookies for CSRF
        });
        
        const data = await response.json();
        
        if (!response.ok) {
            throw new APIError(data.error || 'Request failed', response.status, data);
        }
        
        return data;
    } catch (error) {
        if (error instanceof APIError) {
            throw error;
        }
        throw new APIError('Network error', 0, { message: error.message });
    }
}

/**
 * Custom API Error
 */
class APIError extends Error {
    constructor(message, status, data) {
        super(message);
        this.name = 'APIError';
        this.status = status;
        this.data = data;
    }
}

// API Methods
const API = {
    // Auth
    async register(email, password, fullName, phone) {
        const data = await apiRequest('/auth/register', {
            method: 'POST',
            body: JSON.stringify({ email, password, fullName, phone })
        });
        AuthStore.setAuth(data.token, { id: data.userId, email });
        return data;
    },
    
    async login(email, password) {
        const data = await apiRequest('/auth/login', {
            method: 'POST',
            body: JSON.stringify({ email, password })
        });
        AuthStore.setAuth(data.token, data.user);
        return data;
    },
    
    async logout() {
        try {
            await apiRequest('/auth/logout', { method: 'POST' });
        } finally {
            AuthStore.clearAuth();
        }
    },
    
    async refreshToken() {
        const data = await apiRequest('/auth/refresh', { method: 'POST' });
        AuthStore.token = data.token;
        localStorage.setItem('basma_token', data.token);
        return data;
    },
    
    // User
    async getProfile() {
        return apiRequest('/users/profile');
    },
    
    async updateProfile(data) {
        return apiRequest('/users/profile', {
            method: 'PUT',
            body: JSON.stringify(data)
        });
    },
    
    async sendEmailVerification() {
        return apiRequest('/auth/send-email-verification', {
            method: 'POST'
        });
    },
    
    async verifyEmail(token) {
        return apiRequest('/auth/verify-email', {
            method: 'POST',
            body: JSON.stringify({ token })
        });
    },
    
    async sendPhoneVerification() {
        return apiRequest('/auth/send-phone-verification', {
            method: 'POST'
        });
    },
    
    async verifyPhone(code) {
        return apiRequest('/auth/verify-phone', {
            method: 'POST',
            body: JSON.stringify({ code })
        });
    },
    
    async changePassword(currentPassword, newPassword) {
        return apiRequest('/users/password', {
            method: 'PUT',
            body: JSON.stringify({ currentPassword, newPassword })
        });
    },
    
    // Services
    async getServices() {
        return apiRequest('/services');
    },
    
    // Bookings
    async getBookings(limit = 50, skip = 0) {
        return apiRequest(`/bookings?limit=${limit}&skip=${skip}`);
    },
    
    async createBooking(serviceType, bookingDate, notes = '') {
        return apiRequest('/bookings', {
            method: 'POST',
            body: JSON.stringify({ serviceType, bookingDate, notes })
        });
    },
    
    async getBooking(id) {
        return apiRequest(`/bookings/${id}`);
    },
    
    async updateBooking(id, data) {
        return apiRequest(`/bookings/${id}`, {
            method: 'PUT',
            body: JSON.stringify(data)
        });
    },
    
    async cancelBooking(id) {
        return apiRequest(`/bookings/${id}`, { method: 'DELETE' });
    },
    
    // Payments
    async getPaymentConfig() {
        return apiRequest('/payments/config');
    },
    
    async createPaymentIntent(bookingId) {
        return apiRequest('/payments/create-intent', {
            method: 'POST',
            body: JSON.stringify({ bookingId })
        });
    },
    
    async getPaymentHistory(limit = 50, skip = 0) {
        return apiRequest(`/payments/history?limit=${limit}&skip=${skip}`);
    },
    
    // Admin
    async getAllBookings(limit = 50, skip = 0, status = '') {
        let url = `/admin/bookings?limit=${limit}&skip=${skip}`;
        if (status) url += `&status=${status}`;
        return apiRequest(url);
    },
    
    async createInPersonBooking(data) {
        return apiRequest('/admin/bookings', {
            method: 'POST',
            body: JSON.stringify(data)
        });
    },
    
    async updateBookingStatus(id, status) {
        return apiRequest(`/admin/bookings/${id}/status`, {
            method: 'PUT',
            body: JSON.stringify({ status })
        });
    }
};

// Expose globally
window.API = API;
window.AuthStore = AuthStore;
window.APIError = APIError;
