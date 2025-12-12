# Push Notifications Setup Guide

This guide explains how to set up push notifications for the PetFeeder mobile app.

## Prerequisites

- Firebase account
- Firebase project created
- iOS and Android apps registered in Firebase project

## Backend Setup

### 1. Install Firebase Admin SDK

```bash
cd backend
npm install firebase-admin
```

### 2. Get Firebase Service Account Key

1. Go to Firebase Console → Project Settings → Service Accounts
2. Click "Generate New Private Key"
3. Download the JSON file
4. Set the environment variable:

```bash
export FIREBASE_SERVICE_ACCOUNT='<paste the entire JSON content here>'
```

Or add to `.env` file:

```env
FIREBASE_SERVICE_ACCOUNT={"type":"service_account","project_id":"..."}
```

## Mobile App Setup

### 1. Install Required Packages

```bash
cd mobile
npm install @react-native-firebase/app @react-native-firebase/messaging
npm install @react-native-async-storage/async-storage
```

### 2. iOS Configuration

#### 2.1 Install CocoaPods

```bash
cd ios
pod install
cd ..
```

#### 2.2 Add GoogleService-Info.plist

1. Download `GoogleService-Info.plist` from Firebase Console
2. Place it in `mobile/ios/` directory
3. Add to Xcode project

#### 2.3 Enable Push Notifications in Xcode

1. Open `mobile/ios/PetFeeder.xcworkspace`
2. Select project → Signing & Capabilities
3. Click "+ Capability" → Push Notifications
4. Click "+ Capability" → Background Modes
5. Check "Remote notifications"

#### 2.4 Upload APNs Certificate to Firebase

1. Generate APNs certificate in Apple Developer Portal
2. Upload to Firebase Console → Project Settings → Cloud Messaging

### 3. Android Configuration

#### 3.1 Add google-services.json

1. Download `google-services.json` from Firebase Console
2. Place it in `mobile/android/app/` directory

#### 3.2 Update build.gradle

Add to `mobile/android/build.gradle`:

```gradle
buildscript {
  dependencies {
    classpath 'com.google.gms:google-services:4.3.15'
  }
}
```

Add to `mobile/android/app/build.gradle`:

```gradle
apply plugin: 'com.google.gms.google-services'

dependencies {
  implementation platform('com.google.firebase:firebase-bom:32.0.0')
}
```

#### 3.3 Update AndroidManifest.xml

Add to `mobile/android/app/src/main/AndroidManifest.xml`:

```xml
<manifest>
  <uses-permission android:name="android.permission.POST_NOTIFICATIONS" />

  <application>
    <!-- Firebase Messaging Service -->
    <service
      android:name="io.invertase.firebase.messaging.RNFirebaseMessagingService"
      android:exported="false">
      <intent-filter>
        <action android:name="com.google.firebase.MESSAGING_EVENT" />
      </intent-filter>
    </service>
  </application>
</manifest>
```

## Testing Push Notifications

### 1. Test from Mobile App

1. Open the app
2. Navigate to Settings → Notifications
3. Enable notification permission if prompted
4. Tap "Send Test Notification"
5. You should receive a notification

### 2. Test from Firebase Console

1. Go to Firebase Console → Cloud Messaging
2. Click "Send your first message"
3. Enter notification title and text
4. Select your app
5. Send test message to FCM token (you can get this from device logs)

### 3. Test from Backend

Use curl to test the notification endpoint:

```bash
curl -X POST http://localhost:3000/api/v1/notifications/test \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_ACCESS_TOKEN"
```

## Notification Types

The app handles the following notification types:

1. **Low Food Alert** - Triggered when food level drops below threshold
2. **Feeding Notification** - Sent after successful feeding event
3. **Device Offline** - When a device disconnects
4. **Schedule Reminder** - Upcoming scheduled feeding

## Customization

### Notification Channels (Android)

The app uses a notification channel called `petfeeder_alerts`. You can customize it in the notification service:

```typescript
android: {
  priority: 'high',
  notification: {
    sound: 'default',
    channelId: 'petfeeder_alerts',
  },
}
```

### Notification Sounds

To use custom notification sounds:

1. Add sound file to `android/app/src/main/res/raw/` (Android)
2. Add sound file to Xcode project (iOS)
3. Update notification payload:

```typescript
sound: 'custom_sound.mp3'
```

## Troubleshooting

### Notifications not received on iOS

- Check APNs certificate is valid and uploaded to Firebase
- Ensure app has notification permission
- Check device is not in Do Not Disturb mode
- Verify GoogleService-Info.plist is correctly added

### Notifications not received on Android

- Check google-services.json is correctly placed
- Ensure POST_NOTIFICATIONS permission is granted (Android 13+)
- Verify Firebase Cloud Messaging is enabled in project
- Check device has Play Services installed

### Token registration fails

- Ensure Firebase is correctly initialized
- Check network connectivity
- Verify backend API endpoint is accessible
- Look for errors in console logs

## Production Considerations

1. **Rate Limiting**: Implement rate limiting for notifications to avoid spam
2. **Batching**: Batch multiple notifications to reduce API calls
3. **Analytics**: Track notification delivery and open rates
4. **A/B Testing**: Test different notification messages
5. **Localization**: Support multiple languages for notifications
6. **Silent Notifications**: Use data-only messages for background updates

## Security

- Never expose Firebase server key in client code
- Store service account JSON securely (use environment variables)
- Validate FCM tokens before sending notifications
- Implement user consent for notifications (GDPR compliance)
- Allow users to opt-out of specific notification types

## References

- [Firebase Cloud Messaging Documentation](https://firebase.google.com/docs/cloud-messaging)
- [React Native Firebase Documentation](https://rnfirebase.io/)
- [APNs Documentation](https://developer.apple.com/documentation/usernotifications)
- [Android Notification Channels](https://developer.android.com/training/notify-user/channels)

## Support

For issues or questions:
1. Check Firebase Console logs
2. Review device logs (React Native Debugger)
3. Check backend logs for notification errors
4. Create an issue on GitHub
