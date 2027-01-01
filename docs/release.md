# Charm 0.4.9

The first semantic release maps Waveshare build 49 to tag `v0.4.9`. This repository includes the T-Watch S3 firmware (device build 20) and the companion app. The Waveshare source is outside this snapshot.

The startup log prints the release and device build separately. Keep `PROJECT_VER` numeric for device updates and bridge feature checks. Each board advances its own build counter.

For each release, update `CHARM_VERSION` in the firmware CMake project and the companion version in `app.json`, `package.json` and both root entries in `package-lock.json`. Run `make test` and tag the checked commit as `vMAJOR.MINOR.PATCH`. The next compatible fix is `0.4.10`.

## Before public release

- [x] Generate the four screens from sample data and run the desktop reply tests.
- [x] Identify the Halo renderer source and include its MIT license.
- [ ] Confirm rights to the character artwork and OpenBot branding. Choose a license for original work.
- [ ] Package the host bridge with configurable agent mapping, speech settings and a sample configuration free of personal data.
- [ ] Provide first-run Wi-Fi setup, pairing, recovery and an explicit network privacy guide.
- [ ] Build from a clean checkout, verify on a spare watch and test a spoken request through to its reply.
- [ ] Review the full Git history for secrets and private data before changing visibility.

## Credits

- [ESP-Iris](https://github.com/esp-mosaico/esp-mosaico-utils/tree/6dd96954673960832a04c0d0b315a72cff4a69e6/ESP-Iris) supplies the external transport component under Apache 2.0.
- The display and drawing layers are a modified port of [HaloWatch](https://github.com/PopaSpinka/HaloWatch) by PopaSpinka, under the [MIT license](licenses/HaloWatch-MIT.txt).
- The generated font data uses Inter Display. See the [Inter license](licenses/Inter-OFL.txt).
- [Meta Muse Gadgets](https://github.com/meta/muse-gadget-sdk) inspired the gallery and project guide layout. Charm uses its own watch integration.
