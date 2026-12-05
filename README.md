# Wireless Android Auto Dongle

DIY Wireless Android Auto adapter to use with a car that supports only wired Android Auto using a Raspberry Pi.

This repository consists of the buildroot setup to generate an sd card image to create your own Wireless Android Auto adapter.

## Features
- Native Wireless Android Auto connection to the phone, no extra app needed on the phone.
- Passes through all Android Auto traffic without any modifications to ensure seamless and safe experience.
- Fast bootup, connection under 30 seconds.
- Supports multiple boards (Currently multiple Raspberry Pi boards).

## Supported Hardware
This is currently tested and built for the following Raspberry Pi boards supporting USB OTG.
- **Raspberry Pi Zero W**
- **Raspberry Pi Zero 2 W**
- **Raspberry Pi 3 A+** _(Raspberry Pi 3 B+ is not supported due to lack of USB OTG support.)_
- **Raspberry Pi 4**

In theory, this can be extended to more hardware in future with these basic requirements.

- The board should support USB OTG or Gadget mode.
- Has Wifi and Bluetooth. External should also work if not in-built.
- Should be able to operate on power provided by the car.

## Install and run
[Build an sd card image](BUILDING.md) for your board, then install it on the SD card using your favorite tool, for example Raspberry Pi Imager ("Use custom") or balenaEtcher. On Windows, [BUILDING.md](BUILDING.md#build-on-windows-with-wsl) has the steps to build in WSL.

The [pre-built images from the original project](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/releases) do not include the [security changes](#Security) in this repository.

You may want to update the country code and other settings that works best for you. See [Configurations](#Configurations)

### First-time connection
- Connect the phone to headunit via USB cable, make sure Android Auto starts. Disconnect phone.
- Connect the board to the car. Make sure to use a data cable, with the USB OTG enabled port on the board.
    - On **Raspberry Pi Zero W** and **Raspberry Pi Zero 2 W**: Use the second micro-usb port marked "USB" and not "PWR".
    - On **Raspberry Pi 3 A+**: Use the only USB-A port with an USB-A to USB-A cable.
    - On **Raspberry Pi 4**, use the USB-C port used for normally powering the board.
- Open Bluetooth settings and pair the new device called `AndroidAuto-Dongle-*` or `WirelessAADongle-*` on your phone.
- After this phone should automatically connect via Wifi and the dongle will connect to the headunit via USB and start Android Auto on the car screen.
- Once it works, put the SD card in your computer, open the `WirelessAA` drive and set `AAWG_PAIRING_MODE=0` in `aawgd.conf` (see [Configurations](#Configurations)). Paired phones keep connecting, but nobody else can pair with the dongle. A new dongle is in pairing mode, so until you do this anyone nearby can pair with it.

To pair another phone later, set `AAWG_PAIRING_MODE=1` again for the time it takes to pair.

### Subsequent connections
From the next time, it should automatically connect to the phone and start Android Auto.

Make sure your Bluetooth and Wifi are enabled on the phone.

## Configurations

Once the image is installed on the SD card, you can see the SD card as `WirelessAA` drive.

Edit the `aawgd.conf` file inside the `WirelessAA` drive using a text editor to update the configurations. The file contains the possible configuration options with their explanations.

## Security
Compared with the original project, this repository makes these changes:
- **Pairing:** new phones can only pair while `AAWG_PAIRING_MODE=1`, which is the default so a new dongle can be set up straight away. Set it to `0` after pairing. Then the dongle is not pairable, ignores connections from phones that are not paired, and only sends the Wifi details to paired phones.
- **SSH:** off by default. When enabled, it only accepts the public key set in `AAWG_SSH_AUTHORIZED_KEY`. Password login is disabled and root has no password.
- **USB:** the head unit only sees an empty, read-only folder over MTP instead of the dongle's file system.
- **Console:** there is no login prompt on the HDMI output.
- **Bluetooth:** another device can't silently take over a paired phone's place by re-pairing with the same address.


## Troubleshoot

### Common issues

#### Bluetooth and Wifi seems connected, but the phone stuck at "Looking for Android Auto"
The most common issue behind this is either bad USB cable or use of wrong USB port on the device. Make sure:
1. The cable is good quality data cable and not power-only cable
2. You're using the OTG enabled usb port on the board, and not the power-only port.

#### "Device not responding" error on headunit
Make sure that "Wireless Android Auto" is enabled in your phone's Andriod Auto settings. This option is only available and required on some older phones.

### Getting logs

#### From the SD card
The easiest way, and it works for problems that come and go:
- Set `AAWG_PERSIST_LOGS=1` in `aawgd.conf` on the `WirelessAA` drive (see [Configurations](#Configurations)).
- Use the dongle as usual until the problem happens, then unplug it.
- Put the SD card in your computer and open the `AAWG-LOGS` drive. `messages` is the newest log and `messages.0` to `messages.8` are older ones. Each boot starts with a `Boot <number>` line, and lines with `Timing:` show how long each connection step took.
- On Windows, if the `AAWG-LOGS` drive doesn't show up, give it a drive letter in Disk Management.
- Set `AAWG_PERSIST_LOGS` back to `0` when you're done.

#### Over SSH
You can also ssh into the device and look at the logs while it runs.

- If you don't have an SSH key yet, create one on your computer with `ssh-keygen -t ed25519`. The public key is in the `.pub` file it creates (`~/.ssh/id_ed25519.pub`, or `C:\Users\<you>\.ssh\id_ed25519.pub` on Windows).
- Set a static password by setting the `AAWG_WIFI_PASSWORD` config, and enable SSH by setting `AAWG_ENABLE_SSH=1` and the contents of your public key file in `AAWG_SSH_AUTHORIZED_KEY`. See [the instructions to update the configurations](#Configurations). Remove these settings again when you're done.
- Connect the device to the headunit, let it boot and try to connect once. Without `AAWG_PERSIST_LOGS=1` the logs are lost when the dongle is unplugged, so get them soon after you observe the issue.
- Connect to the device using wifi (SSID: AAWirelessDongle, Password: \<as set in the first step>).
- SSH into the device as `root` at `10.0.0.1` using your key. Password login is disabled.
- Once you're in, try to have a look at `/var/log/messages` file, it should have most relevant logs to start with. You can also copy the file and attach to issues you create if any.

## Contribute
[Find or create a new issue](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/issues) for any bugs or improvements.

Feel free to [Create a PR](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle/pulls) to fix any issues. Refer [BUILDING.md](BUILDING.md) for instructions on how to build locally.

## Support 
Please [consider sponsoring](https://github.com/sponsors/nisargjhaveri) if you find the project useful. Even a small donation helps. This will help continuing fixing issues and getting support for more devices and headunit in future.

In any case, don't forget to star on github and spread the word if you think this project might be useful to someone else as well.

## Limitations
This is currently tested with very limited set of headunits and cars. Let me know if it does not work with your headunit.
