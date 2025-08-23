// Dashboard JavaScript functionality
class HealthDashboard {
    constructor() {
        this.socket = null;
        this.charts = {};
        this.devices = new Map();
        this.alerts = [];
        this.currentUser = null;
        this.refreshInterval = null;
        this.map = null;
        
        this.init();
    }

    async init() {
        try {
            // Check authentication
            await this.checkAuth();
            
            // Initialize Socket.io connection
            this.initSocket();
            
            // Initialize dashboard components
            this.initCharts();
            this.initMap();
            this.initEventListeners();
            
            // Load initial data
            await this.loadDevices();
            await this.loadAlerts();
            
            // Start auto-refresh
            this.startAutoRefresh();
            
            console.log('Dashboard initialized successfully');
        } catch (error) {
            console.error('Dashboard initialization error:', error);
            this.showError('Failed to initialize dashboard');
        }
    }

    async checkAuth() {
        const token = localStorage.getItem('authToken');
        if (!token) {
            window.location.href = '/login.html';
            return;
        }

        try {
            const response = await fetch('/api/auth/verify', {
                method: 'GET',
                headers: {
                    'Authorization': `Bearer ${token}`,
                    'Content-Type': 'application/json'
                }
            });

            if (response.status === 401) {
                localStorage.removeItem('authToken');
                window.location.href = '/login.html';
                return;
            }

            const data = await response.json();
            this.currentUser = data.user;
            
            // Update user info in dashboard
            document.getElementById('userName').textContent = 
                this.currentUser.fullName || this.currentUser.username;
        } catch (error) {
            console.error('Auth verification error:', error);
            window.location.href = '/login.html';
        }
    }

    initSocket() {
        this.socket = io({
            auth: {
                token: localStorage.getItem('authToken')
            }
        });

        this.socket.on('connect', () => {
            console.log('Socket connected:', this.socket.id);
            this.updateConnectionStatus(true);
        });

        this.socket.on('disconnect', () => {
            console.log('Socket disconnected');
            this.updateConnectionStatus(false);
        });

        this.socket.on('sensor-data', (data) => {
            this.handleNewSensorData(data);
        });

        this.socket.on('device-status', (data) => {
            this.updateDeviceStatus(data);
        });

        this.socket.on('new-alert', (alert) => {
            this.handleNewAlert(alert);
        });

        this.socket.on('alert-updated', (update) => {
            this.handleAlertUpdate(update);
        });

        this.socket.on('error', (error) => {
            console.error('Socket error:', error);
            this.showError('Real-time connection error');
        });
    }

    initCharts() {
        // Heart Rate Chart
        const heartRateCtx = document.getElementById('heartRateChart').getContext('2d');
        this.charts.heartRate = new Chart(heartRateCtx, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'Heart Rate (BPM)',
                    data: [],
                    borderColor: '#ff6b6b',
                    backgroundColor: 'rgba(255, 107, 107, 0.1)',
                    fill: true,
                    tension: 0.4
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    y: {
                        beginAtZero: false,
                        min: 40,
                        max: 200,
                        ticks: {
                            color: '#666'
                        }
                    },
                    x: {
                        ticks: {
                            color: '#666',
                            maxTicksLimit: 10
                        }
                    }
                },
                plugins: {
                    legend: {
                        labels: {
                            color: '#333'
                        }
                    }
                }
            }
        });

        // Temperature Chart
        const temperatureCtx = document.getElementById('temperatureChart').getContext('2d');
        this.charts.temperature = new Chart(temperatureCtx, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'Temperature (°C)',
                    data: [],
                    borderColor: '#4ecdc4',
                    backgroundColor: 'rgba(78, 205, 196, 0.1)',
                    fill: true,
                    tension: 0.4
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    y: {
                        beginAtZero: false,
                        min: 35,
                        max: 42,
                        ticks: {
                            color: '#666'
                        }
                    },
                    x: {
                        ticks: {
                            color: '#666',
                            maxTicksLimit: 10
                        }
                    }
                },
                plugins: {
                    legend: {
                        labels: {
                            color: '#333'
                        }
                    }
                }
            }
        });

        // SpO2 Chart
        const spo2Ctx = document.getElementById('spo2Chart').getContext('2d');
        this.charts.spo2 = new Chart(spo2Ctx, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'SpO2 (%)',
                    data: [],
                    borderColor: '#45b7d1',
                    backgroundColor: 'rgba(69, 183, 209, 0.1)',
                    fill: true,
                    tension: 0.4
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    y: {
                        beginAtZero: false,
                        min: 85,
                        max: 100,
                        ticks: {
                            color: '#666'
                        }
                    },
                    x: {
                        ticks: {
                            color: '#666',
                            maxTicksLimit: 10
                        }
                    }
                },
                plugins: {
                    legend: {
                        labels: {
                            color: '#333'
                        }
                    }
                }
            }
        });
    }

    initMap() {
        // Initialize Leaflet map
        this.map = L.map('locationMap').setView([21.1458, 79.0882], 13); // Default to Nagpur

        L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
            attribution: '© OpenStreetMap contributors'
        }).addTo(this.map);

        // Device markers storage
        this.deviceMarkers = new Map();
    }

    initEventListeners() {
        // Logout button
        document.getElementById('logoutBtn').addEventListener('click', () => {
            this.logout();
        });

        // Refresh button
        document.getElementById('refreshBtn').addEventListener('click', () => {
            this.refreshData();
        });

        // Alert actions
        document.addEventListener('click', (e) => {
            if (e.target.classList.contains('acknowledge-btn')) {
                const alertId = e.target.dataset.alertId;
                this.acknowledgeAlert(alertId);
            } else if (e.target.classList.contains('resolve-btn')) {
                const alertId = e.target.dataset.alertId;
                this.resolveAlert(alertId);
            }
        });

        // Device selection
        document.addEventListener('change', (e) => {
            if (e.target.id === 'deviceSelect') {
                this.switchDevice(e.target.value);
            }
        });

        // Time range selection
        document.addEventListener('change', (e) => {
            if (e.target.id === 'timeRange') {
                this.updateTimeRange(e.target.value);
            }
        });
    }

    async loadDevices() {
        try {
            const response = await this.apiCall('/api/devices');
            const devices = response.devices;
            
            this.devices.clear();
            devices.forEach(device => {
                this.devices.set(device.deviceId, device);
            });

            this.updateDeviceList();
            this.updateDeviceSelect();
            
            // Select first device by default
            if (devices.length > 0) {
                this.switchDevice(devices[0].deviceId);
            }
        } catch (error) {
            console.error('Failed to load devices:', error);
            this.showError('Failed to load devices');
        }
    }

    async loadAlerts() {
        try {
            const response = await this.apiCall('/api/alerts?limit=20');
            this.alerts = response.alerts;
            this.updateAlertsList();
            this.updateAlertsCount();
        } catch (error) {
            console.error('Failed to load alerts:', error);
            this.showError('Failed to load alerts');
        }
    }

    async switchDevice(deviceId) {
        if (!deviceId || !this.devices.has(deviceId)) return;

        try {
            const device = this.devices.get(deviceId);
            
            // Update device info
            this.updateCurrentDeviceInfo(device);
            
            // Load recent sensor data
            await this.loadSensorData(deviceId);
            
            // Update map if device has location
            if (device.location && device.location.latitude && device.location.longitude) {
                this.updateDeviceLocation(device);
            }
            
        } catch (error) {
            console.error('Failed to switch device:', error);
            this.showError('Failed to load device data');
        }
    }

    async loadSensorData(deviceId, timeRange = '1h') {
        try {
            const response = await this.apiCall(
                `/api/data/device/${deviceId}/recent?timeRange=${timeRange}&limit=50`
            );
            
            const sensorData = response.data;
            this.updateCharts(sensorData);
            this.updateVitalSigns(sensorData[sensorData.length - 1]); // Latest reading
            
        } catch (error) {
            console.error('Failed to load sensor data:', error);
            this.showError('Failed to load sensor data');
        }
    }

    updateCharts(sensorData) {
        if (!sensorData || sensorData.length === 0) return;

        // Prepare data for charts
        const timestamps = sensorData.map(d => 
            new Date(d.timestamp).toLocaleTimeString()
        );
        
        const heartRateData = sensorData.map(d => d.heartRate).filter(v => v !== null);
        const temperatureData = sensorData.map(d => d.temperature).filter(v => v !== null);
        const spo2Data = sensorData.map(d => d.spo2).filter(v => v !== null);

        // Update Heart Rate Chart
        if (heartRateData.length > 0) {
            this.charts.heartRate.data.labels = timestamps.slice(-heartRateData.length);
            this.charts.heartRate.data.datasets[0].data = heartRateData;
            this.charts.heartRate.update();
        }

        // Update Temperature Chart
        if (temperatureData.length > 0) {
            this.charts.temperature.data.labels = timestamps.slice(-temperatureData.length);
            this.charts.temperature.data.datasets[0].data = temperatureData;
            this.charts.temperature.update();
        }

        // Update SpO2 Chart
        if (spo2Data.length > 0) {
            this.charts.spo2.data.labels = timestamps.slice(-spo2Data.length);
            this.charts.spo2.data.datasets[0].data = spo2Data;
            this.charts.spo2.update();
        }
    }

    updateVitalSigns(latestData) {
        if (!latestData) return;

        // Update vital signs display
        document.getElementById('currentHeartRate').textContent = 
            latestData.heartRate ? `${latestData.heartRate} BPM` : '--';
        document.getElementById('currentTemperature').textContent = 
            latestData.temperature ? `${latestData.temperature}°C` : '--';
        document.getElementById('currentSpO2').textContent = 
            latestData.spo2 ? `${latestData.spo2}%` : '--';

        // Update status indicators based on values
        this.updateVitalSignStatus('heartRate', latestData.heartRate, { min: 60, max: 100 });
        this.updateVitalSignStatus('temperature', latestData.temperature, { min: 36, max: 37.5 });
        this.updateVitalSignStatus('spo2', latestData.spo2, { min: 95, max: 100 });
    }

    updateVitalSignStatus(type, value, range) {
        const statusElement = document.getElementById(`${type}Status`);
        if (!statusElement || value === null || value === undefined) return;

        statusElement.className = 'vital-status ';
        if (value < range.min || value > range.max) {
            statusElement.className += 'status-warning';
            statusElement.textContent = 'Abnormal';
        } else {
            statusElement.className += 'status-normal';
            statusElement.textContent = 'Normal';
        }
    }

    updateDeviceList() {
        const deviceList = document.getElementById('deviceList');
        deviceList.innerHTML = '';

        this.devices.forEach(device => {
            const deviceItem = document.createElement('div');
            deviceItem.className = 'device-item';
            deviceItem.innerHTML = `
                <div class="device-info">
                    <h4>${device.name}</h4>
                    <p>ID: ${device.deviceId}</p>
                    <span class="device-status status-${device.isOnline ? 'online' : 'offline'}">
                        ${device.isOnline ? 'Online' : 'Offline'}
                    </span>
                </div>
                <div class="device-actions">
                    <button onclick="dashboard.switchDevice('${device.deviceId}')" class="btn btn-primary btn-sm">
                        View
                    </button>
                </div>
            `;
            deviceList.appendChild(deviceItem);
        });
    }

    updateDeviceSelect() {
        const deviceSelect = document.getElementById('deviceSelect');
        deviceSelect.innerHTML = '<option value="">Select a device</option>';

        this.devices.forEach(device => {
            const option = document.createElement('option');
            option.value = device.deviceId;
            option.textContent = `${device.name} (${device.deviceId})`;
            deviceSelect.appendChild(option);
        });
    }

    updateCurrentDeviceInfo(device) {
        document.getElementById('currentDeviceName').textContent = device.name;
        document.getElementById('currentDeviceId').textContent = device.deviceId;
        document.getElementById('currentDeviceStatus').textContent = 
            device.isOnline ? 'Online' : 'Offline';
        document.getElementById('currentDeviceStatus').className = 
            `device-status status-${device.isOnline ? 'online' : 'offline'}`;
        
        if (device.lastSeen) {
            document.getElementById('lastSeen').textContent = 
                new Date(device.lastSeen).toLocaleString();
        }
    }

    updateDeviceLocation(device) {
        const { latitude, longitude } = device.location;
        
        // Update map center
        this.map.setView([latitude, longitude], 15);
        
        // Remove existing marker for this device
        if (this.deviceMarkers.has(device.deviceId)) {
            this.map.removeLayer(this.deviceMarkers.get(device.deviceId));
        }
        
        // Add new marker
        const marker = L.marker([latitude, longitude])
            .addTo(this.map)
            .bindPopup(`
                <strong>${device.name}</strong><br>
                Device ID: ${device.deviceId}<br>
                Status: ${device.isOnline ? 'Online' : 'Offline'}<br>
                Last Update: ${new Date(device.location.timestamp).toLocaleString()}
            `);
        
        this.deviceMarkers.set(device.deviceId, marker);
    }

    updateAlertsList() {
        const alertsList = document.getElementById('alertsList');
        alertsList.innerHTML = '';

        if (this.alerts.length === 0) {
            alertsList.innerHTML = '<p class="no-alerts">No recent alerts</p>';
            return;
        }

        this.alerts.forEach(alert => {
            const alertItem = document.createElement('div');
            alertItem.className = `alert-item alert-${alert.severity} alert-${alert.status}`;
            alertItem.innerHTML = `
                <div class="alert-header">
                    <span class="alert-type">${this.capitalizeFirst(alert.type)}</span>
                    <span class="alert-severity severity-${alert.severity}">${alert.severity}</span>
                    <span class="alert-time">${new Date(alert.createdAt).toLocaleString()}</span>
                </div>
                <div class="alert-message">${alert.message}</div>
                <div class="alert-device">Device: ${alert.deviceId}</div>
                <div class="alert-actions">
                    ${alert.status === 'active' ? `
                        <button class="btn btn-sm btn-warning acknowledge-btn" data-alert-id="${alert._id}">
                            Acknowledge
                        </button>
                        <button class="btn btn-sm btn-success resolve-btn" data-alert-id="${alert._id}">
                            Resolve
                        </button>
                    ` : `
                        <span class="alert-status-badge status-${alert.status}">
                            ${this.capitalizeFirst(alert.status)}
                        </span>
                    `}
                </div>
            `;
            alertsList.appendChild(alertItem);
        });
    }

    updateAlertsCount() {
        const activeAlerts = this.alerts.filter(a => a.status === 'active').length;
        document.getElementById('activeAlertsCount').textContent = activeAlerts;
        
        // Update notification badge
        const badge = document.getElementById('alertsBadge');
        if (activeAlerts > 0) {
            badge.textContent = activeAlerts;
            badge.style.display = 'inline-block';
        } else {
            badge.style.display = 'none';
        }
    }

    handleNewSensorData(data) {
        // Update real-time data if it's for the currently selected device
        const selectedDevice = document.getElementById('deviceSelect').value;
        if (data.deviceId === selectedDevice) {
            // Add new data point to charts
            this.addDataPoint(data);
            
            // Update vital signs
            this.updateVitalSigns(data);
        }
        
        // Update device status
        if (this.devices.has(data.deviceId)) {
            const device = this.devices.get(data.deviceId);
            device.lastSeen = data.timestamp;
            device.isOnline = true;
            this.updateDeviceList();
        }
    }

    addDataPoint(data) {
        const timestamp = new Date(data.timestamp).toLocaleTimeString();
        
        // Add to heart rate chart
        if (data.heartRate) {
            this.charts.heartRate.data.labels.push(timestamp);
            this.charts.heartRate.data.datasets[0].data.push(data.heartRate);
            
            // Keep only last 20 points
            if (this.charts.heartRate.data.labels.length > 20) {
                this.charts.heartRate.data.labels.shift();
                this.charts.heartRate.data.datasets[0].data.shift();
            }
            this.charts.heartRate.update();
        }
        
        // Add to temperature chart
        if (data.temperature) {
            this.charts.temperature.data.labels.push(timestamp);
            this.charts.temperature.data.datasets[0].data.push(data.temperature);
            
            if (this.charts.temperature.data.labels.length > 20) {
                this.charts.temperature.data.labels.shift();
                this.charts.temperature.data.datasets[0].data.shift();
            }
            this.charts.temperature.update();
        }
        
        // Add to SpO2 chart
        if (data.spo2) {
            this.charts.spo2.data.labels.push(timestamp);
            this.charts.spo2.data.datasets[0].data.push(data.spo2);
            
            if (this.charts.spo2.data.labels.length > 20) {
                this.charts.spo2.data.labels.shift();
                this.charts.spo2.data.datasets[0].data.shift();
            }
            this.charts.spo2.update();
        }
    }

    updateDeviceStatus(data) {
        if (this.devices.has(data.deviceId)) {
            const device = this.devices.get(data.deviceId);
            device.isOnline = data.isOnline;
            device.lastSeen = data.lastSeen;
            
            if (data.location) {
                device.location = data.location;
            }
            
            this.updateDeviceList();
            
            // Update current device info if it's the selected one
            const selectedDevice = document.getElementById('deviceSelect').value;
            if (data.deviceId === selectedDevice) {
                this.updateCurrentDeviceInfo(device);
                if (data.location) {
                    this.updateDeviceLocation(device);
                }
            }
        }
    }

    handleNewAlert(alert) {
        // Add to alerts list
        this.alerts.unshift(alert);
        
        // Keep only recent alerts
        if (this.alerts.length > 50) {
            this.alerts = this.alerts.slice(0, 50);
        }
        
        this.updateAlertsList();
        this.updateAlertsCount();
        
        // Show notification for critical alerts
        if (alert.severity === 'critical' || alert.severity === 'emergency') {
            this.showNotification(`${alert.severity.toUpperCase()}: ${alert.message}`, 'error');
        }
    }

    handleAlertUpdate(update) {
        const alertIndex = this.alerts.findIndex(a => a._id === update.alertId);
        if (alertIndex !== -1) {
            this.alerts[alertIndex].status = update.status;
            if (update.acknowledgedBy) {
                this.alerts[alertIndex].acknowledgedBy = update.acknowledgedBy;
            }
            if (update.resolvedBy) {
                this.alerts[alertIndex].resolvedBy = update.resolvedBy;
            }
            
            this.updateAlertsList();
            this.updateAlertsCount();
        }
    }

    async acknowledgeAlert(alertId) {
        try {
            await this.apiCall(`/api/alerts/${alertId}/acknowledge`, {
                method: 'PUT',
                body: JSON.stringify({ notes: 'Acknowledged via dashboard' })
            });
            
            this.showNotification('Alert acknowledged', 'success');
        } catch (error) {
            console.error('Failed to acknowledge alert:', error);
            this.showError('Failed to acknowledge alert');
        }
    }

    async resolveAlert(alertId) {
        try {
            await this.apiCall(`/api/alerts/${alertId}/resolve`, {
                method: 'PUT',
                body: JSON.stringify({ notes: 'Resolved via dashboard' })
            });
            
            this.showNotification('Alert resolved', 'success');
        } catch (error) {
            console.error('Failed to resolve alert:', error);
            this.showError('Failed to resolve alert');
        }
    }

    updateTimeRange(range) {
        const selectedDevice = document.getElementById('deviceSelect').value;
        if (selectedDevice) {
            this.loadSensorData(selectedDevice, range);
        }
    }

    async refreshData() {
        this.showNotification('Refreshing data...', 'info');
        try {
            await Promise.all([
                this.loadDevices(),
                this.loadAlerts()
            ]);
            
            const selectedDevice = document.getElementById('deviceSelect').value;
            if (selectedDevice) {
                await this.loadSensorData(selectedDevice);
            }
            
            this.showNotification('Data refreshed', 'success');
        } catch (error) {
            console.error('Refresh failed:', error);
            this.showError('Failed to refresh data');
        }
    }

    startAutoRefresh() {
        // Refresh data every 30 seconds
        this.refreshInterval = setInterval(() => {
            const selectedDevice = document.getElementById('deviceSelect').value;
            if (selectedDevice) {
                this.loadSensorData(selectedDevice);
            }
        }, 30000);
    }

    stopAutoRefresh() {
        if (this.refreshInterval) {
            clearInterval(this.refreshInterval);
            this.refreshInterval = null;
        }
    }

    updateConnectionStatus(connected) {
        const statusElement = document.getElementById('connectionStatus');
        statusElement.textContent = connected ? 'Connected' : 'Disconnected';
        statusElement.className = `connection-status ${connected ? 'connected' : 'disconnected'}`;
    }

    async apiCall(endpoint, options = {}) {
        const token = localStorage.getItem('authToken');
        if (!token) {
            throw new Error('No authentication token');
        }

        const defaultOptions = {
            method: 'GET',
            headers: {
                'Authorization': `Bearer ${token}`,
                'Content-Type': 'application/json'
            }
        };

        const response = await fetch(endpoint, { ...defaultOptions, ...options });
        
        if (response.status === 401) {
            localStorage.removeItem('authToken');
            window.location.href = '/login.html';
            throw new Error('Authentication failed');
        }

        if (!response.ok) {
            const errorData = await response.json().catch(() => ({}));
            throw new Error(errorData.error?.message || `HTTP ${response.status}`);
        }

        return await response.json();
    }

    showNotification(message, type = 'info') {
        // Create notification element
        const notification = document.createElement('div');
        notification.className = `notification notification-${type}`;
        notification.textContent = message;
        
        // Add to page
        document.body.appendChild(notification);
        
        // Show with animation
        setTimeout(() => notification.classList.add('show'), 100);
        
        // Auto-remove after 3 seconds
        setTimeout(() => {
            notification.classList.remove('show');
            setTimeout(() => document.body.removeChild(notification), 300);
        }, 3000);
    }

    showError(message) {
        this.showNotification(message, 'error');
    }

    capitalizeFirst(str) {
        return str.charAt(0).toUpperCase() + str.slice(1);
    }

    logout() {
        localStorage.removeItem('authToken');
        if (this.socket) {
            this.socket.disconnect();
        }
        this.stopAutoRefresh();
        window.location.href = '/login.html';
    }

    destroy() {
        if (this.socket) {
            this.socket.disconnect();
        }
        this.stopAutoRefresh();
        
        // Destroy charts
        Object.values(this.charts).forEach(chart => chart.destroy());
        
        // Remove map
        if (this.map) {
            this.map.remove();
        }
    }
}

// Initialize dashboard when DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    window.dashboard = new HealthDashboard();
});

// Handle page unload
window.addEventListener('beforeunload', () => {
    if (window.dashboard) {
        window.dashboard.destroy();
    }
});
