#!/bin/bash

set -u
set -e
set -x

mv ${TARGET_DIR}/etc/aawgd.conf ${BINARIES_DIR}/aawgd.conf
ln -sf /boot/aawgd.conf ${TARGET_DIR}/etc/aawgd.conf

# The log partition can't be empty, genimage fails on an empty vfat image
cat > ${BINARIES_DIR}/logs-readme.txt <<'README'
The dongle writes its logs here when AAWG_PERSIST_LOGS=1 is set in aawgd.conf on the WirelessAA drive.
"messages" is the newest log, "messages.0" to "messages.8" are older ones.
Every boot starts with a "Boot <number>" line.
README

source board/raspberrypi/post-build.sh

# Root can not login with a password, remove the login prompt added on tty1
sed -i '/^tty1::/d' ${TARGET_DIR}/etc/inittab

# No scheduled jobs, don't start crond at boot
rm -f ${TARGET_DIR}/etc/init.d/S50crond
