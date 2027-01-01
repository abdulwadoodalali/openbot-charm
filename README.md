# OpenBot Charm

**[Release 0.4.9](docs/release.md)** · Firmware and phone companion developer preview.

**A voice companion for OpenBot on ESP32 (tested on LILYGO T-Watch S3).** Pick an agent, hold to talk and get an answer on your wrist.

![OpenBot Charm hero](docs/showcase/01-hero.png)
![Press to speak, streaming reply, and task progress](docs/showcase/02-voice-flow.png)
![Crew working status](docs/showcase/03-crew-working.png)
![Phone-configured light theme and widgets](docs/showcase/04-themes-widgets.png)
![Skydive mode and voice draft capture](docs/showcase/05-skydive.png)

*Press to speak · Live wrist transcript · Streaming reply · Task progress*

These 1920 × 1080 showcase cards frame v40 firmware renders with sample data (native 240 × 240 captures live in [docs/screens/v40](docs/screens/v40)).

## What fits on a wrist?

Tilt the watch and the little characters roll into place. Tap one to open its chat. When you want a quieter screen, tap the eyes at the top. They change shape and color when Chief is busy or needs an answer.

Imagine asking a design agent for two sketches. You can put your phone away. When the agent asks which one to refine, tap **Moon** or hold and say “Try the moon with a thinner outline.” The watch sends the reply back to the same question.

## Architecture

```mermaid
flowchart TB
  subgraph Watch["ESP32 Watch (tested on LILYGO T-Watch S3)"]
    UI["Home Eyes & Agent Crew (240x240)"]
    Voice["Voice Capture & Live Transcript"]
    Controls["Tap Replies & Button Agent Switch"]
    Sky["Skydive Screen (Swipe Flip + Dictate)"]
  end

  subgraph Phone["Phone Companion App"]
    Config["Themes, Light Mode & Widgets (CPU %, Countdowns)"]
  end

  subgraph Transport["Local Transport"]
    Relay["ESP-Iris & Encrypted Second Wi-Fi Relay"]
  end

  subgraph Mac["Mac Host Bridge"]
    STT["Speech Transcription"]
    Router["Request & Reply Router"]
    Drafts["Mac Review Drafts (Skydive)"]
  end

  subgraph OpenBot["OpenBot Agent Crew"]
    Chief["Chief of Staff"]
    Crew["Specialist Agents (X, Prototype Builder, etc.)"]
    Plans["Streaming Replies & Task Progress"]
  end

  Phone -->|"Sync themes & widgets"| Router
  Router -->|"Push theme & widget updates"| Relay
  Voice -->|"Audio stream"| Relay
  Controls -->|"Tap / agent switch"| Relay
  Sky -->|"Dictated draft"| Relay
  Relay --> STT
  STT --> Router
  Router -->|"Agent requests (no sensitive approvals by voice)"| Chief
  Chief <--> Crew
  Chief --> Plans
  Plans -->|"Streaming text & task steps"| Relay
  Relay -->|"Render captions, replies & status"| UI
  Router -->|"Drafts for review"| Drafts
```

## Try it without a watch

On macOS with a C++17 compiler and Make, run the input tests from the repository root.

```sh
make test
```

To regenerate the gallery, install Pillow in a Python 3 environment and run the simulator.

```sh
python3 -m pip install Pillow
make gallery
```

| Explore | Start here |
| --- | --- |
| Touch, display and audio | [Board support](s3/main/board.h) |
| Motion and agent selection | [Gravity](s3/main/gravity.inc) and [characters](s3/main/pile.inc) |
| Chat, tasks and replies | [Watch interface](s3/main/face.cpp) |
| Reproducible screenshots | [Scripted gestures](tests/gallery.cpp) |
| Hardware and pairing | [Developer notes](docs/device.md) |
| Phone companion app | [Expo app, pairing and screenshots](apps/watch-app/README.md#screenshots) |

## Project status

This is a **device-side developer preview**. The working prototype uses a separate Mac bridge for speech, OpenBot delivery and optional TerpPilot requests. That bridge and personal settings are excluded from this snapshot. A fresh watch cannot connect to OpenBot from this checkout alone.

Read the [release checklist and credits](docs/release.md) before sharing or flashing. Included third-party code and fonts keep their own licenses, listed in the [third-party notices](THIRD_PARTY_NOTICES.md). No project-wide license has been selected yet.
