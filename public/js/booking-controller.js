/**
 * Basma Center - Booking Page Controller
 */
document.addEventListener('DOMContentLoaded', () => {
    if (typeof AuthStore !== 'undefined' && !AuthStore.isAuthenticated()) {
        window.location.href = '/login.html?redirect=/booking.html' + window.location.search;
    }

    let selectedService = null;
    let bookingId = null;
    let stripe = null;
    let elements = null;

    // Check URL for pre-selected service
    const urlParams = new URLSearchParams(window.location.search);
    const preSelectedService = urlParams.get('service');

    async function init() {
        try {
            // Load services from API
            const response = await API.getServices();
            const services = response.services;

            // Render services
            const servicesList = document.getElementById('servicesList');
            if (servicesList) {
                servicesList.innerHTML = services.map(s => `
                    <div class="service-option ${preSelectedService === s.id ? 'selected' : ''}" data-id="${s.id}" data-price="${s.price}">
                        <h4>${s.name}</h4>
                        <div class="price">${s.price} EGP</div>
                    </div>
                `).join('');

                if (preSelectedService) {
                    selectedService = services.find(s => s.id === preSelectedService);
                    const toStep2 = document.getElementById('toStep2');
                    if (toStep2) toStep2.disabled = false;
                }

                // Service selection events
                document.querySelectorAll('.service-option').forEach(el => {
                    el.addEventListener('click', function () {
                        document.querySelectorAll('.service-option').forEach(e => e.classList.remove('selected'));
                        this.classList.add('selected');
                        selectedService = services.find(s => s.id === this.dataset.id);
                        document.getElementById('toStep2').disabled = false;
                    });
                });
            }
        } catch (error) {
            console.error('Failed to load services:', error);
            if (typeof UIFeedback !== 'undefined') {
                UIFeedback.error('Failed to load services. Please try again later.');
            }
        }
    }

    // Step navigation
    function showStep(stepNum) {
        document.querySelectorAll('.step-content').forEach(el => el.classList.remove('active'));
        document.querySelectorAll('.step').forEach(el => {
            el.classList.remove('active', 'completed');
            if (parseInt(el.dataset.step) < stepNum) el.classList.add('completed');
            if (parseInt(el.dataset.step) === stepNum) el.classList.add('active');
        });
        document.getElementById('step' + stepNum)?.classList.add('active');
    }

    function updateSummary() {
        const summaryBox = document.getElementById('summaryBox');
        if (summaryBox) {
            summaryBox.innerHTML = `
                <div class="summary-row"><span>Service:</span><span>${selectedService?.name || '-'}</span></div>
                <div class="summary-row summary-total"><span>Total:</span><span>${selectedService?.price || 0} EGP</span></div>
            `;
        }
    }

    // Event Listeners
    document.getElementById('toStep2')?.addEventListener('click', () => {
        const tomorrow = new Date();
        tomorrow.setDate(tomorrow.getDate() + 1);
        const bookingDate = document.getElementById('bookingDate');
        if (bookingDate) bookingDate.min = tomorrow.toISOString().slice(0, 16);

        updateSummary();
        showStep(2);
    });

    document.getElementById('backToStep1')?.addEventListener('click', () => showStep(1));
    document.getElementById('backToStep2')?.addEventListener('click', () => showStep(2));

    document.getElementById('toStep3')?.addEventListener('click', async () => {
        const dateValue = document.getElementById('bookingDate')?.value;
        if (!dateValue) {
            alert('Please select date and time');
            return;
        }

        try {
            const bookingDate = new Date(dateValue).toISOString();
            const notes = document.getElementById('notes')?.value || "";

            const bookingResult = await API.createBooking(selectedService.id, bookingDate, notes);
            bookingId = bookingResult.booking.id;

            const config = await API.getPaymentConfig();
            stripe = Stripe(config.publishableKey);

            const paymentResult = await API.createPaymentIntent(bookingId);
            elements = stripe.elements({ clientSecret: paymentResult.clientSecret });
            const paymentElement = elements.create('payment');
            paymentElement.mount('#paymentElement');

            showStep(3);
        } catch (error) {
            alert(error.message || 'An error occurred');
        }
    });

    document.getElementById('submitPayment')?.addEventListener('click', async () => {
        const btn = document.getElementById('submitPayment');
        if (!btn) return;

        btn.disabled = true;
        const payBtnText = document.getElementById('payBtnText');
        const paySpinner = document.getElementById('paySpinner');

        if (payBtnText) payBtnText.classList.add('hidden');
        if (paySpinner) paySpinner.classList.remove('hidden');

        try {
            const { error } = await stripe.confirmPayment({
                elements,
                confirmParams: { return_url: window.location.origin + '/dashboard.html' },
                redirect: 'if_required'
            });

            if (error) {
                const msg = document.getElementById('paymentMessage');
                if (msg) {
                    msg.textContent = error.message;
                    msg.classList.remove('hidden');
                    msg.classList.add('alert-error');
                }
            } else {
                document.querySelectorAll('.step-content').forEach(el => el.classList.remove('active'));
                document.getElementById('successStep')?.classList.add('active');
            }
        } catch (err) {
            alert('Payment error occurred');
        } finally {
            btn.disabled = false;
            if (payBtnText) payBtnText.classList.remove('hidden');
            if (paySpinner) paySpinner.classList.add('hidden');
        }
    });

    // Run init
    init();
});
