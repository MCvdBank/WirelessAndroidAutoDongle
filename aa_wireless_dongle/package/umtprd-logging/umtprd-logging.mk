################################################################################
#
# Build uMTPrd with logging to syslog, including every MTP request and its result.
#
# This replaces the build commands of Buildroot's umtprd package, so Buildroot
# itself isn't changed. It is included after Buildroot's packages, and the build
# commands are only expanded when the package is built.
#
# It helps to find out what a head unit asks the default (MTP) gadget for, and
# what fails. uMTPrd only runs while the dongle is waiting for the head unit to
# start Android Auto, so this costs nothing while Android Auto is running.
#
################################################################################

define UMTPRD_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) $(MAKE) -C $(@D) USE_SYSLOG=1 DEBUG=1
endef
