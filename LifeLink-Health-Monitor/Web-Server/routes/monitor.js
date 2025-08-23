const express = require('express');
const router = express.Router();

// In-memory data storage for real-time monitoring
let monitoringData = {
    patientId: 'LLM-2025-001',
    patientName: 'Vineet Mandanlkar',
    isActive: true,
    lastUpdate: new Date(),
    vitals: {
        temperature: {
            current: 98.6,
            unit: 'F',
            status: 'normal',
            history: []
        },
        heartRate: {
            current: 72,
            unit: 'BPM',
            status: 'normal',
            history: []
        },
        ecg: {
            waveform: [],
            lastUpdate: new Date()
        }
    }
};

// Helper function to generate realistic temperature
function generateRandomTemp() {
    const baseTemp = 98.6;
    const variation = (Math.random() - 0.5) * 1.5; // ±0.75°F variation
    let temp = baseTemp + variation;
    
    // Occasionally simulate slight fever (heart patients can run warm)
    if (Math.random() < 0.1) {
        temp = Math.min(temp + Math.random() * 1.5, 101.0);
    }
    
    return Math.max(97.0, Math.min(temp, 99.5));
}

// Helper function to generate realistic heart rate
function generateRandomHeartRate() {
    const baseRate = 75;
    const variation = (Math.random() - 0.5) * 25; // ±12.5 BPM variation
    let heartRate = Math.round(baseRate + variation);
    
    // Simulate occasional irregularities for heart condition
    if (Math.random() < 0.15) {
        heartRate += Math.round((Math.random() - 0.5) * 30);
    }
    
    return Math.max(45, Math.min(heartRate, 120));
}

// Helper function to generate ECG waveform
function generateECGWaveform(heartRate = 72) {
    const ecgData = [];
    const heartRateVariation = (heartRate - 72) / 72;
    
    for (let i = 0; i < 100; i++) {
        let value = 0;
        
        const cycleLength = 15 + heartRateVariation * 3;
        const cyclePosition = (i % cycleLength) / cycleLength;
        
        // P wave
        if (cyclePosition > 0.1 && cyclePosition < 0.15) {
            value = Math.sin((cyclePosition - 0.1) * Math.PI * 20) * 0.2;
        }
        
        // QRS complex
        if (cyclePosition > 0.2 && cyclePosition < 0.28) {
            if (cyclePosition < 0.24) {
                value = -(cyclePosition - 0.2) * 25;
            } else if (cyclePosition < 0.26) {
                value = (cyclePosition - 0.24) * 50 - 1;
            } else {
                value = -(cyclePosition - 0.26) * 25 + 1;
            }
        }
        
        // T wave
        if (cyclePosition > 0.4 && cyclePosition < 0.6) {
            value = Math.sin((cyclePosition - 0.4) * Math.PI * 5) * 0.3;
        }
        
        // Add realistic noise
        value += (Math.random() - 0.5) * 0.05;
        
        // Add heart condition irregularity
        if (Math.random() < 0.02) {
            value += (Math.random() - 0.5) * 0.3;
        }
        
        ecgData.push(parseFloat(value.toFixed(3)));
    }
    
    return ecgData;
}

// Helper function to determine status
function getVitalStatus(type, value) {
    if (type === 'temperature') {
        if (value < 97.0 || value > 100.4) return 'critical';
        if (value < 97.8 || value > 99.5) return 'warning';
        return 'normal';
    } else if (type === 'heartRate') {
        if (value < 50 || value > 110) return 'critical';
        if (value < 60 || value > 95) return 'warning';
        return 'normal';
    }
    return 'normal';
}

// @route   GET /api/monitor/status
// @desc    Get current monitoring status
// @access  Public
router.get('/status', (req, res) => {
    try {
        res.json({
            status: 'active',
            patient: {
                id: monitoringData.patientId,
                name: monitoringData.patientName,
                age: 19,
                condition: 'Heart Related',
                contact: '+91 8180890990'
            },
            doctor: {
                name: 'Dr. Pranay Gajbhiye',
                degree: 'MBBS',
                contact: '+91 9067463863'
            },
            lastUpdate: monitoringData.lastUpdate,
            isActive: monitoringData.isActive
        });
    } catch (error) {
        console.error('Monitor status error:', error);
        res.status(500).json({ error: 'Failed to get monitor status' });
    }
});

// @route   GET /api/monitor/vitals
// @desc    Get current vital signs
// @access  Public
router.get('/vitals', (req, res) => {
    try {
        // Generate new vital signs
        const newTemp = generateRandomTemp();
        const newHeartRate = generateRandomHeartRate();
        
        // Update monitoring data
        monitoringData.vitals.temperature.current = parseFloat(newTemp.toFixed(1));
        monitoringData.vitals.temperature.status = getVitalStatus('temperature', newTemp);
        
        monitoringData.vitals.heartRate.current = newHeartRate;
        monitoringData.vitals.heartRate.status = getVitalStatus('heartRate', newHeartRate);
        
        monitoringData.lastUpdate = new Date();
        
        res.json({
            temperature: {
                value: monitoringData.vitals.temperature.current,
                unit: '°F',
                status: monitoringData.vitals.temperature.status,
                timestamp: monitoringData.lastUpdate
            },
            heartRate: {
                value: monitoringData.vitals.heartRate.current,
                unit: 'BPM',
                status: monitoringData.vitals.heartRate.status,
                timestamp: monitoringData.lastUpdate
            },
            lastUpdate: monitoringData.lastUpdate
        });
    } catch (error) {
        console.error('Monitor vitals error:', error);
        res.status(500).json({ error: 'Failed to get vital signs' });
    }
});

// @route   GET /api/monitor/ecg
// @desc    Get ECG waveform data
// @access  Public
router.get('/ecg', (req, res) => {
    try {
        const currentHeartRate = monitoringData.vitals.heartRate.current || 72;
        const ecgWaveform = generateECGWaveform(currentHeartRate);
        
        monitoringData.vitals.ecg.waveform = ecgWaveform;
        monitoringData.vitals.ecg.lastUpdate = new Date();
        
        res.json({
            waveform: ecgWaveform,
            heartRate: currentHeartRate,
            timestamp: monitoringData.vitals.ecg.lastUpdate
        });
    } catch (error) {
        console.error('Monitor ECG error:', error);
        res.status(500).json({ error: 'Failed to get ECG data' });
    }
});

// @route   GET /api/monitor/history/:type
// @desc    Get historical data for specific vital sign
// @access  Public
router.get('/history/:type', (req, res) => {
    try {
        const { type } = req.params;
        const { minutes = 10 } = req.query;
        
        if (!['temperature', 'heartRate'].includes(type)) {
            return res.status(400).json({ error: 'Invalid vital sign type' });
        }
        
        // Generate historical data for the specified time period
        const history = [];
        const now = new Date();
        const intervalMinutes = 1; // Data point every minute
        
        for (let i = parseInt(minutes) - 1; i >= 0; i--) {
            const timestamp = new Date(now.getTime() - i * 60000);
            let value;
            
            if (type === 'temperature') {
                value = parseFloat(generateRandomTemp().toFixed(1));
            } else {
                value = generateRandomHeartRate();
            }
            
            history.push({
                timestamp: timestamp.toISOString(),
                value: value,
                timeLabel: timestamp.toLocaleTimeString('en-US', { 
                    hour12: false, 
                    hour: '2-digit', 
                    minute: '2-digit' 
                })
            });
        }
        
        res.json({
            type: type,
            unit: type === 'temperature' ? '°F' : 'BPM',
            data: history,
            generatedAt: now.toISOString()
        });
    } catch (error) {
        console.error('Monitor history error:', error);
        res.status(500).json({ error: 'Failed to get historical data' });
    }
});

// @route   POST /api/monitor/start
// @desc    Start monitoring session
// @access  Public
router.post('/start', (req, res) => {
    try {
        monitoringData.isActive = true;
        monitoringData.lastUpdate = new Date();
        
        // Initialize with current values
        monitoringData.vitals.temperature.current = parseFloat(generateRandomTemp().toFixed(1));
        monitoringData.vitals.heartRate.current = generateRandomHeartRate();
        
        res.json({
            message: 'Monitoring session started',
            patient: monitoringData.patientName,
            startTime: monitoringData.lastUpdate,
            status: 'active'
        });
    } catch (error) {
        console.error('Monitor start error:', error);
        res.status(500).json({ error: 'Failed to start monitoring' });
    }
});

// @route   POST /api/monitor/stop
// @desc    Stop monitoring session
// @access  Public
router.post('/stop', (req, res) => {
    try {
        monitoringData.isActive = false;
        monitoringData.lastUpdate = new Date();
        
        res.json({
            message: 'Monitoring session stopped',
            patient: monitoringData.patientName,
            stopTime: monitoringData.lastUpdate,
            status: 'inactive'
        });
    } catch (error) {
        console.error('Monitor stop error:', error);
        res.status(500).json({ error: 'Failed to stop monitoring' });
    }
});

module.exports = router;
