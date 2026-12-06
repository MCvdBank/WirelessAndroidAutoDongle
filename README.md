# Wireless Android Auto Dongle

A DIY wireless Android Auto adapter, built with a Raspberry Pi, for cars that only support wired Android Auto.

This repository contains the Buildroot setup that builds the SD card image for the adapter.

## Features
- Native wireless Android Auto connection to the phone, no extra app needed on the phone.
- Passes all Android Auto traffic through unchanged, for a seamless and safe experience.
- Fast startup, usually connected within about 20 seconds.
- Supports several Raspberry Pi boards.

## Supported hardware
This is currently tested and built for the following Raspberry Pi boards, which support USB OTG:
- **Raspberry Pi Zero W**
- **Raspberry Pi Zero 2 W**
- **Raspberry Pi 3 A+** _(the Raspberry Pi 3 B+ is not supported, it has no USB OTG)_
- **Raspberry Pi 4**

Other hardware could be supported in the future if it meets these requirements:
- Supports USB OTG (gadget mode).
- Has Wifi and Bluetooth, built in or external.
- Can run on the power the car's USB port provides.

## Install and run
[Build an SD card image](BUILDING.md) for your board, then write it to the SD card with your favorite tool, for example Raspberry Pi Imager ("Use custom") or balenaEtcher. On Windows, [BUILDING.md](BUILDING.md#build-on-windows-with-wsl) has the steps to build in WSL.

The [pre-built images from the original project](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/releases) do not include the [changes in this repository](#changes-compared-with-the-original-project).

You may want to change the country code and other settings, see [Configuration](#configuration).

### First-time connection
- Connect the phone to the head unit with a USB cable and make sure Android Auto starts. Disconnect the phone.
- Connect the board to the car. Use a data cable, and the board's USB OTG port:
    - On the **Raspberry Pi Zero W** and **Raspberry Pi Zero 2 W**: the second micro USB port, marked "USB", not "PWR".
    - On the **Raspberry Pi 3 A+**: the only USB-A port, with a USB-A to USB-A cable.
    - On the **Raspberry Pi 4**: the USB-C port normally used to power the board.
- Open the Bluetooth settings on your phone and pair the new device called `AndroidAuto-Dongle-*` or `WirelessAADongle-*`.
- The phone then connects to the dongle over Wifi, the dongle connects to the head unit over USB, and Android Auto starts on the car screen.
- Once it works, put the SD card in your computer, open the `WirelessAA` drive and set `AAWG_PAIRING_MODE=0` in `aawgd.conf` (see [Configuration](#configuration)). Paired phones keep connecting, but nobody else can pair with the dongle. A new dongle is in pairing mode, so until you do this anyone nearby can pair with it.

To pair another phone later, set `AAWG_PAIRING_MODE=1` again for the time it takes to pair.

### Subsequent connections
From then on, the dongle connects to the phone and starts Android Auto automatically.

Make sure Bluetooth and Wifi are on on the phone.

## Configuration
Once the image is on the SD card, the SD card shows up as a drive called `WirelessAA`.

Edit the `aawgd.conf` file on the `WirelessAA` drive with a text editor to change the settings. The file lists all settings with their explanations.

## Changes compared with the original project

### Security
- **Pairing:** new phones can only pair while `AAWG_PAIRING_MODE=1`, which is the default so a new dongle can be set up straight away. Set it to `0` after pairing. Then the dongle is not pairable, ignores connections from phones that are not paired, and only sends the Wifi details to paired phones.
- **SSH:** off by default. When enabled, it only accepts the public key set in `AAWG_SSH_AUTHORIZED_KEY`. Password login is disabled and root has no password.
- **USB:** the head unit only sees an empty, read-only folder over MTP instead of the dongle's file system.
- **Console:** there is no login prompt on the HDMI output.
- **Bluetooth:** another device can't silently take over a paired phone's place by re-pairing with the same address.

### Reliability and speed
- **USB driver startup order:** the USB controller is started right before the dongle connects to the head unit, instead of while it boots. This stops head units from potentially showing a USB access error on every connection, and from no longer responding to the dongle after a few connections. See [below](#the-head-unit-shows-a-usb-access-error-or-android-auto-stops-starting-until-the-car-is-restarted).
- **Faster startup and connection:** a shorter boot, faster Bluetooth and Wifi connections, and a smaller daemon.
- **Logs on the SD card:** with `AAWG_PERSIST_LOGS=1`, the logs are kept on the SD card, so problems that come and go can be looked at later. See [Getting logs](#getting-logs).

## Troubleshoot

### Common issues

#### Bluetooth and Wifi seem connected, but the phone is stuck at "Looking for Android Auto"
This is usually caused by a bad USB cable, or by the wrong USB port on the board. Make sure that:
1. The cable is a good quality data cable, not a charge-only cable.
2. You're using the board's USB OTG port, not the power-only port.

#### "Device not responding" error on the head unit
Make sure that "Wireless Android Auto" is enabled in your phone's Android Auto settings. This setting only exists, and is only needed, on some older phones.

#### The head unit shows a USB access error, or Android Auto stops starting until the car is restarted
Starting the USB controller resets it, which looks to the head unit like a device that is plugged in but doesn't respond. Some head units show an error such as "An access error of the USB device has occurred" for that, and after a few of those stop responding to the dongle until the car is restarted. The phone still shows Android Auto as connected, but the head unit never starts it, and the dongle keeps retrying.

The dongle avoids this by starting the USB controller right before it connects to the head unit. This is on by default. If you set `AAWG_USB_LOAD_LATE=0` to make connections about half a second faster and see these errors, remove that setting again.

### Getting logs

#### From the SD card
The easiest way, and it works for problems that come and go:
- Set `AAWG_PERSIST_LOGS=1` in `aawgd.conf` on the `WirelessAA` drive (see [Configuration](#configuration)).
- Use the dongle as usual until the problem happens, then unplug it.
- Put the SD card in your computer and open the `AAWG-LOGS` drive. `messages` is the newest log and `messages.0` to `messages.8` are older ones. Each boot starts with a `Boot <number>` line, and lines with `Timing:` show how long each connection step took.
- On Windows, if the `AAWG-LOGS` drive doesn't show up, give it a drive letter in Disk Management.
- Set `AAWG_PERSIST_LOGS` back to `0` when you're done.

#### Over SSH
You can also log in to the dongle over SSH and look at the logs while it runs.

- If you don't have an SSH key yet, create one on your computer with `ssh-keygen -t ed25519`. The public key is in the `.pub` file it creates (`~/.ssh/id_ed25519.pub`, or `C:\Users\<you>\.ssh\id_ed25519.pub` on Windows).
- Set a fixed Wifi password with `AAWG_WIFI_PASSWORD`, enable SSH with `AAWG_ENABLE_SSH=1`, and put the contents of your public key file in `AAWG_SSH_AUTHORIZED_KEY` (see [Configuration](#configuration)). Remove these settings again when you're done.
- Connect the dongle to the head unit, let it boot and try to connect once. Without `AAWG_PERSIST_LOGS=1` the logs are lost when the dongle is unplugged, so get them soon after you see the problem.
- Connect your computer to the dongle's Wifi (SSID: `AAWirelessDongle`, password: as set in the first step).
- Log in with SSH as `root` at `10.0.0.1`, using your key.
- Look at `/var/log/messages`, which has the most useful logs. You can copy the file and attach it to issues you create.

## Contribute
[Find or create an issue](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/issues) in the original project for bugs or improvements.

Feel free to [create a pull request](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/pulls) to fix issues. See [BUILDING.md](BUILDING.md) for how to build locally.

## Support
Please [consider sponsoring](https://github.com/sponsors/nisargjhaveri) the original project if you find it useful. Even a small donation helps to keep fixing issues and to support more devices and head units in the future.

In any case, don't forget to star the project on GitHub and spread the word if you think it might be useful to someone else.

## Limitations
This is currently tested with a limited set of head units and cars. Let us know if it doesn't work with your head unit.
