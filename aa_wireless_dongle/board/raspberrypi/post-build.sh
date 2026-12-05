#!/bin/bash

set -u
set -e
set -x

mv ${TARGET_DIR}/etc/aawgd.conf ${BINARIES_DIR}/aawgd.conf
ln -sf /boot/aawgd.conf ${TARGET_DIR}/etc/aawgd.conf

source board/raspberrypi/post-build.sh

# Root can not login with a password, remove the login prompt added on tty1
sed -i '/^tty1::/d' ${TARGET_DIR}/etc/inittab

# No scheduled jobs, don't start crond at boot
rm -f ${TARGET_DIR}/etc/init.d/S50crond
