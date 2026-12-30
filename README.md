# OpenBot Charm

**A voice companion for OpenBot on the LILYGO T-Watch S3.** Pick an agent, hold to talk and get an answer on your wrist.

<p align="center">
  <img src="docs/screens/crew.png" width="23%" alt="Five colorful agents settled at the bottom of the watch">
  <img src="docs/screens/home.png" width="23%" alt="Two quiet eyes in idle mode">
  <img src="docs/screens/ask.png" width="23%" alt="Chief asks which sketch to refine, Moon or Sun">
  <img src="docs/screens/voice.png" width="23%" alt="Listening to a spoken reply">
</p>

*Choose an agent · Glance at its eyes · Tap an answer · Hold to speak*

These 240 × 240 screenshots come from the version 20 watch renderer running on a desktop with sample conversations.

## What fits on a wrist?

Tilt the watch and the little characters roll into place. Tap one to open its chat. When you want a quieter screen, tap the eyes at the top. They change shape and color when Chief is busy or needs an answer.

Imagine asking a design agent for two sketches. You can put your phone away. When the agent asks which one to refine, tap **Moon** or hold and say “Try the moon with a thinner outline.” The watch sends the reply back to the same question.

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

## Showcase (v40)

High-resolution 1920 × 1080 showcase cards built from v40 firmware renders with sample data (native 240 × 240 captures live in [docs/screens/v40](docs/screens/v40)):

![OpenBot Charm hero](docs/showcase/01-hero.png)
![Press to speak, streaming reply, and task progress](docs/showcase/02-voice-flow.png)
![Crew working status](docs/showcase/03-crew-working.png)
![Phone-configured light theme and widgets](docs/showcase/04-themes-widgets.png)
![Skydive mode and voice draft capture](docs/showcase/05-skydive.png)

## Project status

This is a **device-side developer preview**. The working prototype uses a separate Mac bridge for speech, OpenBot delivery and optional TerpPilot requests. That bridge and personal settings are excluded from this snapshot. A fresh watch cannot connect to OpenBot from this checkout alone.

Read the [release checklist and credits](docs/release.md) before sharing or flashing. Included third-party code and fonts keep their own licenses, listed in the [third-party notices](THIRD_PARTY_NOTICES.md). No project-wide license has been selected yet.
