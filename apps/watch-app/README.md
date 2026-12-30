# OpenBot Charm phone companion

OpenBot Charm is built for ESP32 and tested on LILYGO T-Watch S3. This Expo app lets you customize watch faces and widgets, change brightness and text size, ping the watch, send a note and preview a screenshot.

## Run locally

Use Node.js and npm with an Expo Go release compatible with Expo SDK 58. Run these commands from the repository root.

```sh
cd apps/watch-app
npm ci
npm start
```

Open the Expo project on your phone. The pairing screen runs without a watch. Pairing and live controls require a separate Mac bridge connected to the watch. This repository excludes the bridge.

## Pair with the bridge

1. Connect the phone and Mac to the same trusted Wi-Fi network. The phone must be able to reach the bridge on TCP port 8790.
2. Request a pairing code in the app. If discovery fails, enter the bridge Mac's hostname or IP address manually.
3. Enter the six-digit code displayed on the watch. Live features depend on the bridge and firmware versions.

The app uses local HTTP and stores its pairing token in AsyncStorage. Use a trusted private network, keep the bridge off the public internet and forget the connection before sharing a phone. Keep pairing data and Wi-Fi credentials out of Git.
