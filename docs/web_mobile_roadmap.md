# PetFeeder Web Dashboard & Mobile App Development Roadmap

**Document Version**: 1.0
**Date**: 2025-11-18
**Status**: Planning Phase

---

## Table of Contents
1. [Current State Summary](#current-state-summary)
2. [Phase 1: Backend API Development](#phase-1-backend-api-development-4-6-weeks)
3. [Phase 2: Web Dashboard Development](#phase-2-web-dashboard-development-6-8-weeks)
4. [Phase 3: Mobile App Development](#phase-3-mobile-app-development-8-12-weeks)
5. [Phase 4: Advanced Features](#phase-4-advanced-features-ongoing)
6. [Development Timeline Summary](#development-timeline-summary)
7. [Technology Stack Summary](#technology-stack-summary)
8. [Resource Requirements](#resource-requirements)
9. [Next Steps](#next-steps)

---

## Current State Summary

Your PetFeeder project has:
- ✅ Production-ready IoT firmware (v12.0.0-complete)
- ✅ MQTT infrastructure (RabbitMQ with docker-compose)
- ✅ Embedded web interface on each device
- ✅ BLE provisioning capability
- ✅ Comprehensive MQTT topic structure
- ❌ **Missing**: Centralized web dashboard
- ❌ **Missing**: Dedicated mobile application

### Existing MQTT Topic Structure
```
petfeeder/{device_id}/status          # Device status (every 30s)
petfeeder/{device_id}/feeding         # Feeding events (real-time)
petfeeder/{device_id}/alert           # Alerts & notifications
petfeeder/{device_id}/auth            # Authentication events
petfeeder/{device_id}/command         # Incoming commands
petfeeder/{device_id}/config          # Configuration updates
petfeeder/{device_id}/cert_update     # Certificate rotation
```

---

## Phase 1: Backend API Development (4-6 weeks)

### 1.1 API Architecture Setup (Week 1)
**Goal**: Create a centralized backend API to bridge MQTT and HTTP/REST

**Tasks**:
- [ ] Design REST API architecture (Node.js/Express or Python/FastAPI recommended)
- [ ] Set up API project structure with proper MVC/layering
- [ ] Configure MQTT client to subscribe to all `petfeeder/#` topics
- [ ] Implement MQTT-to-WebSocket bridge for real-time updates
- [ ] Set up API authentication (JWT tokens)
- [ ] Create API documentation with Swagger/OpenAPI

**Tech Stack Recommendation**:
```javascript
Backend: Node.js + Express + TypeScript
MQTT Client: mqtt.js
WebSocket: Socket.io
Database: MongoDB (user data) + TimescaleDB (time-series events)
Authentication: JWT + bcrypt
```

**Project Structure**:
```
petfeeder-api/
├── src/
│   ├── controllers/      # Request handlers
│   ├── services/         # Business logic
│   ├── models/           # Database models
│   ├── middleware/       # Auth, validation, etc.
│   ├── routes/           # API routes
│   ├── mqtt/             # MQTT client & handlers
│   ├── websocket/        # Socket.io server
│   └── utils/            # Helpers
├── tests/
├── config/
└── package.json
```

### 1.2 Database Layer (Week 2)
**Goal**: Persistent storage for multi-device management

**Database Schema Design**:

**MongoDB Collections**:
```javascript
// Users Collection
{
  _id: ObjectId,
  email: String (unique, indexed),
  password_hash: String,
  first_name: String,
  last_name: String,
  created_at: Date,
  updated_at: Date,
  preferences: {
    timezone: String,
    language: String,
    theme: String,
    notifications: {
      email: Boolean,
      push: Boolean,
      low_food: Boolean,
      offline: Boolean,
      malfunction: Boolean
    }
  }
}

// Devices Collection
{
  _id: ObjectId,
  device_id: String (unique, indexed),
  owner_id: ObjectId (ref: Users),
  shared_with: [ObjectId] (ref: Users),
  name: String,
  location: String,
  timezone: String,
  serving_size_default: Number,
  food_level_threshold: Number,
  created_at: Date,
  updated_at: Date,
  last_seen: Date,
  status: {
    online: Boolean,
    wifi_signal: Number,
    uptime: Number,
    firmware_version: String
  }
}

// Schedules Collection
{
  _id: ObjectId,
  device_id: String (indexed),
  name: String,
  time: String (HH:mm),
  days: [Number], // 0-6 (Sunday-Saturday)
  portion_ms: Number,
  enabled: Boolean,
  created_at: Date,
  updated_at: Date
}

// Alerts Collection
{
  _id: ObjectId,
  device_id: String (indexed),
  alert_type: String (low_food, offline, malfunction),
  severity: String (info, warning, critical),
  message: String,
  resolved: Boolean,
  resolved_at: Date,
  created_at: Date
}
```

**TimescaleDB Tables** (Time-series data):
```sql
-- Feeding Events (hypertable)
CREATE TABLE feeding_events (
  time TIMESTAMPTZ NOT NULL,
  device_id VARCHAR(50) NOT NULL,
  amount_ms INTEGER NOT NULL,
  event_type VARCHAR(20) NOT NULL, -- manual, scheduled, remote
  schedule_name VARCHAR(100),
  success BOOLEAN NOT NULL
);

SELECT create_hypertable('feeding_events', 'time');

-- Device Status History (hypertable)
CREATE TABLE device_status (
  time TIMESTAMPTZ NOT NULL,
  device_id VARCHAR(50) NOT NULL,
  food_level INTEGER,
  wifi_signal INTEGER,
  uptime INTEGER,
  online BOOLEAN
);

SELECT create_hypertable('device_status', 'time');
```

**Tasks**:
- [ ] Set up MongoDB for user/device metadata
- [ ] Set up TimescaleDB for feeding history (time-series data)
- [ ] Implement database migrations
- [ ] Create data access layer (repositories/DAOs)
- [ ] Add database indexes for performance
- [ ] Set up database connection pooling

### 1.3 Core API Endpoints (Week 3-4)
**Goal**: RESTful API for all PetFeeder operations

#### Authentication Endpoints
```
POST   /api/v1/auth/register
POST   /api/v1/auth/login
POST   /api/v1/auth/refresh
POST   /api/v1/auth/logout
POST   /api/v1/auth/forgot-password
POST   /api/v1/auth/reset-password
```

#### User Management Endpoints
```
GET    /api/v1/users/profile
PUT    /api/v1/users/profile
PATCH  /api/v1/users/password
DELETE /api/v1/users/account
PUT    /api/v1/users/preferences
```

#### Device Management Endpoints
```
GET    /api/v1/devices                    # List all user's devices
POST   /api/v1/devices                    # Register new device
GET    /api/v1/devices/{device_id}        # Get device details
PUT    /api/v1/devices/{device_id}        # Update device (name, location)
DELETE /api/v1/devices/{device_id}        # Unregister device
GET    /api/v1/devices/{device_id}/status # Real-time status
POST   /api/v1/devices/{device_id}/share  # Share with other users
```

#### Feeding Control Endpoints
```
POST   /api/v1/devices/{device_id}/dispense
       Body: { amount_ms: number }

GET    /api/v1/devices/{device_id}/schedules
POST   /api/v1/devices/{device_id}/schedules
       Body: { name, time, days[], portion_ms, enabled }

PUT    /api/v1/devices/{device_id}/schedules/{schedule_id}
DELETE /api/v1/devices/{device_id}/schedules/{schedule_id}
PATCH  /api/v1/devices/{device_id}/schedules/{schedule_id}/toggle
```

#### History & Analytics Endpoints
```
GET    /api/v1/devices/{device_id}/history
       Query: ?start_date=&end_date=&limit=&offset=

GET    /api/v1/devices/{device_id}/analytics/daily
       Query: ?date=YYYY-MM-DD

GET    /api/v1/devices/{device_id}/analytics/weekly
       Query: ?week=YYYY-Www

GET    /api/v1/devices/{device_id}/analytics/monthly
       Query: ?month=YYYY-MM

GET    /api/v1/devices/{device_id}/analytics/summary
       Response: { total_feedings, avg_per_day, consumption_rate }
```

#### Food Management Endpoints
```
GET    /api/v1/devices/{device_id}/food-level
PUT    /api/v1/devices/{device_id}/food-level
       Body: { level: number (0-100) }

GET    /api/v1/devices/{device_id}/alerts
       Query: ?resolved=true/false

PATCH  /api/v1/devices/{device_id}/alerts/{alert_id}/resolve
PUT    /api/v1/devices/{device_id}/food-threshold
       Body: { threshold: number (0-100) }
```

#### Firmware & Configuration Endpoints
```
POST   /api/v1/devices/{device_id}/ota-update
       Body: { firmware_url: string }

POST   /api/v1/devices/{device_id}/reboot
GET    /api/v1/devices/{device_id}/config
PUT    /api/v1/devices/{device_id}/config
       Body: { timezone, serving_size_default, ... }

POST   /api/v1/devices/{device_id}/factory-reset
```

**Implementation Tasks**:
- [ ] Implement all endpoint handlers
- [ ] Add request validation (Joi/Zod)
- [ ] Implement error handling middleware
- [ ] Add rate limiting
- [ ] Add request logging
- [ ] Implement MQTT command publishing
- [ ] Write endpoint tests

### 1.4 Real-time Communication (Week 5)
**Goal**: WebSocket server for live updates

**Socket.io Events**:

**Client → Server**:
```javascript
// Subscribe to device updates
socket.emit('subscribe', { device_id: 'xxx' })
socket.emit('unsubscribe', { device_id: 'xxx' })

// Authentication
socket.emit('authenticate', { token: 'jwt_token' })
```

**Server → Client**:
```javascript
// Device status updates
socket.on('device:status', (data) => {
  // { device_id, online, wifi_signal, uptime, food_level }
})

// Feeding events
socket.on('device:feeding', (data) => {
  // { device_id, amount_ms, type, timestamp }
})

// Alerts
socket.on('device:alert', (data) => {
  // { device_id, alert_type, severity, message }
})

// Device online/offline
socket.on('device:online', (data) => {
  // { device_id, timestamp }
})
socket.on('device:offline', (data) => {
  // { device_id, timestamp }
})
```

**Implementation Tasks**:
- [ ] Implement Socket.io server
- [ ] Create MQTT subscriber that forwards to WebSocket clients
- [ ] Implement room-based subscriptions (users only see their devices)
- [ ] Add JWT authentication for WebSocket connections
- [ ] Handle reconnection logic
- [ ] Implement heartbeat/ping-pong
- [ ] Add connection logging

**MQTT Bridge Logic**:
```javascript
// Pseudo-code
mqttClient.subscribe('petfeeder/+/status')
mqttClient.subscribe('petfeeder/+/feeding')
mqttClient.subscribe('petfeeder/+/alert')

mqttClient.on('message', (topic, message) => {
  const [_, device_id, event_type] = topic.split('/')
  const data = JSON.parse(message.toString())

  // Find users who own this device
  const users = await getDeviceOwners(device_id)

  // Emit to all connected clients in device room
  io.to(`device:${device_id}`).emit(`device:${event_type}`, {
    device_id,
    ...data
  })
})
```

### 1.5 Testing & Documentation (Week 6)

**Testing Tasks**:
- [ ] Unit tests for all services (target: 80% coverage)
- [ ] Integration tests for API endpoints
- [ ] MQTT integration tests
- [ ] WebSocket connection tests
- [ ] Load testing (JMeter/k6)
  - Test with 100+ concurrent devices
  - Test with 1000+ WebSocket connections
- [ ] Security testing (OWASP Top 10)

**Documentation Tasks**:
- [ ] Complete OpenAPI/Swagger documentation
- [ ] Write API usage guide
- [ ] Create postman collection
- [ ] Write WebSocket integration guide
- [ ] Document MQTT topic structure
- [ ] Create deployment guide
- [ ] Write troubleshooting guide

**Deployment Tasks**:
- [ ] Dockerize the API
- [ ] Set up CI/CD pipeline (GitHub Actions)
- [ ] Configure monitoring (Prometheus/Grafana)
- [ ] Set up logging (ELK or Loki)
- [ ] Deploy to staging environment
- [ ] Performance tuning
- [ ] Security hardening

---

## Phase 2: Web Dashboard Development (6-8 weeks)

### 2.1 Project Setup & Design (Week 1-2)
**Goal**: Modern, responsive web application

**Setup Tasks**:
- [ ] Initialize Next.js project with TypeScript
- [ ] Configure Tailwind CSS
- [ ] Set up shadcn/ui components
- [ ] Configure ESLint + Prettier
- [ ] Set up Git repository
- [ ] Configure environment variables
- [ ] Set up folder structure

**Project Structure**:
```
petfeeder-web/
├── src/
│   ├── app/                 # Next.js 14 app directory
│   │   ├── (auth)/         # Auth routes (login, register)
│   │   ├── (dashboard)/    # Dashboard routes
│   │   ├── api/            # API routes (optional)
│   │   └── layout.tsx
│   ├── components/
│   │   ├── ui/             # shadcn/ui components
│   │   ├── layout/         # Layout components
│   │   ├── dashboard/      # Dashboard-specific components
│   │   └── devices/        # Device-related components
│   ├── lib/
│   │   ├── api.ts          # API client
│   │   ├── socket.ts       # Socket.io client
│   │   └── utils.ts
│   ├── hooks/              # Custom React hooks
│   ├── stores/             # State management (Zustand)
│   └── types/              # TypeScript types
├── public/
└── package.json
```

**Design Tasks**:
- [ ] Create design system (colors, typography, spacing)
- [ ] Design UI mockups in Figma
  - Landing page
  - Login/Register pages
  - Dashboard home
  - Device details
  - Schedule manager
  - Analytics page
  - Settings pages
- [ ] Create component library documentation
- [ ] Design responsive layouts (mobile, tablet, desktop)

**Tech Stack Configuration**:
```json
{
  "dependencies": {
    "next": "^14.0.0",
    "react": "^18.0.0",
    "react-dom": "^18.0.0",
    "@tanstack/react-query": "^5.0.0",
    "zustand": "^4.0.0",
    "socket.io-client": "^4.0.0",
    "recharts": "^2.0.0",
    "date-fns": "^3.0.0",
    "axios": "^1.0.0",
    "tailwindcss": "^3.0.0",
    "@radix-ui/react-*": "latest",
    "lucide-react": "latest"
  }
}
```

### 2.2 Authentication & User Flow (Week 3)
**Goal**: Secure user authentication and onboarding

**Pages to Build**:

**Landing Page** (`/`):
- [ ] Hero section with product overview
- [ ] Feature highlights
- [ ] CTA buttons (Get Started, Login)
- [ ] Footer with links

**Authentication Pages**:
- [ ] Login page (`/login`)
  - Email/password form
  - Remember me checkbox
  - Forgot password link
  - Social login (optional)
- [ ] Registration page (`/register`)
  - Multi-step form (email, password, profile)
  - Email verification notice
  - Terms acceptance
- [ ] Forgot password page (`/forgot-password`)
- [ ] Reset password page (`/reset-password/:token`)
- [ ] Email verification page (`/verify-email/:token`)

**User Profile & Settings**:
- [ ] Profile page (`/profile`)
  - Edit name, email
  - Change password
  - Profile picture upload
- [ ] Account settings (`/settings/account`)
  - Delete account option
  - Export data

**Authentication Features**:
- [ ] JWT token management (access + refresh tokens)
- [ ] Secure token storage (httpOnly cookies or secure localStorage)
- [ ] Protected route wrapper component
- [ ] Auto-refresh token logic
- [ ] Logout functionality
- [ ] Session timeout handling

**Implementation Example**:
```typescript
// lib/auth.ts
export const useAuth = () => {
  const login = async (email: string, password: string) => {
    const response = await api.post('/auth/login', { email, password })
    setTokens(response.data.access_token, response.data.refresh_token)
  }

  const logout = () => {
    clearTokens()
    router.push('/login')
  }

  return { login, logout, user, isAuthenticated }
}
```

### 2.3 Device Management Interface (Week 4)
**Goal**: Dashboard to manage multiple PetFeeders

**Dashboard Home** (`/dashboard`):
- [ ] Header with user menu
- [ ] Sidebar navigation
- [ ] Device grid/list view
- [ ] Add device button
- [ ] Search/filter devices
- [ ] Quick stats (total devices, total feedings today)

**Device Card Component**:
```typescript
<DeviceCard
  device_id="xxx"
  name="Fluffy's Feeder"
  status="online"
  food_level={75}
  last_feeding="2 hours ago"
  onFeedNow={handleFeed}
  onClick={navigateToDetails}
/>
```

**Add Device Flow** (`/dashboard/devices/add`):
- [ ] Step 1: Introduction
  - Instructions for BLE pairing
  - Requirements checklist
- [ ] Step 2: Device scanning
  - BLE device list (Web Bluetooth API)
  - Signal strength indicators
- [ ] Step 3: WiFi configuration
  - Network selection
  - Password input
- [ ] Step 4: Device setup
  - Name your device
  - Choose location/room
  - Set timezone
- [ ] Step 5: Confirmation
  - Success message
  - Go to device dashboard

**Device Details Page** (`/dashboard/devices/[device_id]`):
- [ ] Device header (name, status, edit button)
- [ ] Status cards:
  - Online/offline indicator
  - WiFi signal strength
  - Uptime
  - Firmware version
  - Last feeding time
- [ ] Food level gauge (circular progress)
- [ ] Quick actions:
  - Feed now button with portion selector
  - Refresh status
  - View history
  - Manage schedules
- [ ] Recent activity feed
- [ ] Settings button

**Components to Build**:
- [ ] DeviceList component
- [ ] DeviceCard component
- [ ] DeviceStatusBadge component
- [ ] FoodLevelGauge component
- [ ] QuickFeedButton component
- [ ] AddDeviceWizard component

### 2.4 Feeding Control Interface (Week 5)
**Goal**: Schedule management and manual control

**Manual Feed Control** (component in device details):
- [ ] Feed now dialog
  - Portion size slider (150ms - 2000ms)
  - Visual representation of portion
  - Confirmation button
  - Loading state during feed
  - Success/error toast notification
  - Animation on success

**Schedule Manager** (`/dashboard/devices/[device_id]/schedules`):
- [ ] Schedule list view
  - Cards showing each schedule
  - Enable/disable toggle
  - Edit/delete buttons
  - Next feeding time indicator
- [ ] Add schedule button → opens modal
- [ ] Calendar view (optional)

**Create/Edit Schedule Modal**:
- [ ] Schedule name input
- [ ] Time picker (hours and minutes)
- [ ] Day selector (checkboxes for each day)
  - Quick select: Weekdays, Weekends, Every day
- [ ] Portion size slider
- [ ] Enable/disable toggle
- [ ] Save/Cancel buttons
- [ ] Validation (conflict detection)

**Schedule Card Component**:
```typescript
<ScheduleCard
  id="xxx"
  name="Morning Feeding"
  time="08:00"
  days={[1, 2, 3, 4, 5]} // Mon-Fri
  portion_ms={1400}
  enabled={true}
  next_feeding="Tomorrow at 8:00 AM"
  onEdit={handleEdit}
  onDelete={handleDelete}
  onToggle={handleToggle}
/>
```

**Multi-Device Features**:
- [ ] Copy schedule to other devices
- [ ] Bulk operations (enable/disable all, delete all)
- [ ] Schedule templates (save for reuse)

**Components to Build**:
- [ ] ManualFeedDialog component
- [ ] ScheduleList component
- [ ] ScheduleCard component
- [ ] ScheduleFormModal component
- [ ] TimePickerInput component
- [ ] DaySelector component
- [ ] PortionSizeSlider component

### 2.5 Analytics & History (Week 6)
**Goal**: Data visualization and insights

**Feeding History Page** (`/dashboard/devices/[device_id]/history`):
- [ ] Date range picker
- [ ] Event type filter (all, manual, scheduled, remote)
- [ ] Sortable table
  - Timestamp
  - Amount
  - Type
  - Schedule name (if applicable)
  - Status (success/failed)
- [ ] Pagination or infinite scroll
- [ ] Export to CSV button
- [ ] Delete history button

**Analytics Dashboard** (`/dashboard/devices/[device_id]/analytics`):
- [ ] Time period selector (day, week, month, custom)
- [ ] Summary cards:
  - Total feedings
  - Average per day
  - Total food dispensed (estimated)
  - Most active schedule
- [ ] Charts:
  - **Daily Chart**: Bar chart showing feedings per hour
  - **Weekly Chart**: Line chart showing daily totals
  - **Monthly Chart**: Bar chart showing weekly totals
  - **Heatmap**: Feeding times visualized on calendar
- [ ] Feeding pattern insights:
  - Peak feeding hours
  - Most active days
  - Schedule adherence rate

**Chart Components** (using Recharts):
```typescript
<FeedingBarChart
  data={dailyData}
  xKey="hour"
  yKey="count"
  title="Feedings by Hour"
/>

<FeedingLineChart
  data={weeklyData}
  xKey="date"
  yKey="count"
  title="Daily Feedings"
/>

<FeedingHeatmap
  data={monthlyData}
  title="Feeding Pattern"
/>
```

**Components to Build**:
- [ ] HistoryTable component
- [ ] DateRangePicker component
- [ ] ExportButton component
- [ ] AnalyticsSummaryCard component
- [ ] FeedingBarChart component
- [ ] FeedingLineChart component
- [ ] FeedingHeatmap component
- [ ] InsightPanel component

### 2.6 Alerts & Notifications (Week 7)
**Goal**: Real-time alerts and notification system

**Notification Center**:
- [ ] Bell icon in header with badge count
- [ ] Dropdown showing recent notifications
- [ ] Mark as read/unread buttons
- [ ] Clear all button
- [ ] Click to navigate to relevant page

**Notifications Page** (`/dashboard/notifications`):
- [ ] List of all notifications
- [ ] Filter by type (all, low food, offline, malfunction)
- [ ] Filter by read/unread
- [ ] Group by date
- [ ] Bulk actions (mark all as read, delete all)

**Alert Types**:
1. **Low Food Level**:
   - Message: "Fluffy's Feeder is running low on food (15% remaining)"
   - Action: "Refill now"
   - Icon: Alert triangle (yellow)

2. **Device Offline**:
   - Message: "Fluffy's Feeder went offline 10 minutes ago"
   - Action: "Check device"
   - Icon: WiFi off (red)

3. **Malfunction/Jam**:
   - Message: "Fluffy's Feeder detected a servo jam"
   - Action: "View details"
   - Icon: Warning (red)

4. **Feeding Success**:
   - Message: "Successfully fed at 8:00 AM (1400ms)"
   - Icon: Check (green)

5. **Firmware Update Available**:
   - Message: "New firmware v12.1.0 available"
   - Action: "Update now"
   - Icon: Download

**Real-time Integration**:
```typescript
// Hook for receiving real-time notifications
const useNotifications = (deviceId?: string) => {
  const socket = useSocket()

  useEffect(() => {
    socket.on('device:alert', (alert) => {
      // Show toast notification
      toast({
        title: alert.message,
        variant: alert.severity
      })

      // Add to notification center
      addNotification(alert)

      // Update badge count
      incrementBadge()
    })
  }, [socket])
}
```

**Notification Preferences** (`/dashboard/settings/notifications`):
- [ ] Email notifications toggle
- [ ] Web push notifications toggle (using Web Push API)
- [ ] Per-alert-type settings:
  - Low food level (enabled/disabled, threshold)
  - Device offline (enabled/disabled, delay before alert)
  - Malfunction (always enabled)
  - Feeding confirmations (enabled/disabled)
- [ ] Quiet hours configuration
- [ ] Notification sound settings

**Web Push Implementation**:
- [ ] Request notification permission
- [ ] Subscribe to push notifications
- [ ] Store push subscription in backend
- [ ] Handle push events in service worker

**Components to Build**:
- [ ] NotificationDropdown component
- [ ] NotificationList component
- [ ] NotificationItem component
- [ ] NotificationBadge component
- [ ] NotificationPreferences component
- [ ] ToastProvider component

### 2.7 Settings & Configuration (Week 8)
**Goal**: Device and user configuration

**Settings Navigation** (`/dashboard/settings`):
- [ ] Tabbed interface or sidebar navigation:
  - Profile
  - Devices
  - Notifications
  - Preferences
  - Security
  - Billing (future)

**Device Settings** (`/dashboard/devices/[device_id]/settings`):
- [ ] **General Settings**:
  - Device name (editable)
  - Location/room (editable)
  - Timezone selector
  - Device icon/image upload
- [ ] **Feeding Settings**:
  - Default serving size (ms)
  - Food container capacity (cups/grams)
  - Food type/brand
- [ ] **Food Level Settings**:
  - Current food level (% or absolute)
  - Low food threshold (%)
  - Manual refill button
- [ ] **Network Settings**:
  - WiFi SSID (display only)
  - Signal strength
  - Reconnect button
  - Update WiFi credentials (triggers BLE mode)
- [ ] **MQTT Settings** (advanced):
  - Broker URL
  - Port
  - Connection status
- [ ] **Firmware Settings**:
  - Current version
  - Check for updates button
  - Update firmware (upload URL or file)
  - Update progress indicator
- [ ] **Advanced Settings**:
  - Factory reset (with confirmation dialog)
  - Export device logs
  - View diagnostic information
  - Delete device

**User Preferences** (`/dashboard/settings/preferences`):
- [ ] Theme selector (light/dark/system)
- [ ] Language selector
- [ ] Date format (MM/DD/YYYY, DD/MM/YYYY, YYYY-MM-DD)
- [ ] Time format (12h/24h)
- [ ] Temperature units (°C/°F)
- [ ] Weight units (g/oz)

**Security Settings** (`/dashboard/settings/security`):
- [ ] Change password
- [ ] Two-factor authentication setup (optional)
- [ ] Active sessions list
- [ ] Logout from all devices
- [ ] API keys management (for advanced users)

**Danger Zone**:
- [ ] Delete account button (with multi-step confirmation)
- [ ] Export all data button (GDPR compliance)

**Components to Build**:
- [ ] SettingsLayout component
- [ ] DeviceSettingsForm component
- [ ] UserPreferencesForm component
- [ ] SecuritySettings component
- [ ] FirmwareUpdatePanel component
- [ ] FactoryResetDialog component
- [ ] DangerZone component

### 2.8 Testing & Deployment (Week 8)
- [ ] Unit tests (Jest + React Testing Library)
- [ ] Component tests
- [ ] E2E tests (Playwright)
- [ ] Accessibility testing (axe-core)
- [ ] Performance optimization (Lighthouse)
- [ ] SEO optimization
- [ ] Build for production
- [ ] Deploy to Vercel/Netlify
- [ ] Set up custom domain
- [ ] Configure analytics (optional)

---

## Phase 3: Mobile App Development (8-12 weeks)

### 3.1 Technology Decision (Week 1)

**Option A: React Native + Expo (Recommended)**

**Pros**:
- Share code with web dashboard (React components, hooks, types)
- Single codebase for iOS + Android
- Faster development (6-8 weeks vs 12+ weeks)
- Lower maintenance cost
- Excellent documentation and community
- Over-the-air updates with Expo
- Easy BLE integration

**Cons**:
- Slightly larger app size
- Some performance overhead vs native
- Limited access to newest platform APIs

**Tech Stack**:
```json
{
  "dependencies": {
    "expo": "~50.0.0",
    "react-native": "0.73.x",
    "react-navigation": "^6.0.0",
    "react-native-paper": "^5.0.0",
    "react-native-ble-manager": "^11.0.0",
    "@tanstack/react-query": "^5.0.0",
    "zustand": "^4.0.0",
    "socket.io-client": "^4.0.0",
    "victory-native": "^36.0.0",
    "expo-notifications": "~0.27.0",
    "expo-secure-store": "~12.8.0"
  }
}
```

**Option B: Native Apps**

**Android**: Kotlin + Jetpack Compose
**iOS**: Swift + SwiftUI

**Pros**:
- Best performance
- Full platform integration
- Access to all platform APIs
- Better BLE support

**Cons**:
- 2x development time
- Separate codebases to maintain
- Need expertise in both platforms

**Decision**: Start with **React Native + Expo** for MVP, can always migrate to native later if needed.

### 3.2 Core App Architecture (Week 2)

**Project Setup**:
- [ ] Initialize Expo project: `npx create-expo-app petfeeder-mobile`
- [ ] Configure TypeScript
- [ ] Set up folder structure
- [ ] Install dependencies
- [ ] Configure app.json

**Project Structure**:
```
petfeeder-mobile/
├── src/
│   ├── screens/           # Screen components
│   │   ├── auth/
│   │   ├── home/
│   │   ├── devices/
│   │   ├── schedules/
│   │   └── settings/
│   ├── components/        # Reusable components
│   ├── navigation/        # Navigation config
│   ├── services/          # API, BLE, Socket.io
│   ├── stores/            # Zustand stores
│   ├── hooks/             # Custom hooks
│   ├── utils/             # Helpers
│   ├── types/             # TypeScript types
│   └── constants/         # Constants, themes
├── assets/
├── app.json
└── package.json
```

**Navigation Structure**:
```typescript
// Navigation hierarchy
<NavigationContainer>
  <Stack.Navigator>
    {!isAuthenticated ? (
      // Auth Stack
      <>
        <Stack.Screen name="Welcome" component={WelcomeScreen} />
        <Stack.Screen name="Login" component={LoginScreen} />
        <Stack.Screen name="Register" component={RegisterScreen} />
      </>
    ) : (
      // App Stack
      <>
        <Stack.Screen name="Main" component={TabNavigator} />
        <Stack.Screen name="DeviceDetails" component={DeviceDetailsScreen} />
        <Stack.Screen name="AddDevice" component={AddDeviceScreen} />
        <Stack.Screen name="ScheduleEdit" component={ScheduleEditScreen} />
        <Stack.Screen name="Settings" component={SettingsScreen} />
      </>
    )}
  </Stack.Navigator>
</NavigationContainer>

// Tab Navigator (Bottom tabs)
<Tab.Navigator>
  <Tab.Screen name="Home" component={HomeScreen} />
  <Tab.Screen name="Schedules" component={SchedulesScreen} />
  <Tab.Screen name="History" component={HistoryScreen} />
  <Tab.Screen name="Profile" component={ProfileScreen} />
</Tab.Navigator>
```

**Core Services**:

**API Service** (`services/api.ts`):
```typescript
import axios from 'axios'
import * as SecureStore from 'expo-secure-store'

const api = axios.create({
  baseURL: 'https://api.petfeeder.com/v1',
  timeout: 10000
})

// Add auth interceptor
api.interceptors.request.use(async (config) => {
  const token = await SecureStore.getItemAsync('access_token')
  if (token) {
    config.headers.Authorization = `Bearer ${token}`
  }
  return config
})

export default api
```

**Socket Service** (`services/socket.ts`):
```typescript
import io from 'socket.io-client'

class SocketService {
  socket = null

  connect(token: string) {
    this.socket = io('https://api.petfeeder.com', {
      auth: { token }
    })

    this.socket.on('connect', () => {
      console.log('Connected to socket')
    })
  }

  subscribe(deviceId: string) {
    this.socket?.emit('subscribe', { device_id: deviceId })
  }

  on(event: string, callback: Function) {
    this.socket?.on(event, callback)
  }
}

export default new SocketService()
```

**BLE Service** (`services/ble.ts`):
```typescript
import BleManager from 'react-native-ble-manager'

class BLEService {
  async scan() {
    await BleManager.scan([], 5, true)
  }

  async connect(peripheralId: string) {
    await BleManager.connect(peripheralId)
  }

  async writeCharacteristic(peripheralId, service, characteristic, data) {
    await BleManager.write(peripheralId, service, characteristic, data)
  }
}

export default new BLEService()
```

**State Management** (Zustand stores):
```typescript
// stores/authStore.ts
export const useAuthStore = create((set) => ({
  user: null,
  isAuthenticated: false,
  login: async (email, password) => { /* ... */ },
  logout: () => { /* ... */ }
}))

// stores/deviceStore.ts
export const useDeviceStore = create((set) => ({
  devices: [],
  selectedDevice: null,
  fetchDevices: async () => { /* ... */ },
  selectDevice: (device) => set({ selectedDevice: device })
}))
```

### 3.3 Authentication & Onboarding (Week 3)

**Screens to Build**:

**Splash Screen**:
- [ ] App logo with animation
- [ ] Loading indicator
- [ ] Check authentication status
- [ ] Navigate to Welcome or Home

**Onboarding Screens** (first-time users):
- [ ] Screen 1: Welcome message
- [ ] Screen 2: How it works
- [ ] Screen 3: Features overview
- [ ] Screen 4: Get started CTA
- [ ] Swipeable carousel (react-native-swiper)
- [ ] Skip button
- [ ] Next/Done buttons

**Login Screen**:
- [ ] Email input
- [ ] Password input (with show/hide toggle)
- [ ] Remember me checkbox
- [ ] Login button
- [ ] Forgot password link
- [ ] Register link
- [ ] Loading state
- [ ] Error handling

**Registration Screen**:
- [ ] First name input
- [ ] Last name input
- [ ] Email input
- [ ] Password input (with strength indicator)
- [ ] Confirm password input
- [ ] Terms acceptance checkbox
- [ ] Register button
- [ ] Login link

**Forgot Password Screen**:
- [ ] Email input
- [ ] Send reset email button
- [ ] Success message
- [ ] Back to login link

**Biometric Authentication**:
- [ ] Check if biometrics available (Face ID/Touch ID/Fingerprint)
- [ ] Enable biometric login option
- [ ] Biometric authentication flow
- [ ] Fallback to password

**Implementation**:
```typescript
// hooks/useAuth.ts
export const useAuth = () => {
  const { login, logout } = useAuthStore()

  const handleLogin = async (email: string, password: string) => {
    try {
      const response = await api.post('/auth/login', { email, password })
      await SecureStore.setItemAsync('access_token', response.data.access_token)
      await SecureStore.setItemAsync('refresh_token', response.data.refresh_token)
      login(response.data.user)
    } catch (error) {
      throw error
    }
  }

  const handleBiometricLogin = async () => {
    const result = await LocalAuthentication.authenticateAsync()
    if (result.success) {
      const token = await SecureStore.getItemAsync('access_token')
      // Validate token and login
    }
  }

  return { handleLogin, handleBiometricLogin, logout }
}
```

### 3.4 BLE Device Provisioning (Week 4-5)

**Add Device Flow**:

**Screen 1: Introduction**:
- [ ] Instructions for pairing
- [ ] Requirements checklist:
  - Device is powered on
  - Bluetooth is enabled
  - WiFi credentials ready
- [ ] Start pairing button

**Screen 2: Scan for Devices**:
- [ ] Request Bluetooth permissions
- [ ] Scanning indicator
- [ ] List of discovered BLE devices
  - Device name
  - Signal strength (RSSI bars)
  - MAC address
- [ ] Refresh button
- [ ] Connect button for each device

**Screen 3: WiFi Configuration**:
- [ ] WiFi network scanner (native)
- [ ] SSID selector (dropdown/list)
- [ ] Password input
- [ ] Show password toggle
- [ ] Advanced options (expand):
  - Static IP configuration
  - Custom DNS
- [ ] Send to device button
- [ ] Progress indicator

**Screen 4: MQTT Configuration**:
- [ ] Broker presets (HiveMQ Cloud, AWS IoT, Custom)
- [ ] Broker URL input
- [ ] Port input
- [ ] Username input
- [ ] Password input
- [ ] Use TLS toggle
- [ ] Test connection button
- [ ] Send to device button

**Screen 5: Device Registration**:
- [ ] Device name input
- [ ] Location/room input
- [ ] Device icon selector
- [ ] Timezone selector
- [ ] Register button

**Screen 6: Success**:
- [ ] Success animation
- [ ] Device registered message
- [ ] Go to dashboard button
- [ ] Add another device button

**BLE Implementation**:
```typescript
// services/provisioning.ts
class ProvisioningService {
  async scanDevices() {
    await BleManager.scan([], 10, true)
    return new Promise((resolve) => {
      BleManagerEmitter.addListener('BleManagerDiscoverPeripheral', (peripheral) => {
        if (peripheral.name?.startsWith('PetFeeder')) {
          resolve(peripheral)
        }
      })
    })
  }

  async sendWiFiCredentials(deviceId: string, ssid: string, password: string) {
    const service = 'YOUR_SERVICE_UUID'
    const ssidChar = 'SSID_CHARACTERISTIC_UUID'
    const passChar = 'PASSWORD_CHARACTERISTIC_UUID'

    await BleManager.write(
      deviceId,
      service,
      ssidChar,
      stringToBytes(ssid)
    )

    await BleManager.write(
      deviceId,
      service,
      passChar,
      stringToBytes(password)
    )
  }

  async sendMQTTConfig(deviceId: string, config: MQTTConfig) {
    // Similar implementation
  }
}
```

**Error Handling**:
- [ ] Bluetooth not enabled
- [ ] Permissions denied
- [ ] Device not found
- [ ] Connection timeout
- [ ] WiFi connection failed
- [ ] MQTT connection failed
- [ ] Retry mechanisms

### 3.5 Home & Dashboard (Week 6)

**Home Screen**:
- [ ] Header with user greeting
- [ ] Notification bell icon with badge
- [ ] List of devices (FlatList)
- [ ] Device cards showing:
  - Device name and location
  - Status indicator (green dot = online)
  - Food level progress bar
  - Last feeding time
  - Quick feed button
- [ ] Pull-to-refresh
- [ ] Empty state (no devices)
- [ ] Add device FAB (floating action button)

**Device Card Component**:
```typescript
<DeviceCard
  name="Fluffy's Feeder"
  location="Living Room"
  status="online"
  foodLevel={75}
  lastFeeding="2 hours ago"
  onPress={() => navigate('DeviceDetails', { deviceId })}
  onQuickFeed={() => handleQuickFeed()}
/>
```

**Device Details Screen**:
- [ ] Header with device name and edit button
- [ ] Status section:
  - Online/offline badge
  - WiFi signal strength
  - Uptime
  - Battery (if applicable)
  - Firmware version
- [ ] Food level gauge (circular progress)
  - Percentage
  - Visual indicator
  - Refill button
- [ ] Quick actions:
  - Feed now button
  - View schedules button
  - View history button
  - Settings button
- [ ] Recent activity:
  - Last 5 feeding events
  - Scrollable list
- [ ] Real-time updates via WebSocket

**Implementation**:
```typescript
// screens/DeviceDetailsScreen.tsx
const DeviceDetailsScreen = ({ route }) => {
  const { deviceId } = route.params
  const [device, setDevice] = useState(null)

  useEffect(() => {
    // Fetch device details
    fetchDevice(deviceId).then(setDevice)

    // Subscribe to real-time updates
    socket.subscribe(deviceId)
    socket.on('device:status', (data) => {
      setDevice((prev) => ({ ...prev, ...data }))
    })

    return () => socket.unsubscribe(deviceId)
  }, [deviceId])

  return (
    <ScrollView>
      <StatusCard device={device} />
      <FoodLevelGauge level={device?.food_level} />
      <QuickActions deviceId={deviceId} />
      <RecentActivity events={device?.recent_events} />
    </ScrollView>
  )
}
```

### 3.6 Feeding Control (Week 7)

**Manual Feed Screen/Modal**:
- [ ] Pet image/avatar (uploadable)
- [ ] Portion size selector:
  - Slider (150ms - 2000ms)
  - Visual representation (bowl filling animation)
  - Preset buttons (Small, Medium, Large)
- [ ] Feed button (large, prominent)
  - Loading state
  - Haptic feedback on press
- [ ] Success animation (confetti, bowl filling)
- [ ] Error handling

**Schedule List Screen**:
- [ ] Tab bar: All Schedules | By Device
- [ ] List of schedules (grouped by device if viewing all)
- [ ] Schedule card showing:
  - Schedule name
  - Time
  - Days (icons for each day)
  - Portion size
  - Enable/disable switch
  - Next feeding countdown
- [ ] Swipe actions:
  - Swipe left: Delete (red)
  - Swipe right: Edit (blue)
- [ ] Add schedule FAB

**Add/Edit Schedule Screen**:
- [ ] Device selector (if adding from all schedules)
- [ ] Schedule name input
- [ ] Time picker (native picker)
  - iOS: Wheel picker
  - Android: Clock picker
- [ ] Day selector:
  - Row of day chips (S M T W T F S)
  - Multi-select
  - Quick select: Weekdays, Weekends, Every day
- [ ] Portion size slider
- [ ] Enabled toggle
- [ ] Save button
- [ ] Cancel button
- [ ] Validation

**Implementation**:
```typescript
// components/ScheduleForm.tsx
const ScheduleForm = ({ schedule, onSave }) => {
  const [name, setName] = useState(schedule?.name || '')
  const [time, setTime] = useState(schedule?.time || '08:00')
  const [days, setDays] = useState(schedule?.days || [])
  const [portion, setPortion] = useState(schedule?.portion_ms || 1400)
  const [enabled, setEnabled] = useState(schedule?.enabled ?? true)

  const handleSave = async () => {
    const scheduleData = { name, time, days, portion_ms: portion, enabled }
    await api.post(`/devices/${deviceId}/schedules`, scheduleData)
    onSave()
  }

  return (
    <ScrollView>
      <TextInput label="Schedule Name" value={name} onChangeText={setName} />
      <TimePicker value={time} onChange={setTime} />
      <DaySelector selected={days} onChange={setDays} />
      <Slider value={portion} onValueChange={setPortion} min={150} max={2000} />
      <Switch value={enabled} onValueChange={setEnabled} />
      <Button onPress={handleSave}>Save Schedule</Button>
    </ScrollView>
  )
}
```

**Haptic Feedback**:
```typescript
import * as Haptics from 'expo-haptics'

const handleFeed = () => {
  Haptics.impactAsync(Haptics.ImpactFeedbackStyle.Heavy)
  // Trigger feed
}
```

### 3.7 History & Analytics (Week 8)

**History Screen**:
- [ ] Date range selector (tabs: Today, Week, Month, Custom)
- [ ] Custom date picker (modal)
- [ ] Event type filter chips (All, Manual, Scheduled, Remote)
- [ ] FlatList of feeding events:
  - Time
  - Amount (visual bar)
  - Type icon
  - Schedule name (if applicable)
  - Success/failed indicator
- [ ] Infinite scroll / pagination
- [ ] Export button (share as CSV)

**Analytics Screen**:
- [ ] Device selector (dropdown)
- [ ] Period selector (Day, Week, Month)
- [ ] Summary cards:
  - Total feedings
  - Average per day
  - Total food dispensed
  - Most active schedule
- [ ] Charts:
  - **Daily**: Bar chart (feedings by hour)
  - **Weekly**: Line chart (daily totals)
  - **Monthly**: Bar chart (weekly totals)
- [ ] Insights panel:
  - Peak feeding hours
  - Most active days
  - Trends

**Chart Implementation**:
```typescript
import { VictoryBar, VictoryChart, VictoryTheme } from 'victory-native'

const FeedingChart = ({ data, period }) => {
  return (
    <VictoryChart theme={VictoryTheme.material}>
      <VictoryBar
        data={data}
        x={period === 'day' ? 'hour' : 'date'}
        y="count"
        style={{
          data: { fill: '#6366f1' }
        }}
      />
    </VictoryChart>
  )
}
```

**Export Functionality**:
```typescript
import * as Sharing from 'expo-sharing'
import * as FileSystem from 'expo-file-system'

const exportHistory = async (history) => {
  const csv = convertToCSV(history)
  const fileUri = `${FileSystem.documentDirectory}feeding_history.csv`
  await FileSystem.writeAsStringAsync(fileUri, csv)
  await Sharing.shareAsync(fileUri)
}
```

### 3.8 Notifications & Alerts (Week 9)

**Push Notifications Setup**:

**Register Device for Push**:
```typescript
import * as Notifications from 'expo-notifications'

const registerForPushNotifications = async () => {
  const { status } = await Notifications.requestPermissionsAsync()

  if (status !== 'granted') {
    return
  }

  const token = await Notifications.getExpoPushTokenAsync()

  // Send token to backend
  await api.post('/users/push-token', { token: token.data })
}
```

**Notification Handler**:
```typescript
Notifications.setNotificationHandler({
  handleNotification: async () => ({
    shouldShowAlert: true,
    shouldPlaySound: true,
    shouldSetBadge: true
  })
})

// Listen for notifications
Notifications.addNotificationReceivedListener((notification) => {
  // Handle foreground notification
  console.log(notification)
})

// Handle notification tap
Notifications.addNotificationResponseReceivedListener((response) => {
  const { deviceId } = response.notification.request.content.data
  navigation.navigate('DeviceDetails', { deviceId })
})
```

**Notification Types**:

1. **Low Food Alert**:
```json
{
  "title": "Low Food Level",
  "body": "Fluffy's Feeder is at 15% capacity",
  "data": {
    "type": "low_food",
    "device_id": "xxx",
    "food_level": 15
  }
}
```

2. **Device Offline**:
```json
{
  "title": "Device Offline",
  "body": "Fluffy's Feeder went offline",
  "data": {
    "type": "offline",
    "device_id": "xxx"
  }
}
```

3. **Malfunction**:
```json
{
  "title": "Malfunction Detected",
  "body": "Servo jam detected in Fluffy's Feeder",
  "data": {
    "type": "malfunction",
    "device_id": "xxx",
    "error": "servo_jam"
  }
}
```

**In-App Notification Center**:
- [ ] Bell icon in header with badge
- [ ] Notification list screen
- [ ] Mark as read
- [ ] Delete notification
- [ ] Filter by type
- [ ] Group by date

**Notification Preferences Screen**:
- [ ] Push notifications toggle
- [ ] Per-alert-type toggles:
  - Low food level
  - Device offline
  - Malfunction
  - Feeding confirmations
  - Firmware updates
- [ ] Quiet hours configuration
  - Start time
  - End time
  - Days
- [ ] Notification sound selector
- [ ] Vibration toggle

### 3.9 Settings & Profile (Week 10)

**Settings Screen** (grouped list):

**Profile Section**:
- [ ] Profile picture (tap to change)
- [ ] Name (tap to edit)
- [ ] Email (tap to edit)
- [ ] Change password

**Devices Section**:
- [ ] Manage devices
- [ ] Add new device

**Notifications Section**:
- [ ] Notification preferences
- [ ] Quiet hours

**Preferences Section**:
- [ ] Theme (Light, Dark, System)
- [ ] Language
- [ ] Date format
- [ ] Time format
- [ ] Units (metric/imperial)

**About Section**:
- [ ] App version
- [ ] Help & FAQ
- [ ] Privacy policy
- [ ] Terms of service
- [ ] Contact support

**Account Section**:
- [ ] Logout
- [ ] Delete account

**Device Settings Screen** (per device):
- [ ] Device name
- [ ] Location
- [ ] Timezone
- [ ] Default serving size
- [ ] Food container capacity
- [ ] WiFi settings
- [ ] Firmware update
- [ ] Factory reset
- [ ] Remove device

**Theme Switching**:
```typescript
import { useColorScheme } from 'react-native'

const ThemeToggle = () => {
  const systemTheme = useColorScheme()
  const [theme, setTheme] = useState('system')

  const effectiveTheme = theme === 'system' ? systemTheme : theme

  return (
    <SegmentedButtons
      value={theme}
      onValueChange={setTheme}
      buttons={[
        { value: 'light', label: 'Light' },
        { value: 'dark', label: 'Dark' },
        { value: 'system', label: 'System' }
      ]}
    />
  )
}
```

### 3.10 Testing & Polish (Week 11-12)

**Testing**:
- [ ] Unit tests (Jest):
  - Utility functions
  - Custom hooks
  - Store logic
- [ ] Component tests (React Native Testing Library):
  - Component rendering
  - User interactions
  - Navigation
- [ ] Integration tests:
  - API integration
  - BLE provisioning flow
  - Socket.io connection
- [ ] E2E tests (Detox):
  - Login flow
  - Add device flow
  - Feed now flow
  - Create schedule flow

**Performance Optimization**:
- [ ] Optimize FlatList with `getItemLayout`
- [ ] Memoize expensive components
- [ ] Lazy load images
- [ ] Reduce bundle size
- [ ] Enable Hermes engine
- [ ] Profile with React DevTools

**Accessibility**:
- [ ] Add accessibility labels
- [ ] Test with screen reader
- [ ] Ensure minimum touch targets (44x44)
- [ ] Color contrast compliance
- [ ] Keyboard navigation

**Polish**:
- [ ] Animations (react-native-reanimated):
  - Screen transitions
  - Feed button animation
  - Success animations
  - Loading skeletons
- [ ] Haptic feedback
- [ ] Sound effects (optional)
- [ ] Error boundaries
- [ ] Offline support
- [ ] Loading states
- [ ] Empty states
- [ ] Error states

**App Store Preparation**:
- [ ] App icon (1024x1024)
- [ ] Splash screen
- [ ] Screenshots (required sizes for iOS/Android)
- [ ] App description
- [ ] Keywords
- [ ] Privacy policy URL
- [ ] Support URL
- [ ] App preview video (optional)

**Beta Testing**:
- [ ] Internal testing (Expo Go)
- [ ] TestFlight (iOS) setup
- [ ] Google Play Console (Android) internal testing
- [ ] Recruit beta testers
- [ ] Collect feedback
- [ ] Fix bugs

**Release**:
- [ ] Build production APK/IPA (EAS Build)
- [ ] Submit to App Store (iOS)
- [ ] Submit to Play Store (Android)
- [ ] Monitor crash reports (Sentry)
- [ ] Monitor analytics

---

## Phase 4: Advanced Features (Ongoing)

### 4.1 AI/ML Integration

**Feeding Pattern Analysis**:
- [ ] Collect feeding data over time
- [ ] Analyze patterns:
  - Peak feeding times
  - Seasonal variations
  - Pet behavior changes
- [ ] Machine learning model:
  - Predict optimal feeding schedule
  - Detect anomalies (irregular eating)
  - Forecast food consumption
- [ ] Insights dashboard:
  - "Your pet prefers feeding between 7-8 AM"
  - "Food consumption increased by 15% this week"
  - "Unusual eating pattern detected"

**Smart Recommendations**:
- [ ] Suggest schedule adjustments
- [ ] Portion size recommendations
- [ ] Food refill reminders (predictive)
- [ ] Health insights based on eating patterns

**Implementation Approach**:
```python
# Backend ML service (Python/FastAPI)
# TensorFlow or scikit-learn model

class FeedingPatternAnalyzer:
    def analyze_patterns(self, device_id):
        # Fetch historical data
        events = get_feeding_history(device_id)

        # Feature engineering
        features = extract_features(events)

        # Anomaly detection
        anomalies = detect_anomalies(features)

        # Generate insights
        insights = generate_insights(features, anomalies)

        return insights
```

### 4.2 Smart Home Integration

**Google Home**:
- [ ] Create Google Actions integration
- [ ] Voice commands:
  - "Hey Google, feed Fluffy"
  - "Hey Google, what's Fluffy's food level?"
  - "Hey Google, when was Fluffy last fed?"
- [ ] Google Home routines integration

**Amazon Alexa**:
- [ ] Develop Alexa skill
- [ ] Voice commands:
  - "Alexa, ask PetFeeder to feed my cat"
  - "Alexa, ask PetFeeder for food level"
- [ ] Alexa routines integration

**Apple HomeKit**:
- [ ] HomeKit accessory implementation
- [ ] Siri shortcuts
- [ ] Home app integration
- [ ] Automation triggers

**IFTTT**:
- [ ] Create IFTTT service
- [ ] Triggers:
  - Device goes offline
  - Low food level
  - Feeding completed
- [ ] Actions:
  - Dispense food
  - Update schedule
  - Send notification

**Home Assistant**:
- [ ] MQTT discovery for Home Assistant
- [ ] Custom component
- [ ] Lovelace card
- [ ] Automations integration

### 4.3 Social & Sharing Features

**Multi-User Device Sharing**:
- [ ] Invite family members to manage device
- [ ] Role-based permissions:
  - Owner: Full access
  - Admin: Can modify schedules, settings
  - Viewer: Can view status, feed manually
  - Guest: View only
- [ ] Shared activity feed
- [ ] Transfer ownership

**Pet Profiles**:
- [ ] Create pet profile:
  - Name, species, breed
  - Photo
  - Birthday, weight
  - Dietary preferences
  - Medical notes
- [ ] Multiple pets per device
- [ ] Pet health tracking
- [ ] Weight tracking over time

**Social Features**:
- [ ] Share feeding events on social media
  - "Just fed Fluffy! 🐱"
  - Include photo, stats
- [ ] Pet photo gallery
- [ ] Feeding milestones
  - "1000th feeding!"
  - "1 year anniversary"

**Veterinarian Integration**:
- [ ] Share device access with vet
- [ ] Export feeding history report
- [ ] Health insights for vet review
- [ ] Medication reminders
- [ ] Dietary recommendations

**Community Features**:
- [ ] Pet owner community forum
- [ ] Share feeding schedules
- [ ] Best practices
- [ ] Q&A section

### 4.4 Hardware Enhancements

**Camera Integration**:
- [ ] ESP32-CAM module integration
- [ ] Live video feed
- [ ] Motion detection
- [ ] Take photo when feeding
- [ ] Pet recognition (who's eating?)
- [ ] Two-way audio

**Weight Sensor Integration**:
- [ ] Load cell integration (HX711)
- [ ] Precise food measurement
- [ ] Real-time weight updates
- [ ] Automatic food level calculation
- [ ] Portion weight verification
- [ ] Pet weight when on platform

**Microphone Integration**:
- [ ] Detect pet sounds (meowing, barking)
- [ ] Sound-based triggers
- [ ] Activity detection
- [ ] Audio alerts

**Environmental Sensors**:
- [ ] Temperature sensor
- [ ] Humidity sensor
- [ ] Monitor food freshness
- [ ] Alert on environmental issues

**Integration Implementation**:
```cpp
// Firmware update for load cell
#include "HX711.h"

HX711 scale;

void setup() {
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale(calibration_factor);
  scale.tare();
}

float getFoodWeight() {
  return scale.get_units(10); // Average of 10 readings
}

void publishFoodLevel() {
  float weight = getFoodWeight();
  float percentage = (weight / MAX_FOOD_WEIGHT) * 100;

  publishMQTT("petfeeder/device_id/food_level", {
    "weight_g": weight,
    "percentage": percentage
  });
}
```

---

## Development Timeline Summary

```
┌─────────────────────────────────────────────────────────────┐
│                     DEVELOPMENT TIMELINE                     │
└─────────────────────────────────────────────────────────────┘

Month 1-2: Backend API Development
├── Week 1-2: API architecture + database setup
│   └── Deliverable: Database schema, API structure
├── Week 3-4: REST endpoints implementation
│   └── Deliverable: Core API endpoints
├── Week 5-6: Real-time communication + testing
│   └── Deliverable: WebSocket server, production-ready API
└── Milestone: Backend API v1.0 deployed

Month 3-4: Web Dashboard Development
├── Week 1-2: Project setup + UI/UX design
│   └── Deliverable: Design mockups, project scaffold
├── Week 3-4: Authentication + device management
│   └── Deliverable: Login, device list, device details
├── Week 5-6: Feeding control + analytics
│   └── Deliverable: Schedules, history, charts
├── Week 7-8: Alerts + settings + deployment
│   └── Deliverable: Notifications, settings, deployed app
└── Milestone: Web Dashboard v1.0 live

Month 5-7: Mobile App Development (React Native)
├── Week 1-3: Setup + auth + BLE provisioning
│   └── Deliverable: Auth flows, BLE pairing
├── Week 4-6: Core features (dashboard, feeding, schedules)
│   └── Deliverable: Home screen, manual feed, schedules
├── Week 7-9: History + analytics + notifications
│   └── Deliverable: Charts, push notifications
├── Week 10-12: Testing + polish + submission
│   └── Deliverable: Beta builds, app store submission
└── Milestone: Mobile App v1.0 (iOS + Android)

Month 8+: Advanced Features & Iteration
├── AI/ML integration
├── Smart home integration
├── Social features
└── Hardware enhancements

Total MVP Timeline: 7 months
```

---

## Technology Stack Summary

### Backend API
```yaml
Runtime: Node.js 20+ LTS
Language: TypeScript 5+
Framework: Express.js or Fastify
MQTT Client: mqtt.js
WebSocket: Socket.io 4+
Databases:
  - MongoDB 7+ (user/device metadata)
  - TimescaleDB 2+ (time-series events)
Authentication: JWT (jsonwebtoken) + bcrypt
Validation: Joi or Zod
Testing: Jest + Supertest
Documentation: Swagger/OpenAPI
Monitoring: Prometheus + Grafana
Logging: Winston or Pino
Process Manager: PM2
Containerization: Docker + Docker Compose
Deployment: AWS EC2/ECS, DigitalOcean, or Railway
```

### Web Dashboard
```yaml
Framework: Next.js 14+ (React 18)
Language: TypeScript 5+
UI Library: shadcn/ui + Radix UI
Styling: Tailwind CSS 3+
State Management:
  - TanStack Query (server state)
  - Zustand (client state)
Charts: Recharts or Chart.js
Real-time: Socket.io-client
HTTP Client: Axios or fetch
Forms: React Hook Form + Zod
Date Handling: date-fns
Icons: Lucide React
Testing:
  - Jest + React Testing Library (unit/component)
  - Playwright (E2E)
Build Tool: Turbopack (Next.js)
Deployment: Vercel or Netlify
Analytics: Vercel Analytics or Plausible
```

### Mobile App
```yaml
Framework: React Native 0.73+ with Expo 50+
Language: TypeScript 5+
UI Library: React Native Paper 5+
Navigation: React Navigation 6+
State Management:
  - TanStack Query
  - Zustand
BLE: react-native-ble-manager
Charts: Victory Native
Push Notifications: expo-notifications + FCM
Secure Storage: expo-secure-store
HTTP Client: Axios
Forms: React Hook Form
Date Handling: date-fns
Icons: @expo/vector-icons
Testing:
  - Jest (unit tests)
  - Detox (E2E)
Build Service: EAS Build (Expo)
Crash Reporting: Sentry
Analytics: Expo Analytics or Firebase
Deployment: App Store + Play Store
```

### Infrastructure
```yaml
MQTT Broker:
  - Development: RabbitMQ (Docker)
  - Production: HiveMQ Cloud or AWS IoT Core
API Gateway: Nginx or Kong
Monitoring: Grafana + Prometheus
Logging: ELK Stack or Grafana Loki
CI/CD: GitHub Actions
Hosting:
  - API: AWS, GCP, DigitalOcean, or Railway
  - Web: Vercel or Netlify
  - Database: MongoDB Atlas + TimescaleDB Cloud
CDN: Cloudflare
SSL: Let's Encrypt
```

---

## Resource Requirements

### Team Structure

**Option 1: Full Team (Fastest - 5-6 months)**
- 1× Backend Developer (Node.js + MQTT)
- 1× Frontend Developer (React/Next.js)
- 1× Mobile Developer (React Native)
- 1× UI/UX Designer (part-time)
- 1× DevOps Engineer (part-time)
- 1× QA Engineer (part-time)

**Option 2: Small Team (Medium - 7-9 months)**
- 1× Full-stack Developer (Backend + Web)
- 1× Mobile Developer (React Native)
- 1× UI/UX Designer (part-time)

**Option 3: Solo Developer (Slowest - 9-12 months)**
- 1× Full-stack Developer with mobile experience
- Outsource UI/UX design

### Infrastructure Costs (Monthly)

**Development Environment**:
```
API Server (DigitalOcean Droplet 2GB):        $12
MongoDB Atlas (Shared M0):                     $0 (free tier)
TimescaleDB Cloud (512MB):                    $15
RabbitMQ Cloud (Self-hosted alternative):      $0
Development domain (example.dev):              $1
Total Development:                            $28/month
```

**Production Environment (Assuming 100 devices)**:
```
API Server (DigitalOcean 4GB + Load Balancer): $24 + $12
MongoDB Atlas (M10 Dedicated):                 $57
TimescaleDB Cloud (2GB):                       $50
HiveMQ Cloud (100 devices):                    $49
Web Hosting (Vercel Pro):                       $0 (hobby tier works)
CDN (Cloudflare):                               $0 (free tier)
Push Notifications (FCM):                       $0 (free tier)
Domain + SSL:                                  $12
Monitoring (Grafana Cloud):                    $0 (free tier)
Error Tracking (Sentry):                        $0 (developer tier)
Total Production (100 devices):               $204/month
```

**Scaling Costs (1000 devices)**:
```
API Servers (3× 8GB + Load Balancer):        $144
Database (larger instances):                  $200
HiveMQ Cloud (1000 devices):                  $149
CDN (Cloudflare Pro):                          $20
Total Production (1000 devices):              $513/month
```

### Development Tools

**Required**:
- [ ] GitHub (free for open source, $4/user/month for private)
- [ ] Figma (free for individuals, $12/editor/month for teams)
- [ ] Postman (free tier sufficient)
- [ ] VS Code (free)

**Optional**:
- [ ] Linear/Jira (project management): $8/user/month
- [ ] Notion (documentation): $8/user/month
- [ ] Sentry (error tracking): Free tier → $26/month
- [ ] Datadog/New Relic (APM): $15+/host/month

**Estimated Total Monthly Cost**: $50-100 (dev) | $200-500 (production)

---

## Next Steps

### Immediate Actions

1. **Review & Approve Roadmap**:
   - [ ] Review this roadmap with stakeholders
   - [ ] Adjust timeline based on team availability
   - [ ] Prioritize features (MVP vs nice-to-have)
   - [ ] Set budget

2. **Choose Technology Stack**:
   - [ ] Confirm backend technology (Node.js recommended)
   - [ ] Confirm frontend framework (Next.js recommended)
   - [ ] Decide on mobile approach (React Native recommended)
   - [ ] Choose deployment platforms

3. **Set Up Infrastructure**:
   - [ ] Create GitHub organization/repositories
   - [ ] Set up project management tool (Linear/GitHub Projects)
   - [ ] Provision development servers
   - [ ] Set up development databases
   - [ ] Configure CI/CD pipelines
   - [ ] Set up monitoring/logging

4. **Assemble Team**:
   - [ ] Hire/assign developers
   - [ ] Hire/assign designer
   - [ ] Set up team communication (Slack/Discord)
   - [ ] Schedule kickoff meeting

5. **Begin Phase 1**:
   - [ ] Create backend API repository
   - [ ] Set up development environment
   - [ ] Design database schema
   - [ ] Create first API endpoint
   - [ ] Set up MQTT bridge

### Success Metrics

**Technical Metrics**:
- API response time < 200ms (p95)
- WebSocket latency < 100ms
- Mobile app startup time < 2s
- 99.9% uptime
- Zero critical security vulnerabilities

**User Metrics**:
- User registration rate
- Device activation rate
- Daily active users
- Session length
- Feature adoption rates
- App store ratings > 4.5

**Business Metrics**:
- Customer acquisition cost
- Customer lifetime value
- Churn rate
- Support ticket volume
- Infrastructure cost per user

---

## Appendix

### Useful Resources

**Documentation**:
- [Next.js Docs](https://nextjs.org/docs)
- [React Native Docs](https://reactnative.dev)
- [Expo Docs](https://docs.expo.dev)
- [Socket.io Docs](https://socket.io/docs)
- [MQTT.js Docs](https://github.com/mqttjs/MQTT.js)

**Learning Resources**:
- React Native Bluetooth: [react-native-ble-manager](https://github.com/innoveit/react-native-ble-manager)
- Web Bluetooth: [Web Bluetooth API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Bluetooth_API)
- MQTT Best Practices: [HiveMQ Blog](https://www.hivemq.com/blog/)

**Community**:
- React Native Discord
- Next.js Discord
- Expo Discord
- r/reactnative
- r/nextjs

### Glossary

- **BLE**: Bluetooth Low Energy
- **MQTT**: Message Queuing Telemetry Transport
- **OTA**: Over-The-Air (firmware updates)
- **NVS**: Non-Volatile Storage
- **JWT**: JSON Web Token
- **FCM**: Firebase Cloud Messaging
- **APNS**: Apple Push Notification Service
- **E2E**: End-to-End (testing)
- **MVP**: Minimum Viable Product

---

**Document End**

For questions or updates to this roadmap, please contact the project lead or update this document directly.
