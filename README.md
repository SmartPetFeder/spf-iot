# 🐾 PetFeeder - Smart IoT Pet Feeding System

 

A complete IoT solution for automated pet feeding with real-time monitoring, scheduling, and analytics. Built with modern technologies across embedded systems, backend, web, and mobile platforms.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Node.js](https://img.shields.io/badge/Node.js-18.x-green.svg)](https://nodejs.org/)
[![React Native](https://img.shields.io/badge/React%20Native-0.72-blue.svg)](https://reactnative.dev/)
[![Next.js](https://img.shields.io/badge/Next.js-14-black.svg)](https://nextjs.org/)

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Tech Stack](#tech-stack)
- [Getting Started](#getting-started)
- [Project Structure](#project-structure)
- [API Documentation](#api-documentation)
- [Testing](#testing)
- [Deployment](#deployment)
- [Contributing](#contributing)
- [License](#license)

## Overview

PetFeeder is a comprehensive IoT system that automates pet feeding while providing owners with complete control and visibility through web and mobile applications. The system includes:

- **ESP32-based IoT Device** - Smart feeder with WiFi connectivity and BLE provisioning
- **Backend API** - RESTful API with real-time WebSocket support
- **Web Dashboard** - Next.js admin interface with analytics and device management
- **Mobile App** - React Native cross-platform app (iOS/Android)
- **Cloud Integration** - Firebase for push notifications, MongoDB for data persistence

## Features

### Mobile App & Web Dashboard

- **Device Management**
  - Register and configure multiple devices
  - Real-time device status monitoring
  - Remote manual feeding control
  - Food level tracking with alerts

- **Automated Scheduling**
  - Create custom feeding schedules
  - Day-of-week selection (weekdays, weekends, custom)
  - Portion size control with presets
  - Enable/disable schedules on the fly

- **Analytics & Insights**
  - Daily, weekly, and monthly feeding charts
  - Consumption rate tracking
  - Feeding type breakdown (manual, scheduled, remote)
  - Historical feeding data
  - Smart recommendations

- **Push Notifications**
  - Low food level alerts
  - Feeding completion notifications
  - Device offline warnings
  - Schedule reminders
  - Customizable notification preferences

- **BLE Provisioning**
  - Bluetooth-based WiFi configuration
  - No physical access required
  - Device discovery with signal strength
  - Secure credential transmission
  - Automatic device registration

### IoT Device

- **Hardware**
  - ESP32 microcontroller
  - WiFi connectivity (2.4GHz)
  - Bluetooth Low Energy
  - Food level sensor
  - Servo motor for dispensing

- **Firmware**
  - MQTT protocol for real-time communication
  - BLE GATT server for provisioning
  - Over-the-air (OTA) firmware updates
  - Automatic reconnection
  - Local schedule storage

### Backend API

- **RESTful API**
  - JWT authentication
  - Device CRUD operations
  - Schedule management
  - Analytics endpoints
  - User profile management

- **Real-time Communication**
  - WebSocket for live updates
  - MQTT broker integration
  - Device status broadcasting
  - Alert notifications

- **Data Storage**
  - MongoDB for operational data
  - TimescaleDB for time-series analytics
  - Redis for caching (optional)

## Architecture
 
```

┌─────────────────┐         ┌─────────────────┐

│   Mobile App    │         │  Web Dashboard  │

│  (React Native) │         │   (Next.js)     │

└────────┬────────┘         └────────┬────────┘

         │                           │

         │        HTTPS/WSS          │

         └───────────┬───────────────┘

                     │

         ┌───────────▼───────────┐

         │   Backend API Server  │

         │   (Node.js/Express)   │

         └───────────┬───────────┘

                     │

         ┌───────────┼───────────┐

         │           │           │

    ┌────▼────┐ ┌───▼───┐ ┌─────▼─────┐

    │ MongoDB │ │ MQTT  │ │TimescaleDB│

    │         │ │Broker │ │           │

    └─────────┘ └───┬───┘ └───────────┘

                    │

         ┌──────────▼──────────┐

         │   IoT Devices       │

         │   (ESP32)           │

         └─────────────────────┘

```

### Communication Flow

1. **Device → Backend**: MQTT for status updates and events
2. **Backend → Device**: MQTT for commands (feed, update settings)
3. **Client → Backend**: HTTPS REST API for CRUD operations
4. **Backend → Client**: WebSocket for real-time status updates
5. **Mobile → Device**: BLE for WiFi provisioning

## Tech Stack

### Backend

- **Runtime**: Node.js 18.x
- **Framework**: Express.js
- **Database**: MongoDB (operational data), TimescaleDB (analytics)
- **Real-time**: Socket.IO (WebSocket), MQTT
- **Authentication**: JWT (jsonwebtoken)
- **Push Notifications**: Firebase Admin SDK
- **API Documentation**: Swagger/OpenAPI 3.0
- **Testing**: Jest, Supertest

### Web Dashboard

- **Framework**: Next.js 14 (App Router)
- **UI Library**: React 18
- **Styling**: Tailwind CSS
- **Components**: Radix UI, shadcn/ui
- **Charts**: Recharts
- **State Management**: React Hooks
- **API Client**: Axios
- **TypeScript**: Full type safety

### Mobile App

- **Framework**: React Native 0.72
- **UI Library**: React Native Paper
- **Navigation**: React Navigation 6
- **Charts**: react-native-chart-kit
- **BLE**: react-native-ble-manager
- **Push Notifications**: @react-native-firebase/messaging
- **State Management**: Zustand
- **API Client**: Axios
- **TypeScript**: Full type safety

### IoT Firmware

- **Platform**: ESP32 (Arduino framework)
- **IDE**: Arduino IDE / PlatformIO
- **Protocols**: MQTT, BLE GATT
- **Libraries**:
  - WiFi.h (WiFi connectivity)
  - PubSubClient (MQTT)
  - BLEDevice (Bluetooth)
  - ArduinoJson (JSON parsing)

## Getting Started

### Prerequisites

- **Node.js** 18.x or later
- **npm** or **yarn**
- **MongoDB** 5.x or later
- **TimescaleDB** 2.x or later (or PostgreSQL with TimescaleDB extension)
- **MQTT Broker** (Mosquitto recommended)
- **Firebase Project** (for push notifications)
- **Arduino IDE** or **PlatformIO** (for IoT firmware)

### Backend Setup

```bash

# Navigate to backend directory
cd backend

# Install dependencies
npm install

# Create .env file
cp .env.example .env

# Edit .env with your configuration
# Required variables:
# - MONGODB_URI
# - POSTGRES_URI (TimescaleDB)
# - MQTT_BROKER_URL
# - JWT_SECRET
# - FIREBASE_SERVICE_ACCOUNT

# Run database migrations
npm run migrate

# Start development server
npm run dev

# Server will start on http://localhost:3000
# Swagger docs: http://localhost:3000/api-docs
```

### Web Dashboard Setup

```bash

# Navigate to web directory
cd web

# Install dependencies
npm install

# Create .env.local file
cp .env.example .env.local

# Edit .env.local with your configuration
# NEXT_PUBLIC_API_URL=http://localhost:3000/api/v1 

# Start development server
npm run dev

# Dashboard will be available at http://localhost:3001
```

### Mobile App Setup

```bash

# Navigate to mobile directory
cd mobile

# Install dependencies
npm install

# Install iOS dependencies (macOS only)
cd ios && pod install && cd ..

# Create .env file
cp .env.example .env

# Edit .env with your configuration

# Run on iOS
npm run ios

# Run on Android
npm run android
```

 
 #### Firebase Setup (Mobile)

1. Create a Firebase project at https://console.firebase.google.com
2. Add iOS app and download `GoogleService-Info.plist` to `mobile/ios/`
3. Add Android app and download `google-services.json` to `mobile/android/app/`
4. Enable Cloud Messaging in Firebase console

See [PUSH_NOTIFICATIONS_SETUP.md](docs/PUSH_NOTIFICATIONS_SETUP.md) for detailed instructions.

### IoT Device Setup
 
```bash

# Navigate to IOT directory
cd IOT

# Open in Arduino IDE or PlatformIO

# Install required libraries:
# - WiFi
# - PubSubClient
# - BLEDevice
# - ArduinoJson
# - Servo

# Update config.h with your settings:
# - Device ID
# - MQTT broker details
# - Default WiFi credentials (optional)

# Compile and upload to ESP32

# Device will enter provisioning mode on first boot
# Use mobile app to configure WiFi via BLE
```

See [BLE_PROVISIONING.md](docs/BLE_PROVISIONING.md) for provisioning instructions.

## Project Structure
 
```
PetFeeder/
├── backend/                 # Node.js backend API
│   ├── src/
│   │   ├── config/         # Configuration files
│   │   ├── controllers/    # Route controllers
│   │   ├── middleware/     # Express middleware
│   │   ├── models/         # Database models
│   │   ├── routes/         # API routes
│   │   ├── services/       # Business logic
│   │   ├── mqtt/           # MQTT handlers
│   │   ├── websocket/      # WebSocket server
│   │   └── server.ts       # Entry point
│   ├── tests/              # Test files
│   └── package.json
│
├── web/                     # Next.js web dashboard
│   ├── src/
│   │   ├── app/            # App router pages
│   │   ├── components/     # React components
│   │   ├── lib/            # Utilities
│   │   └── styles/         # Global styles
│   └── package.json
│
├── mobile/                  # React Native mobile app
│   ├── src/
│   │   ├── screens/        # Screen components
│   │   ├── components/     # Reusable components
│   │   ├── navigation/     # Navigation config
│   │   ├── services/       # API clients
│   │   ├── stores/         # State management
│   │   └── types/          # TypeScript types
│   ├── android/            # Android native code
│   ├── ios/                # iOS native code
│   └── package.json
│
├── IOT/                     # ESP32 firmware
│   ├── src/
│   │   ├── main.cpp        # Main program
│   │   ├── config.h        # Configuration
│   │   ├── wifi_manager.cpp
│   │   ├── mqtt_client.cpp
│   │   └── ble_provisioning.cpp
│   └── platformio.ini
│
└── docs/                    # Documentation
    ├── API_DOCUMENTATION.md
    ├── BLE_PROVISIONING.md
    ├── PUSH_NOTIFICATIONS_SETUP.md
    ├── TESTING.md
    ├── COVERAGE_REPORT.md
    ├── QA_SUMMARY.md
    └── PHASE_4_SUMMARY.md
```

## API Documentation

### Interactive Swagger Documentation

Access the interactive API documentation at:
**Local Development**: http://localhost:3000/api-docs

The Swagger UI provides:

- Complete API reference
- Interactive testing
- Request/response examples
- Authentication testing
- Schema definitions

### OpenAPI Specification

Download the OpenAPI 3.0 spec:

- JSON format: http://localhost:3000/api-docs.json

### Quick Reference
 
See [API_DOCUMENTATION.md](docs/API_DOCUMENTATION.md) for:

- Authentication guide
- Endpoint reference
- Data models
- Error handling
- Rate limiting
- WebSocket API
- Best practices

### Key Endpoints

**Authentication**

- `POST /api/v1/auth/register` - Register new user
- `POST /api/v1/auth/login` - Login
- `GET /api/v1/auth/profile` - Get user profile

**Devices**

- `GET /api/v1/devices` - List devices
- `POST /api/v1/devices` - Register device
- `POST /api/v1/devices/:id/dispense` - Manual feeding

**Schedules**

- `GET /api/v1/devices/:id/schedules` - List schedules
- `POST /api/v1/devices/:id/schedules` - Create schedule

**Analytics**

- `GET /api/v1/devices/:id/analytics/daily` - Daily analytics
- `GET /api/v1/devices/:id/analytics/summary` - Summary stats

**Notifications**

- `POST /api/v1/notifications/register-token` - Register FCM token
- `GET /api/v1/notifications/preferences` - Get preferences

## Testing

### Backend Tests

```bash
cd backend

# Run all tests
npm test

# Run tests with coverage
npm run test:coverage

# Run tests in watch mode
npm run test:watch

# Run specific test file
npm test -- auth.test.ts
```

**Test Coverage**: 75%+ across all modules

See [TESTING.md](docs/TESTING.md) and [COVERAGE_REPORT.md](docs/COVERAGE_REPORT.md) for details.

### Web Dashboard Tests

```bash
cd web

# Run all tests
npm test

# Run tests with coverage
npm run test:coverage

# Run E2E tests
npm run test:e2e
```

### Mobile App Tests

```bash
cd mobile

# Run all tests
npm test

# Run tests with coverage
npm run test:coverage
```

### Manual Testing

See [QA_SUMMARY.md](docs/QA_SUMMARY.md) for:

- Test scenarios
- Manual test procedures
- Regression test checklist
- Device testing guide

## Deployment

### Backend Deployment

**Recommended**: Docker + Docker Compose

```bash

cd backend

# Build Docker image
docker build -t petfeeder-api .

# Run with docker-compose
docker-compose up -d
```

**Environment Variables**:

- Production `.env` configuration
- Use environment-specific secrets
- Enable HTTPS/TLS
- Configure CORS properly
- Set up monitoring (PM2, New Relic, etc.)

### Web Dashboard Deployment


**Recommended**: Vercel or AWS Amplify
 
```bash
cd web

# Build for production
npm run build

# Start production server
npm start
```
 
**Deploy to Vercel**:

```bash
npm install -g vercel

vercel --prod
```

### Mobile App Deployment

**iOS**:

1. Open `mobile/ios/PetFeeder.xcworkspace` in Xcode
2. Update version and build number
3. Archive and upload to App Store Connect
4. Submit for review

**Android**:

```bash
cd mobile/android

# Build release APK
./gradlew assembleRelease

# Build release AAB (for Play Store)
./gradlew bundleRelease
```

Upload to Google Play Console.

### IoT Firmware Updates

**Over-the-Air (OTA)**:

- Implement OTA update mechanism
- Host firmware binaries on secure server
- Trigger updates via MQTT or HTTP

**Manual Update**:

- Connect device via USB
- Upload new firmware via Arduino IDE/PlatformIO

## Contributing

We welcome contributions! Please follow these guidelines:

1. **Fork the repository**
2. **Create a feature branch**: `git checkout -b feature/amazing-feature`
3. **Commit your changes**: `git commit -m 'Add amazing feature'`
4. **Push to the branch**: `git push origin feature/amazing-feature`
5. **Open a Pull Request**

### Development Guidelines

- Follow existing code style
- Write tests for new features
- Update documentation
- Use TypeScript for type safety
- Follow commit message conventions
- Add comments for complex logic

### Code Style

- **Backend**: ESLint + Prettier
- **Web**: ESLint + Prettier (Next.js config)
- **Mobile**: ESLint + Prettier (React Native config)
- **IoT**: Arduino style guide

## Project Status

**Current Version**: 1.0.0

**Phase Completion**:

- ✅ Phase 1: Backend API (100%)
- ✅ Phase 2: Web Dashboard (100%)
- ✅ Phase 3: Mobile App + BLE Provisioning (100%)
- ✅ Phase 4: Advanced Features (75%)
  - ✅ Push Notifications
  - ✅ Analytics Dashboard
  - ✅ Schedule Management UI
  - ⏳ Multi-pet Profiles (Planned)
  - ⏳ Dark Mode (Planned)

**Overall Progress**: ~85%

See [PHASE_4_SUMMARY.md](docs/PHASE_4_SUMMARY.md) for detailed status.

## Roadmap

### Upcoming Features

- [ ] Multi-pet profiles
- [ ] Dark mode support
- [ ] Camera integration
- [ ] Pet weight tracking
- [ ] Advanced analytics with ML
- [ ] Voice assistant integration (Alexa, Google Home)
- [ ] Pet activity monitoring
- [ ] Social features (share stats)
- [ ] Subscription plans
- [ ] Admin panel

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Authors

- **Development Team** - Initial work and ongoing maintenance

## Acknowledgments

- ESP32 community for excellent documentation
- React Native and Next.js teams
- Open source contributors
- All libraries and frameworks used in this project

## 🔗 Quick Links

- **Backend API**: http://localhost:3000
- **Swagger Docs**: http://localhost:3000/api-docs
- **Web Dashboard**: http://localhost:3001
- **Firebase Console**: https://console.firebase.google.com