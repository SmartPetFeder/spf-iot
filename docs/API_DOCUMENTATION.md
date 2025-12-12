# PetFeeder API Documentation

Complete reference for the PetFeeder REST API with interactive Swagger UI.

## 📚 Interactive Documentation

Access the interactive Swagger UI documentation at:

**Development**: `http://localhost:3000/api-docs`
**Production**: `https://api.petfeeder.com/api-docs`

The Swagger UI provides:
- ✅ Interactive API testing
- ✅ Request/response examples
- ✅ Schema definitions
- ✅ Authentication testing
- ✅ Try it out functionality

## 🔗 Quick Links

- **Swagger UI**: `/api-docs`
- **OpenAPI JSON Spec**: `/api-docs.json`
- **API Info Endpoint**: `/api/v1`
- **Health Check**: `/health`

## 🔐 Authentication

The PetFeeder API uses JWT (JSON Web Tokens) for authentication.

### Getting Started

1. **Register** a new account or **login** with existing credentials
2. Receive an `access_token` in the response
3. Include the token in the `Authorization` header for protected routes

### Header Format

```
Authorization: Bearer <your_access_token>
```

### Example

```bash
curl -H "Authorization: Bearer eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..." \
  http://localhost:3000/api/v1/devices
```

### Token Lifecycle

- **Access Token**: Expires in 15 minutes
- **Refresh Token**: Expires in 7 days
- Store tokens securely (use httpOnly cookies or secure storage)

## 📋 API Endpoints

### Authentication

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| POST | `/api/v1/auth/register` | Register new user | No |
| POST | `/api/v1/auth/login` | Login with credentials | No |
| GET | `/api/v1/auth/profile` | Get current user profile | Yes |
| PUT | `/api/v1/auth/profile` | Update user profile | Yes |
| POST | `/api/v1/auth/logout` | Logout current session | Yes |

### Devices

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| GET | `/api/v1/devices` | List all user devices | Yes |
| POST | `/api/v1/devices` | Register new device | Yes |
| GET | `/api/v1/devices/:id` | Get device details | Yes |
| PUT | `/api/v1/devices/:id` | Update device settings | Yes |
| DELETE | `/api/v1/devices/:id` | Remove device | Yes |
| POST | `/api/v1/devices/:id/dispense` | Trigger manual feeding | Yes |
| PUT | `/api/v1/devices/:id/food-level` | Update food level | Yes |
| GET | `/api/v1/devices/:id/alerts` | Get device alerts | Yes |

### Schedules

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| GET | `/api/v1/devices/:deviceId/schedules` | List schedules | Yes |
| POST | `/api/v1/devices/:deviceId/schedules` | Create schedule | Yes |
| GET | `/api/v1/devices/:deviceId/schedules/:id` | Get schedule details | Yes |
| PUT | `/api/v1/devices/:deviceId/schedules/:id` | Update schedule | Yes |
| DELETE | `/api/v1/devices/:deviceId/schedules/:id` | Delete schedule | Yes |
| PATCH | `/api/v1/devices/:deviceId/schedules/:id/toggle` | Toggle schedule on/off | Yes |

### Analytics

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| GET | `/api/v1/devices/:deviceId/history` | Get feeding history | Yes |
| GET | `/api/v1/devices/:deviceId/analytics/daily` | Get daily analytics | Yes |
| GET | `/api/v1/devices/:deviceId/analytics/weekly` | Get weekly analytics | Yes |
| GET | `/api/v1/devices/:deviceId/analytics/monthly` | Get monthly analytics | Yes |
| GET | `/api/v1/devices/:deviceId/analytics/summary` | Get analytics summary | Yes |

### Notifications

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| POST | `/api/v1/notifications/register-token` | Register FCM token | Yes |
| POST | `/api/v1/notifications/unregister-token` | Unregister FCM token | Yes |
| POST | `/api/v1/notifications/test` | Send test notification | Yes |
| GET | `/api/v1/notifications/preferences` | Get notification settings | Yes |
| PUT | `/api/v1/notifications/preferences` | Update notification settings | Yes |

## 📖 Request/Response Examples

### Register User

**Request:**
```http
POST /api/v1/auth/register
Content-Type: application/json

{
  "email": "user@example.com",
  "password": "SecurePass123!",
  "first_name": "John",
  "last_name": "Doe"
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "user": {
      "_id": "507f1f77bcf86cd799439011",
      "email": "user@example.com",
      "first_name": "John",
      "last_name": "Doe",
      "preferences": {
        "timezone": "UTC",
        "language": "en",
        "theme": "system"
      },
      "created_at": "2025-11-18T10:00:00.000Z"
    },
    "access_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "refresh_token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
  }
}
```

### Create Feeding Schedule

**Request:**
```http
POST /api/v1/devices/PETFEEDER_001/schedules
Authorization: Bearer <token>
Content-Type: application/json

{
  "name": "Morning Feeding",
  "time": "08:00",
  "days": [1, 2, 3, 4, 5],
  "portion_ms": 10000,
  "enabled": true
}
```

**Response:**
```json
{
  "success": true,
  "data": {
    "_id": "507f1f77bcf86cd799439012",
    "device_id": "PETFEEDER_001",
    "name": "Morning Feeding",
    "time": "08:00",
    "days": [1, 2, 3, 4, 5],
    "portion_ms": 10000,
    "enabled": true,
    "created_at": "2025-11-18T10:00:00.000Z"
  }
}
```

### Get Daily Analytics

**Request:**
```http
GET /api/v1/devices/PETFEEDER_001/analytics/daily?date=2025-11-18
Authorization: Bearer <token>
```

**Response:**
```json
{
  "success": true,
  "data": {
    "date": "2025-11-18",
    "total_feedings": 12,
    "feedings_by_hour": [
      { "hour": 8, "count": 2 },
      { "hour": 12, "count": 3 },
      { "hour": 18, "count": 2 }
    ],
    "total_amount_ms": 120000,
    "by_type": {
      "manual": 2,
      "scheduled": 8,
      "remote": 2
    }
  }
}
```

## 🔧 Data Models

### User Schema

```typescript
{
  _id: string;
  email: string;
  first_name: string;
  last_name: string;
  fcm_tokens?: string[];
  preferences: {
    timezone: string;
    language: string;
    theme: 'light' | 'dark' | 'system';
    notifications: {
      email: boolean;
      push: boolean;
      low_food: boolean;
      offline: boolean;
      malfunction: boolean;
    };
  };
  created_at: Date;
  updated_at: Date;
}
```

### Device Schema

```typescript
{
  _id: string;
  device_id: string;
  owner_id: string;
  shared_with: string[];
  name: string;
  location: string;
  timezone: string;
  serving_size_default: number;
  food_level_threshold: number;
  status: {
    online: boolean;
    wifi_signal: number;
    uptime: number;
    firmware_version: string;
    food_level: number;
  };
  last_seen: Date;
  created_at: Date;
  updated_at: Date;
}
```

### Schedule Schema

```typescript
{
  _id: string;
  device_id: string;
  name: string;
  time: string; // HH:MM format
  days: number[]; // 0-6 (Sunday-Saturday)
  portion_ms: number;
  enabled: boolean;
  created_at: Date;
  updated_at: Date;
}
```

## ⚠️ Error Handling

### Error Response Format

```json
{
  "success": false,
  "error": "Error Type",
  "message": "Detailed error message"
}
```

### Common Error Codes

| Status Code | Error Type | Description |
|-------------|------------|-------------|
| 400 | Bad Request | Invalid input data |
| 401 | Unauthorized | Missing or invalid authentication |
| 403 | Forbidden | Insufficient permissions |
| 404 | Not Found | Resource not found |
| 409 | Conflict | Resource already exists |
| 422 | Validation Error | Input validation failed |
| 429 | Too Many Requests | Rate limit exceeded |
| 500 | Internal Server Error | Server error |

### Example Error Response

```json
{
  "success": false,
  "error": "Validation Error",
  "message": "Invalid email format"
}
```

## 🚀 Rate Limiting

The API implements rate limiting to prevent abuse:

- **Authentication endpoints**: 5 requests per 15 minutes per IP
- **General API endpoints**: 100 requests per 15 minutes per user
- **WebSocket connections**: 10 connections per user

### Rate Limit Headers

```
X-RateLimit-Limit: 100
X-RateLimit-Remaining: 95
X-RateLimit-Reset: 1637337600
```

## 🌐 WebSocket API

Real-time updates are available via WebSocket connections.

### Connection

```javascript
const socket = io('ws://localhost:3000', {
  auth: {
    token: 'your_access_token'
  }
});
```

### Events

**Join Device Room:**
```javascript
socket.emit('join:device', 'PETFEEDER_001');
```

**Listen for Updates:**
```javascript
socket.on('device:status', (data) => {
  console.log('Device status updated:', data);
});

socket.on('device:feeding', (data) => {
  console.log('Feeding event:', data);
});

socket.on('device:alert', (data) => {
  console.log('Alert received:', data);
});
```

## 📝 Best Practices

### Security

1. **Always use HTTPS** in production
2. **Store tokens securely** (httpOnly cookies, secure storage)
3. **Never expose tokens** in URLs or logs
4. **Implement token refresh** before expiration
5. **Use environment-specific** API URLs

### Performance

1. **Paginate large datasets** using `limit` and `offset` parameters
2. **Cache frequently accessed data** when possible
3. **Use WebSockets** for real-time updates instead of polling
4. **Batch requests** when creating multiple resources
5. **Filter data** at the API level rather than client-side

### Reliability

1. **Implement retry logic** with exponential backoff
2. **Handle network errors** gracefully
3. **Validate input** before sending requests
4. **Check response status** codes
5. **Use timeouts** to prevent hanging requests

## 🧪 Testing the API

### Using Swagger UI

1. Navigate to `/api-docs`
2. Click "Authorize" button
3. Enter your JWT token
4. Click "Authorize"
5. Try out any endpoint

### Using cURL

```bash
# Register
curl -X POST http://localhost:3000/api/v1/auth/register \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com","password":"Test123!","first_name":"Test","last_name":"User"}'

# Login
curl -X POST http://localhost:3000/api/v1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"email":"test@example.com","password":"Test123!"}'

# Get Devices (with token)
curl -X GET http://localhost:3000/api/v1/devices \
  -H "Authorization: Bearer YOUR_TOKEN"
```

### Using Postman

1. Import the OpenAPI spec from `/api-docs.json`
2. Set up an environment with your API base URL
3. Add authentication token to Authorization header
4. Test endpoints

## 📚 Additional Resources

- [Swagger UI Documentation](https://swagger.io/docs/open-source-tools/swagger-ui/)
- [OpenAPI Specification](https://swagger.io/specification/)
- [JWT.io](https://jwt.io/) - Decode and verify JWT tokens
- [Postman](https://www.postman.com/) - API testing tool

## 🆘 Support

For API-related issues:

1. Check the interactive Swagger docs at `/api-docs`
2. Review error messages in response body
3. Check server logs for detailed error information
4. Create an issue on GitHub with:
   - Request method and endpoint
   - Request headers and body
   - Response status and body
   - Expected vs actual behavior

## 📄 API Versioning

Current Version: **v1**

Base URL: `/api/v1`

Future versions will be released as `/api/v2`, `/api/v3`, etc., with backward compatibility maintained for at least 6 months after a new version release.

---

*Last Updated: 2025-11-18*
*API Version: 1.0.0*
*Documentation Version: 1.0.0*
