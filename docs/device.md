# Device notes

Built for ESP32 (tested on LILYGO T-Watch S3 with an ESP32-S3, 16 MB flash and a 240 × 240 display). The UI draws bands of pixels so an idle screen can skip redraws.

## Build only

Use an activated ESP-IDF 6.0.3 environment. From the repository root, fetch the pinned ESP-Iris dependency next to the firmware directory.

```sh
git clone https://github.com/esp-mosaico/esp-mosaico-utils.git upstream
git -C upstream checkout 6dd96954673960832a04c0d0b315a72cff4a69e6
cd s3
idf.py -DIDF_TARGET=esp32s3 build
```

The desktop tests exercise the UI. A clean ESP-IDF build of this sanitized snapshot still needs verification.

## Where the work happens

1. The watch records speech, displays captions and associates a follow-up with the agent and question ID.
2. The private host bridge transcribes audio and routes the request. Explicit “TerpPilot” or “on my Mac” requests go through OpenBot to the Mac. Voice cannot approve sensitive actions.
3. OpenBot sends replies and activity updates through the bridge. The watch renders them and handles taps locally.

## Why there is no flash command

The existing installation uses a custom partition layout, paired ESP-Iris transport and OTA rollback checks. The firmware retains the internal project name iris_watch for compatibility. A missing setup record can abort startup.

This copy reads both ssid and wifi as blobs in the watch NVS namespace (device storage). The installed prototype only needed the password blob. The sample roster uses chief as its stable identifier. Host provisioning must account for both changes.

Keep pairing keys and audio out of Git. The TCP link authenticates peers but does not encrypt traffic. Use an isolated trusted network. Do not overwrite an existing device or erase its pairing data for this preview.
