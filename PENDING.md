# Pending Features

Features discussed but not yet implemented, tracked for future development.

## 1. Thumbnails (Companion App)

Setting custom thumbnails per platform requires REST API calls:
- YouTube: YouTube Data API v3 (`thumbnails.set`)
- Facebook: Graph API
- Twitch: Helix API
- TikTok, Kick, Instagram, X, LinkedIn: various APIs

This belongs in the **companion web app** (`@crypto-lunaticos/obs-service`), not the native plugin, because RTMP does not support thumbnail metadata. The native plugin would receive the thumbnail URL/command via the bridge endpoint.

## 2. YouTube Metadata via API

The native plugin stores title/category/description fields per platform but currently cannot send them to YouTube/other platforms. For YouTube, the user must configure these in YouTube Studio. Future work:
- YouTube Data API v3 integration in companion app
- Set title, description, privacy status, scheduled start time via API
- Other platforms as their APIs allow

## 3. Encrypted Credential Storage

Stream keys are currently stored in plain-text JSON at:
`%APPDATA%\obs-studio\plugin_config\crypto-lunaticos\multistream.json`

Future:
- Windows Data Protection API (DPAPI) for encryption at rest
- Optional master password
- Keychain/libsecret for Linux/macOS

## 4. Platform API Scheduled Streams

The native scheduler starts the RTMP push at a given time. But platforms like YouTube support "scheduled events" where the live appears before the broadcaster goes live (countdown, premiere). This requires:
- YouTube Data API to create a scheduled liveBroadcast
- Associate the stream with the scheduled event
- Other platforms' equivalent APIs

## 5. Per-Platform Reconnect Strategy

Currently all platforms use the same reconnect settings (10 retries, 5s delay). Future:
- Custom reconnect per platform
- Exponential backoff
- Auto-disable after N consecutive failures

## 6. Connection Health Dashboard

- Per-platform bitrate graphs
- Dropped frames counter in real-time
- Latency monitor
- Server region selection
