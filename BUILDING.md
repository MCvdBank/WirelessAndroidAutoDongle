# Building Wireless Android Auto Dongle

This repository contains a docker setup to make the build process easy. On Windows you can also [build in WSL](#build-on-windows-with-wsl) with one command, without Docker.

If you choose to build without Docker, refer [the Buildroot user manual
](https://buildroot.org/downloads/manual/manual.html) for more details on dependencies and setup.

## Clone
```shell
$ git clone --recurse-submodules https://github.com/MCvdBank/WirelessAndroidAutoDongle
```

## Build with Docker
```shell
$ docker compose run --rm rpi4 # See docker-compose.yml for available options.
```

You can use `rpi0w`, `rpi02w`, `rpi3a`, `rpi4` or `rpi5` to build and generate an sdcard image. Once the build is successful, it'll copy the generated sdcard image in `images/` directory.

You can also use the `bash` service for more control over the build process and experimentation.

```shell
$ docker compose run --rm bash
```

## Build with manual setup
Once you have a recursive clone, you can manually build using the following set of commands.

```shell
$ cd buildroot
$ make BR2_EXTERNAL=../aa_wireless_dongle/ O=output/rpi0w raspberrypi0w_defconfig # Change output and defconfig for your board
$ cd output/rpi0w
$ make
```

When successful, this should generate the sd card image at `images/sdcard.img` in your output directory. See the "Install and Run" instructions in the [README](README.md) to use this image.

Use one of the following defconfig for the board you intend to use:
- `raspberrypi0w_defconfig` - Raspberry Pi Zero W
- `raspberrypizero2w_defconfig` - Raspberry Pi Zero 2 W
- `raspberrypi3a_defconfig` - Raspberry Pi 3A+
- `raspberrypi4_defconfig` - Raspberry Pi 4
- `raspberrypi5_defconfig` - Raspberry Pi 5

## Build on Windows with WSL
[`scripts/wsl-build.sh`](scripts/wsl-build.sh) sets up an Ubuntu WSL distro and builds the image with one command. You need about 20 GB of free disk space. The first build downloads and compiles the toolchain, kernel and all packages, so it can take a few hours. Later builds only rebuild what changed.

### 1. Create the distro (once)
In PowerShell:

```powershell
wsl --install -d Ubuntu-24.04
```

When it starts, choose a Linux username and password, then type `exit`.

### 2. Clone the repository on Windows (once)
```powershell
git clone https://github.com/MCvdBank/WirelessAndroidAutoDongle
```

The Buildroot submodule is not needed in the Windows clone, the script fetches it in WSL.

### 3. Build
In PowerShell, from the root of the Windows clone:

```powershell
wsl -d Ubuntu-24.04 -u root -- bash scripts/wsl-build.sh rpi02w
```

Use `rpi0w`, `rpi02w`, `rpi3a`, `rpi4` or `rpi5` for your board. When the build is successful, the image is in the `images\` folder of the Windows clone, for example `images\aawg-rpi02w-sdcard.img`. Write it to the SD card with Raspberry Pi Imager ("Use custom") or balenaEtcher, and follow the [README](README.md#install-and-run).

The script:
- Installs the missing build dependencies.
- Disables `systemd-timesyncd`. WSL already keeps the clock in sync with Windows, and the two together make the clock jump, which breaks the build.
- Clears the Windows `PATH` that WSL adds for the build, because Buildroot refuses to build when `PATH` contains spaces.
- Copies the commit checked out in the Windows clone into a Linux clone in `/opt/aawg/WirelessAndroidAutoDongle`, and builds there. Building directly under `/mnt/c` is very slow, and Windows line endings break the build. Uncommitted changes in the Windows clone are not included, commit them first. Set `AAWG_BUILD_DIR` to use a different directory.
- Builds and copies the image to `images\`. The build log is in `/opt/aawg/WirelessAndroidAutoDongle/buildroot/output/<board>/build.log`.

If the build stops (an error, a closed window or a restart), run the same command again. It continues where it stopped.

Buildroot does not pick up changes to the defconfigs or the kernel config in a build that already ran, and does not remove packages that were dropped. After such changes, for example when switching to a branch that changes them, add `clean` to rebuild everything. This keeps the downloaded sources, but takes as long as the first build:

```powershell
wsl -d Ubuntu-24.04 -u root -- bash scripts/wsl-build.sh rpi02w clean
```

### Troubleshooting WSL builds
Open a root shell in the distro with `wsl -d Ubuntu-24.04 -u root` and go to the output directory with `cd /opt/aawg/WirelessAndroidAutoDongle/buildroot/output/<board>` to run the commands below.

- **`newly created file is older than distributed files! Check your system clock`**: the clock jumped during the build. Check that `systemctl is-enabled systemd-timesyncd` says `disabled`. Then delete the failed package's build directory and run the script again, for example for `host-util-linux`:
  ```shell
  # make host-util-linux-dirclean
  ```
- **`Cannot resolve github.com`** or downloads fail with **`Temporary failure in name resolution`**: DNS in WSL is not working, often because of a VPN. Use public DNS servers:
  ```shell
  # printf '[network]\ngenerateResolvConf=false\n' >> /etc/wsl.conf
  # rm -f /etc/resolv.conf
  # printf 'nameserver 1.1.1.1\nnameserver 8.8.8.8\n' > /etc/resolv.conf
  ```
  If WSL still replaces `/etc/resolv.conf` at startup, run the last two commands again before each build.
- **Out of disk space**: the output directory for one board takes about 15 GB. Remove output directories of boards you no longer build with `rm -rf /opt/aawg/WirelessAndroidAutoDongle/buildroot/output/<board>`. The downloaded sources in `buildroot/dl` are shared between boards.
- **Building by hand**: the Linux clone is a normal checkout, so you can also follow [Build with manual setup](#build-with-manual-setup) in it, for example to run `make menuconfig`. Run `export PATH=/usr/sbin:/usr/bin:/sbin:/bin` first.
