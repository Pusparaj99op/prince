const express = require('express');
const bcrypt = require('bcryptjs');
const jwt = require('jsonwebtoken');
const { body, validationResult } = require('express-validator');
const User = require('../models/User');
const { createRateLimit } = require('../middleware/auth');

const router = express.Router();

// In-memory storage for testing when MongoDB is not available
let inMemoryUsers = [];

// Helper function to check if MongoDB is connected
const isMongoConnected = () => {
  return require('mongoose').connection.readyState === 1;
};

// Helper function to find user in memory or database
const findUser = async (query) => {
  if (isMongoConnected()) {
    return await User.findOne(query);
  } else {
    // Search in memory
    if (query.$or) {
      return inMemoryUsers.find(user => 
        query.$or.some(condition => {
          return Object.keys(condition).every(key => 
            user[key] === condition[key]
          );
        })
      );
    } else {
      return inMemoryUsers.find(user => 
        Object.keys(query).every(key => user[key] === query[key])
      );
    }
  }
};

// Helper function to save user in memory or database
const saveUser = async (userData) => {
  if (isMongoConnected()) {
    const user = new User(userData);
    return await user.save();
  } else {
    // Save in memory
    const hashedPassword = await bcrypt.hash(userData.password, 12);
    const user = {
      _id: Date.now().toString(),
      ...userData,
      password: hashedPassword,
      status: { isActive: true, isVerified: false, loginCount: 0 },
      security: { loginAttempts: 0 },
      comparePassword: async function(candidatePassword) {
        return bcrypt.compare(candidatePassword, this.password);
      },
      save: async function() { return this; }
    };
    inMemoryUsers.push(user);
    return user;
  }
};

// Rate limiting for auth routes
const authLimiter = createRateLimit(15 * 60 * 1000, 5); // 5 attempts per 15 minutes
const registrationLimiter = createRateLimit(60 * 60 * 1000, 3); // 3 registrations per hour

// Validation rules
const registerValidation = [
  body('username')
    .trim()
    .isLength({ min: 3, max: 50 })
    .withMessage('Username must be between 3 and 50 characters')
    .matches(/^[a-zA-Z0-9_]+$/)
    .withMessage('Username can only contain letters, numbers, and underscores'),
  
  body('email')
    .isEmail()
    .normalizeEmail()
    .withMessage('Please provide a valid email'),
  
  body('password')
    .isLength({ min: 6 })
    .withMessage('Password must be at least 6 characters long'),
  
  body('firstName')
    .trim()
    .isLength({ min: 1, max: 50 })
    .withMessage('First name is required and must be less than 50 characters'),
  
  body('lastName')
    .trim()
    .isLength({ min: 1, max: 50 })
    .withMessage('Last name is required and must be less than 50 characters'),
  
  body('phone')
    .optional()
    .matches(/^\+91\d{10}$/)
    .withMessage('Please provide a valid phone number in format +91XXXXXXXXXX'),
  
  body('role')
    .isIn(['patient', 'doctor', 'hospital'])
    .withMessage('Role must be patient, doctor, or hospital'),
  
  // Conditional validation for patients
  body('age')
    .if(body('role').equals('patient'))
    .isInt({ min: 1, max: 120 })
    .withMessage('Age must be between 1 and 120'),
    
  body('gender')
    .if(body('role').equals('patient'))
    .isIn(['male', 'female', 'other'])
    .withMessage('Gender must be male, female, or other'),
    
  body('emergencyContact.phone')
    .if(body('role').equals('patient'))
    .matches(/^\+91\d{10}$/)
    .withMessage('Emergency contact phone must be in format +91XXXXXXXXXX'),
    
  body('emergencyContact.name')
    .if(body('role').equals('patient'))
    .trim()
    .isLength({ min: 1, max: 100 })
    .withMessage('Emergency contact name is required'),
    
  // Conditional validation for doctors/hospitals
  body('hospitalInfo.hospitalName')
    .if(body('role').isIn(['doctor', 'hospital']))
    .trim()
    .isLength({ min: 1, max: 100 })
    .withMessage('Hospital name is required for doctors and hospitals'),
    
  body('hospitalInfo.licenseNumber')
    .if(body('role').isIn(['doctor', 'hospital']))
    .trim()
    .isLength({ min: 1, max: 50 })
    .withMessage('License number is required for doctors and hospitals'),
    
  body('hospitalInfo.specialization')
    .if(body('role').equals('doctor'))
    .trim()
    .isLength({ min: 1, max: 100 })
    .withMessage('Specialization is required for doctors')
];

const loginValidation = [
  body('username')
    .trim()
    .notEmpty()
    .withMessage('Username or email is required'),
  
  body('password')
    .notEmpty()
    .withMessage('Password is required')
];

// @route   POST /api/auth/register
// @desc    Register a new user
// @access  Public
router.post('/register', registrationLimiter, registerValidation, async (req, res) => {
  try {
    // Check for validation errors
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({
        error: {
          message: 'Validation failed',
          status: 400,
          details: errors.array()
        }
      });
    }

    const { 
      username, 
      email, 
      password, 
      firstName, 
      lastName, 
      phone, 
      role = 'patient',
      age,
      gender,
      emergencyContact,
      hospitalInfo
    } = req.body;

    // Check if user already exists
    const existingUser = await findUser({
      $or: [{ email }, { username }]
    });

    if (existingUser) {
      return res.status(409).json({
        error: {
          message: existingUser.email === email 
            ? 'User with this email already exists' 
            : 'Username is already taken',
          status: 409
        }
      });
    }

    // Prepare user data based on role
    const userData = {
      username,
      email,
      password,
      profile: {
        firstName,
        lastName,
        phone
      },
      role: ['patient', 'doctor', 'hospital'].includes(role) ? role : 'patient'
    };

    // Add role-specific data
    if (role === 'patient') {
      userData.profile.dateOfBirth = age ? new Date(new Date().getFullYear() - age, 0, 1) : undefined;
      userData.profile.gender = gender;
      userData.medicalInfo = {
        emergencyContact: {
          name: emergencyContact?.name,
          phone: emergencyContact?.phone
        }
      };
    } else if (role === 'doctor' || role === 'hospital') {
      userData.hospitalInfo = {
        hospitalName: hospitalInfo?.hospitalName,
        department: hospitalInfo?.department,
        licenseNumber: hospitalInfo?.licenseNumber,
        specialization: hospitalInfo?.specialization,
        yearsOfExperience: hospitalInfo?.yearsOfExperience,
        contactNumber: phone
      };
      
      // Add appropriate permissions for medical staff
      userData.permissions = ['read', 'write', 'medical_access'];
      if (role === 'hospital') {
        userData.permissions.push('patient_management');
      }
    }

    // Create new user
    const user = await saveUser(userData);

    // Generate JWT token (skip verification token for in-memory users)
    const token = jwt.sign(
      { 
        id: user._id,
        email: user.email,
        role: user.role
      },
      process.env.JWT_SECRET,
      { expiresIn: process.env.JWT_EXPIRE || '24h' }
    );

    // Send verification email (in production)
    // await sendVerificationEmail(user.email, verificationToken);

    res.status(201).json({
      message: 'User registered successfully',
      token,
      user: {
        id: user._id,
        username: user.username,
        email: user.email,
        firstName: user.profile.firstName,
        lastName: user.profile.lastName,
        role: user.role,
        isVerified: user.status.isVerified
      }
    });

  } catch (error) {
    console.error('Registration error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during registration',
        status: 500
      }
    });
  }
});

// @route   POST /api/auth/login
// @desc    Login user
// @access  Public
router.post('/login', authLimiter, loginValidation, async (req, res) => {
  try {
    // Check for validation errors
    const errors = validationResult(req);
    if (!errors.isEmpty()) {
      return res.status(400).json({
        error: {
          message: 'Validation failed',
          status: 400,
          details: errors.array()
        }
      });
    }

    const { username, password, rememberMe = false } = req.body;

    // Find user by username or email
    const user = await findUser({
      $or: [
        { username: username },
        { email: username }
      ]
    });
    
    if (!user) {
      return res.status(401).json({
        error: {
          message: 'Invalid username/email or password',
          status: 401
        }
      });
    }

    // Check if account is locked
    if (user.isLocked) {
      return res.status(423).json({
        error: {
          message: 'Account is temporarily locked due to too many failed login attempts',
          status: 423
        }
      });
    }

    // Check if account is active
    if (!user.status.isActive) {
      return res.status(403).json({
        error: {
          message: 'Account is deactivated',
          status: 403
        }
      });
    }

    // Validate password
    const isValidPassword = await user.comparePassword(password);
    if (!isValidPassword) {
      // Increment failed login attempts
      await user.incLoginAttempts();
      
      return res.status(401).json({
        error: {
          message: 'Invalid username/email or password',
          status: 401
        }
      });
    }

    // Reset login attempts on successful login
    if (user.security.loginAttempts > 0) {
      await user.resetLoginAttempts();
    }

    // Update login statistics
    user.status.lastLogin = new Date();
    user.status.loginCount += 1;
    await user.save();

    // Generate JWT token
    const tokenExpiry = rememberMe ? '30d' : (process.env.JWT_EXPIRE || '24h');
    const token = jwt.sign(
      { 
        id: user._id,
        email: user.email,
        role: user.role
      },
      process.env.JWT_SECRET,
      { expiresIn: tokenExpiry }
    );

    res.json({
      message: 'Login successful',
      token,
      user: {
        id: user._id,
        username: user.username,
        email: user.email,
        firstName: user.profile.firstName,
        lastName: user.profile.lastName,
        role: user.role,
        isVerified: user.status.isVerified,
        lastLogin: user.status.lastLogin,
        devices: user.devices
      }
    });

  } catch (error) {
    console.error('Login error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during login',
        status: 500
      }
    });
  }
});

// @route   GET /api/auth/verify
// @desc    Verify JWT token
// @access  Private
router.get('/verify', async (req, res) => {
  try {
    const token = req.header('Authorization')?.replace('Bearer ', '');

    if (!token) {
      return res.status(401).json({
        error: {
          message: 'No token provided',
          status: 401
        }
      });
    }

    const decoded = jwt.verify(token, process.env.JWT_SECRET);
    const user = await User.findById(decoded.id).select('-password');

    if (!user || !user.status.isActive) {
      return res.status(401).json({
        error: {
          message: 'Invalid token or inactive user',
          status: 401
        }
      });
    }

    res.json({
      valid: true,
      user: {
        id: user._id,
        username: user.username,
        email: user.email,
        firstName: user.profile.firstName,
        lastName: user.profile.lastName,
        role: user.role,
        isVerified: user.status.isVerified
      }
    });

  } catch (error) {
    if (error.name === 'TokenExpiredError') {
      return res.status(401).json({
        error: {
          message: 'Token expired',
          status: 401
        }
      });
    }

    console.error('Token verification error:', error);
    res.status(401).json({
      error: {
        message: 'Invalid token',
        status: 401
      }
    });
  }
});

// @route   POST /api/auth/verify-email
// @desc    Verify email address
// @access  Public
router.post('/verify-email', async (req, res) => {
  try {
    const { token } = req.body;

    if (!token) {
      return res.status(400).json({
        error: {
          message: 'Verification token is required',
          status: 400
        }
      });
    }

    const user = await User.findOne({
      'status.verificationToken': token,
      'status.verificationExpires': { $gt: Date.now() }
    });

    if (!user) {
      return res.status(400).json({
        error: {
          message: 'Invalid or expired verification token',
          status: 400
        }
      });
    }

    user.status.isVerified = true;
    user.status.verificationToken = undefined;
    user.status.verificationExpires = undefined;
    await user.save();

    res.json({
      message: 'Email verified successfully'
    });

  } catch (error) {
    console.error('Email verification error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during email verification',
        status: 500
      }
    });
  }
});

// @route   POST /api/auth/forgot-password
// @desc    Request password reset (patients only)
// @access  Public
router.post('/forgot-password', createRateLimit(60 * 60 * 1000, 3), async (req, res) => {
  try {
    const { email } = req.body;

    if (!email) {
      return res.status(400).json({
        error: {
          message: 'Email is required',
          status: 400
        }
      });
    }

    const user = await findUser({ email });
    if (!user) {
      // Don't reveal if email exists
      return res.json({
        message: 'If an account with that email exists, a password reset link has been sent'
      });
    }

    // Check if user is a patient (forgot password is only for patients)
    if (user.role !== 'patient') {
      return res.status(403).json({
        error: {
          message: 'Password reset is only available for patient accounts. Please contact your system administrator.',
          status: 403
        }
      });
    }

    const resetToken = user.generatePasswordResetToken();
    await user.save();

    // Send password reset email (in production)
    // await sendPasswordResetEmail(user.email, resetToken);

    res.json({
      message: 'If an account with that email exists, a password reset link has been sent'
    });

  } catch (error) {
    console.error('Forgot password error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during password reset request',
        status: 500
      }
    });
  }
});

// @route   POST /api/auth/reset-password
// @desc    Reset password
// @access  Public
router.post('/reset-password', async (req, res) => {
  try {
    const { token, password } = req.body;

    if (!token || !password) {
      return res.status(400).json({
        error: {
          message: 'Token and new password are required',
          status: 400
        }
      });
    }

    if (password.length < 6) {
      return res.status(400).json({
        error: {
          message: 'Password must be at least 6 characters long',
          status: 400
        }
      });
    }

    const crypto = require('crypto');
    const hashedToken = crypto
      .createHash('sha256')
      .update(token)
      .digest('hex');

    const user = await User.findOne({
      'security.passwordResetToken': hashedToken,
      'security.passwordResetExpires': { $gt: Date.now() }
    });

    if (!user) {
      return res.status(400).json({
        error: {
          message: 'Invalid or expired password reset token',
          status: 400
        }
      });
    }

    user.password = password;
    user.security.passwordResetToken = undefined;
    user.security.passwordResetExpires = undefined;
    user.security.lastPasswordChange = new Date();
    await user.save();

    res.json({
      message: 'Password reset successful'
    });

  } catch (error) {
    console.error('Password reset error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during password reset',
        status: 500
      }
    });
  }
});

// @route   POST /api/auth/refresh-token
// @desc    Refresh JWT token
// @access  Private
router.post('/refresh-token', async (req, res) => {
  try {
    const { token } = req.body;

    if (!token) {
      return res.status(400).json({
        error: {
          message: 'Token is required',
          status: 400
        }
      });
    }

    const decoded = jwt.verify(token, process.env.JWT_SECRET);
    const user = await User.findById(decoded.id).select('-password');

    if (!user || !user.status.isActive) {
      return res.status(401).json({
        error: {
          message: 'Invalid token or inactive user',
          status: 401
        }
      });
    }

    const newToken = jwt.sign(
      { 
        id: user._id,
        email: user.email,
        role: user.role
      },
      process.env.JWT_SECRET,
      { expiresIn: process.env.JWT_EXPIRE || '24h' }
    );

    res.json({
      token: newToken,
      user: {
        id: user._id,
        username: user.username,
        email: user.email,
        firstName: user.profile.firstName,
        lastName: user.profile.lastName,
        role: user.role
      }
    });

  } catch (error) {
    if (error.name === 'TokenExpiredError') {
      return res.status(401).json({
        error: {
          message: 'Token expired',
          status: 401
        }
      });
    }

    console.error('Token refresh error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during token refresh',
        status: 500
      }
    });
  }
});

// @route   POST /api/auth/seed-test-users
// @desc    Create test users for development
// @access  Public (only in development)
router.post('/seed-test-users', async (req, res) => {
  try {
    // Only allow in development environment
    if (process.env.NODE_ENV === 'production') {
      return res.status(403).json({
        error: {
          message: 'Test user seeding is not allowed in production',
          status: 403
        }
      });
    }

    const testUsers = [
      {
        username: 'vinnet_mandanlkar',
        email: 'vinnet.mandanlkar@test.com',
        password: 'test123456',
        profile: {
          firstName: 'Vinnet',
          lastName: 'Mandanlkar',
          phone: '+919876543210',
          dateOfBirth: new Date(1995, 5, 15),
          gender: 'male'
        },
        role: 'patient',
        medicalInfo: {
          bloodType: 'O+',
          height: 175,
          weight: 70,
          emergencyContact: {
            name: 'Emergency Contact',
            phone: '+919876543211',
            relationship: 'family'
          }
        }
      },
      {
        username: 'pranay_gajbhiye',
        email: 'pranay.gajbhiye@hospital.com',
        password: 'doctor123456',
        profile: {
          firstName: 'Dr. Pranay',
          lastName: 'Gajbhiye',
          phone: '+919876543212'
        },
        role: 'doctor',
        permissions: ['read', 'write', 'medical_access'],
        hospitalInfo: {
          hospitalName: 'LifeLink Medical Center',
          department: 'Cardiology',
          licenseNumber: 'MH-DOC-2024-001',
          specialization: 'Cardiology',
          yearsOfExperience: 8,
          contactNumber: '+919876543212',
          address: {
            street: '123 Medical Street',
            city: 'Nagpur',
            state: 'Maharashtra',
            zipCode: '440001',
            country: 'India'
          }
        }
      }
    ];

    const createdUsers = [];

    for (const userData of testUsers) {
      // Check if user already exists
      const existingUser = await findUser({
        $or: [{ email: userData.email }, { username: userData.username }]
      });

      if (!existingUser) {
        const user = await saveUser(userData);
        createdUsers.push({
          username: user.username,
          email: user.email,
          role: user.role
        });
      }
    }

    res.json({
      message: `Test users created successfully`,
      users: createdUsers,
      credentials: [
        { username: 'vinnet_mandanlkar', password: 'test123456', role: 'patient' },
        { username: 'pranay_gajbhiye', password: 'doctor123456', role: 'doctor' }
      ]
    });

  } catch (error) {
    console.error('Test user seeding error:', error);
    res.status(500).json({
      error: {
        message: 'Server error during test user creation',
        status: 500
      }
    });
  }
});

module.exports = router;
