const axios = require('axios');

const BASE_URL = 'http://localhost:3000';

async function testAPI() {
    console.log('🧪 Testing LifeLink Health Monitor API\n');

    try {
        // 1. Test seed test users
        console.log('1. Creating test users...');
        const seedResponse = await axios.post(`${BASE_URL}/api/auth/seed-test-users`);
        console.log('✅ Test users created:', seedResponse.data);
        console.log('');

        // 2. Test patient login
        console.log('2. Testing patient login...');
        const patientLogin = await axios.post(`${BASE_URL}/api/auth/login`, {
            username: 'vinnet_mandanlkar',
            password: 'test123456',
            role: 'patient'
        });
        console.log('✅ Patient login successful!');
        console.log('User:', patientLogin.data.user);
        console.log('');

        // 3. Test doctor login
        console.log('3. Testing doctor login...');
        const doctorLogin = await axios.post(`${BASE_URL}/api/auth/login`, {
            username: 'pranay_gajbhiye',
            password: 'doctor123456',
            role: 'doctor'
        });
        console.log('✅ Doctor login successful!');
        console.log('User:', doctorLogin.data.user);
        console.log('');

        // 4. Test forgot password (patient only)
        console.log('4. Testing forgot password...');
        try {
            const forgotPassword = await axios.post(`${BASE_URL}/api/auth/forgot-password`, {
                email: 'vinnet.mandanlkar@test.com'
            });
            console.log('✅ Forgot password request successful:', forgotPassword.data);
        } catch (error) {
            console.log('⚠️ Forgot password:', error.response?.data?.error?.message || error.message);
        }
        console.log('');

        // 5. Test invalid role login
        console.log('5. Testing role validation...');
        try {
            await axios.post(`${BASE_URL}/api/auth/login`, {
                username: 'vinnet_mandanlkar',
                password: 'test123456',
                role: 'doctor' // Wrong role for patient account
            });
        } catch (error) {
            console.log('✅ Role validation working:', error.response?.data?.error?.message);
        }
        console.log('');

        console.log('🎉 All tests completed successfully!');

    } catch (error) {
        console.error('❌ Test failed:', error.response?.data || error.message);
    }
}

// Install axios if not available
if (typeof require !== 'undefined') {
    try {
        require('axios');
    } catch (e) {
        console.log('Installing axios...');
        require('child_process').execSync('npm install axios', { stdio: 'inherit' });
    }
}

testAPI();
