# Testing Guide

Comprehensive testing documentation for the PetFeeder project, covering backend API, web dashboard, and mobile app.

## Table of Contents

- [Overview](#overview)
- [Backend Testing](#backend-testing)
- [Web Dashboard Testing](#web-dashboard-testing)
- [Mobile App Testing](#mobile-app-testing)
- [CI/CD Integration](#cicd-integration)
- [Best Practices](#best-practices)
- [Troubleshooting](#troubleshooting)

## Overview

The PetFeeder project uses comprehensive testing across all layers:

- **Unit Tests**: Test individual functions, components, and services in isolation
- **Integration Tests**: Test API endpoints and component interactions
- **Coverage Goals**: 70% minimum coverage for branches, functions, lines, and statements

### Tech Stack

- **Backend**: Jest, Supertest, MongoDB Memory Server
- **Web**: Jest, React Testing Library, @testing-library/jest-dom
- **Mobile**: Jest, React Native Testing Library, jest-expo

## Backend Testing

### Setup

```bash
cd backend
npm install
```

### Running Tests

```bash
# Run all tests
npm test

# Run tests in watch mode
npm run test:watch

# Run with coverage
npm test -- --coverage

# Run specific test file
npm test -- authService.test.ts

# Run tests matching a pattern
npm test -- --testNamePattern="login"
```

### Test Structure

```
backend/src/__tests__/
├── setup.ts                    # Global test setup
├── unit/                       # Unit tests
│   ├── authService.test.ts
│   └── deviceService.test.ts
├── integration/                # Integration tests
│   ├── auth.test.ts
│   └── devices.test.ts
└── mocks/                      # Mock implementations
    ├── mqtt.mock.ts
    └── socket.mock.ts
```

### Unit Tests

Unit tests verify individual services work correctly in isolation:

```typescript
describe('AuthService', () => {
  it('should successfully register a new user', async () => {
    const result = await authService.register(validUserData);
    expect(result).toHaveProperty('user');
    expect(result).toHaveProperty('access_token');
  });
});
```

### Integration Tests

Integration tests verify API endpoints work end-to-end:

```typescript
describe('POST /api/auth/register', () => {
  it('should register a new user successfully', async () => {
    const response = await request(app)
      .post('/api/auth/register')
      .send(validUserData)
      .expect(201);

    expect(response.body).toHaveProperty('access_token');
  });
});
```

### Coverage Report

After running tests with coverage, view the report:

```bash
# Terminal output
npm test -- --coverage

# HTML report (open in browser)
open backend/coverage/index.html
```

### Writing Tests

#### Testing Services

```typescript
import { DeviceService } from '../../services/deviceService';
import Device from '../../models/Device';

describe('DeviceService', () => {
  let deviceService: DeviceService;

  beforeEach(() => {
    deviceService = new DeviceService();
  });

  it('should create device', async () => {
    const device = await deviceService.createDevice(userId, deviceData);
    expect(device.device_id).toBe(deviceData.device_id);
  });
});
```

#### Testing API Endpoints

```typescript
import request from 'supertest';
import app from '../../app';

describe('GET /api/devices', () => {
  it('should return user devices', async () => {
    const response = await request(app)
      .get('/api/devices')
      .set('Authorization', `Bearer ${token}`)
      .expect(200);

    expect(Array.isArray(response.body)).toBe(true);
  });
});
```

## Web Dashboard Testing

### Setup

```bash
cd web
npm install
```

### Running Tests

```bash
# Run all tests
npm test

# Run tests in watch mode
npm run test:watch

# Run with coverage
npm test -- --coverage

# Run specific test file
npm test -- Button.test.tsx
```

### Test Structure

```
web/src/__tests__/
├── components/              # Component tests
│   └── Button.test.tsx
├── stores/                  # State management tests
│   ├── authStore.test.ts
│   └── deviceStore.test.ts
└── utils/                   # Utility function tests
```

### Component Tests

Test React components using React Testing Library:

```typescript
import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { Button } from '@/components/ui/button';

describe('Button Component', () => {
  it('calls onClick when clicked', async () => {
    const handleClick = jest.fn();
    const user = userEvent.setup();

    render(<Button onClick={handleClick}>Click me</Button>);

    await user.click(screen.getByRole('button'));

    expect(handleClick).toHaveBeenCalledTimes(1);
  });
});
```

### Store Tests

Test Zustand stores:

```typescript
import { renderHook, act } from '@testing-library/react';
import { useAuthStore } from '@/stores/authStore';

describe('AuthStore', () => {
  it('should login user successfully', async () => {
    const { result } = renderHook(() => useAuthStore());

    await act(async () => {
      await result.current.login('email@test.com', 'password');
    });

    expect(result.current.isAuthenticated).toBe(true);
  });
});
```

### Mocking

#### Mock API Client

```typescript
jest.mock('@/lib/api', () => ({
  apiClient: {
    login: jest.fn(),
    logout: jest.fn(),
    getDevices: jest.fn(),
  },
}));
```

#### Mock Next.js Router

```typescript
jest.mock('next/navigation', () => ({
  useRouter: () => ({
    push: jest.fn(),
    replace: jest.fn(),
  }),
}));
```

## Mobile App Testing

### Setup

```bash
cd mobile
npm install
```

### Running Tests

```bash
# Run all tests
npm test

# Run tests in watch mode
npm run test:watch

# Run with coverage
npm test -- --coverage

# Run specific test file
npm test -- LoginScreen.test.tsx
```

### Test Structure

```
mobile/src/__tests__/
├── components/              # Component tests
├── screens/                 # Screen tests
│   └── LoginScreen.test.tsx
└── stores/                  # State management tests
    ├── authStore.test.ts
    └── deviceStore.test.ts
```

### Screen Tests

Test React Native screens:

```typescript
import { render, screen, fireEvent } from '@testing-library/react-native';
import LoginScreen from '@/screens/auth/LoginScreen';

describe('LoginScreen', () => {
  it('handles email input', () => {
    render(<LoginScreen navigation={mockNavigation} />);

    const emailInput = screen.getByPlaceholderText(/email/i);
    fireEvent.changeText(emailInput, 'test@example.com');

    expect(emailInput.props.value).toBe('test@example.com');
  });
});
```

### Mocking

#### Mock Expo SecureStore

```typescript
jest.mock('expo-secure-store', () => ({
  getItemAsync: jest.fn(),
  setItemAsync: jest.fn(),
  deleteItemAsync: jest.fn(),
}));
```

#### Mock React Navigation

```typescript
jest.mock('@react-navigation/native', () => ({
  useNavigation: () => ({
    navigate: jest.fn(),
    goBack: jest.fn(),
  }),
}));
```

## CI/CD Integration

### GitHub Actions

The project includes automated testing via GitHub Actions on every push and pull request.

```yaml
# .github/workflows/test.yml
name: Test

on: [push, pull_request]

jobs:
  backend:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      - name: Setup Node.js
        uses: actions/setup-node@v3
        with:
          node-version: '18'
      - name: Install dependencies
        run: cd backend && npm ci
      - name: Run tests
        run: cd backend && npm test
      - name: Upload coverage
        uses: codecov/codecov-action@v3
```

### Pre-commit Hooks

Consider using Husky to run tests before commits:

```bash
npm install --save-dev husky
npx husky install
npx husky add .git/hooks/pre-commit "npm test"
```

## Best Practices

### General Guidelines

1. **Test Naming**: Use descriptive test names that explain what is being tested
   ```typescript
   it('should return 401 when authentication token is missing')
   it('should successfully register a new user with valid data')
   ```

2. **AAA Pattern**: Arrange, Act, Assert
   ```typescript
   it('should update device status', async () => {
     // Arrange
     const device = await createTestDevice();

     // Act
     await updateDevice(device.id, { status: 'online' });

     // Assert
     expect(device.status).toBe('online');
   });
   ```

3. **Test Independence**: Each test should be independent and not rely on others
   ```typescript
   beforeEach(() => {
     // Reset state before each test
     resetDatabase();
   });
   ```

4. **Mock External Dependencies**: Mock API calls, databases, and external services
   ```typescript
   jest.mock('@/services/api');
   ```

### Coverage Guidelines

- **Minimum Coverage**: 70% for all metrics (branches, functions, lines, statements)
- **Critical Paths**: Aim for 100% coverage on authentication and payment logic
- **Utility Functions**: 90%+ coverage for utility functions
- **Components**: Focus on user interactions and edge cases

### What to Test

**Do Test:**
- ✅ User interactions (clicks, inputs, navigation)
- ✅ Data transformations and business logic
- ✅ Error handling and edge cases
- ✅ API endpoints (success and failure cases)
- ✅ State management (store actions and updates)

**Don't Test:**
- ❌ Third-party libraries (they have their own tests)
- ❌ Implementation details (test behavior, not internals)
- ❌ Obvious code (simple getters/setters)

### Writing Effective Tests

#### Good Test Example

```typescript
describe('Device dispense command', () => {
  it('should publish MQTT command when user requests food dispense', async () => {
    // Arrange: Create device and mock MQTT
    const device = await createTestDevice();
    const mockMQTT = jest.spyOn(mqttService, 'publishCommand');

    // Act: Dispense food
    await deviceService.dispenseFood(userId, device.id, 2000);

    // Assert: MQTT command was sent with correct parameters
    expect(mockMQTT).toHaveBeenCalledWith(
      device.device_id,
      'DISPENSE',
      { amount_ms: 2000 }
    );
  });
});
```

#### Bad Test Example

```typescript
// ❌ Too vague, tests multiple things
it('should work', async () => {
  const result = await doSomething();
  expect(result).toBeTruthy();
});

// ✅ Better: Specific and focused
it('should return device with online status when device is connected', async () => {
  const device = await getDevice(connectedDeviceId);
  expect(device.status.online).toBe(true);
});
```

## Troubleshooting

### Common Issues

#### MongoDB Connection Issues

```bash
# Error: MongoMemoryServer download failed
# Solution: Download manually or use existing MongoDB
export MONGOMS_DOWNLOAD_DIR=~/.cache/mongodb-binaries
npm test
```

#### Jest Timeout

```javascript
// jest.config.js
module.exports = {
  testTimeout: 30000, // Increase to 30 seconds
};
```

#### Module Not Found

```bash
# Clear Jest cache
npm test -- --clearCache

# Reinstall dependencies
rm -rf node_modules package-lock.json
npm install
```

#### React Native Testing Issues

```bash
# Clear Metro bundler cache
expo start -c

# Clear watchman (macOS/Linux)
watchman watch-del-all
```

### Debug Mode

Run tests with verbose output:

```bash
# Backend
npm test -- --verbose

# Web
npm test -- --verbose --no-coverage

# Mobile
npm test -- --verbose
```

### Debugging Tests

Use `--inspect-brk` to debug tests with Chrome DevTools:

```bash
node --inspect-brk node_modules/.bin/jest --runInBand
```

Then open `chrome://inspect` in Chrome.

## Continuous Improvement

### Metrics to Track

- Test coverage percentage
- Test execution time
- Number of flaky tests
- Test failures over time

### Regular Maintenance

- Review and update tests when features change
- Remove obsolete tests
- Improve slow tests
- Keep dependencies up to date

### Code Review Checklist

When reviewing PRs, ensure:
- [ ] New features have corresponding tests
- [ ] Tests follow naming conventions
- [ ] Coverage thresholds are met
- [ ] No flaky or intermittent tests
- [ ] Mocks are properly configured

## Resources

- [Jest Documentation](https://jestjs.io/)
- [React Testing Library](https://testing-library.com/react)
- [React Native Testing Library](https://callstack.github.io/react-native-testing-library/)
- [Supertest Documentation](https://github.com/visionmedia/supertest)
- [Testing Best Practices](https://testingjavascript.com/)

## Support

For issues or questions:
1. Check this guide first
2. Search existing issues on GitHub
3. Create a new issue with test failures and error messages
4. Tag with `testing` label
