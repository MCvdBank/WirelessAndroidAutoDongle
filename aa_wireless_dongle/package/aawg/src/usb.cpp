#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <cstdlib>
#include <future>
#include <thread>

#include "common.h"
#include "uevent.h"
#include "usb.h"

constexpr const char* defaultGadgetName = "default";
constexpr const char* accessoryGadgetName = "accessory";

/*static*/ std::string UsbManager::s_udcName;

UsbManager& UsbManager::instance() {
    static UsbManager instance;
    return instance;
}

void UsbManager::init() {
    // Init does not actually do anything but provides an intuitive place to cause the constructor call earlier than first use.
}

UsbManager::UsbManager() {
    Logger::instance()->info("Initializing USB Manager\n");

    disableGadget();

    if (Config::instance()->isUsbLoadLate()) {
        // The USB controller driver is loaded just before the first gadget is enabled, see loadUdc
        Logger::instance()->info("USB Manager: USB controller driver is loaded when first needed\n");
        return;
    }

    findUdc();
    logUdc();
}

void UsbManager::findUdc() {
    DIR* dirSysClassUdc = opendir("/sys/class/udc/");
    if (dirSysClassUdc == NULL) {
        return;
    }

    struct dirent* dirEntry = NULL;
    while ((dirEntry = readdir(dirSysClassUdc)) != NULL) {
        if (dirEntry->d_name[0] == '.') {
            continue;
        }

        s_udcName = dirEntry->d_name;
    }

    closedir(dirSysClassUdc);
}

void UsbManager::logUdc() {
    if (s_udcName.empty()) {
        Logger::instance()->info("USB Manager: Did not find a valid UDC to use\n");
    } else {
        Logger::instance()->info("USB Manager: Found UDC %s\n", s_udcName.c_str());
    }
}

void UsbManager::loadUdc() {
    // Loading the driver resets the USB controller. Some head units see that as a device that doesn't
    // respond, so with AAWG_USB_LOAD_LATE=1 this only happens once USB is actually needed.
    Logger::instance()->info("USB Manager: Loading USB controller driver\n");
    if (std::system("/sbin/modprobe dwc2") != 0) {
        Logger::instance()->info("USB Manager: Failed to load the USB controller driver\n");
    }

    // Wait up to 3 seconds for the controller to appear
    for (int attempt = 0; attempt < 60; attempt++) {
        findUdc();
        if (!s_udcName.empty()) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    logUdc();
}

void UsbManager::writeGadgetFile(std::string gadgetName, std::string relativeFilePath, const char* content) {
    std::string gadgetFilePath = "/sys/kernel/config/usb_gadget/" + gadgetName + "/" + relativeFilePath;
    FILE* gadgetFile = fopen(gadgetFilePath.c_str(), "w");
    if (!gadgetFile) {
        Logger::instance()->info("USB Manager: Failed to open %s: %s\n", gadgetFilePath.c_str(), strerror(errno));
        return;
    }

    // configfs reports errors (for example a busy UDC) when the data is flushed, so check every step.
    if (fputs(content, gadgetFile) == EOF || fputc('\n', gadgetFile) == EOF) {
        Logger::instance()->info("USB Manager: Failed to write %s: %s\n", gadgetFilePath.c_str(), strerror(errno));
        fclose(gadgetFile);
        return;
    }

    if (fclose(gadgetFile) == EOF) {
        Logger::instance()->info("USB Manager: Failed to write %s: %s\n", gadgetFilePath.c_str(), strerror(errno));
    }
}

void UsbManager::enableGadget(std::string gadgetName) {
    if (s_udcName.empty()) {
        loadUdc();
    }
    writeGadgetFile(gadgetName, "UDC", s_udcName.c_str());
}

void UsbManager::disableGadget(std::string gadgetName) {
    writeGadgetFile(gadgetName, "UDC", "");
}

void UsbManager::switchToAccessoryGadget() {
    // Like a phone, stay connected for a moment before switching. Disconnecting straight away can make
    // the head unit report a USB access error, and too many of those make some head units stop
    // responding to USB until they are restarted.
    const auto switchDelay = Config::instance()->getUsbSwitchDelay();
    if (switchDelay.count() > 0) {
        Logger::instance()->info("USB Manager: Waiting %lld ms before switching to accessory gadget\n", static_cast<long long>(switchDelay.count()));
        std::this_thread::sleep_for(switchDelay);
    }

    disableGadget(defaultGadgetName);
    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 0.1 second, keep the gadget disabled for a short time to let the host recognize the change
    enableGadget(accessoryGadgetName);

    Logger::instance()->info("USB Manager: Switched to accessory gadget from default\n");
}

void UsbManager::disableGadget() {
    disableGadget(defaultGadgetName);
    disableGadget(accessoryGadgetName);

    Logger::instance()->info("USB Manager: Disabled all USB gadgets\n");
}

bool UsbManager::enableDefaultAndWaitForAccessory(std::chrono::milliseconds timeout) {
    std::shared_ptr<std::promise<void>> accessoryPromise = std::make_shared<std::promise<void>>();
    std::weak_ptr<std::promise<void>> accessoryPromiseWeak = accessoryPromise;

    UeventMonitor::instance().addHandler([accessoryPromiseWeak](UeventEnv env) {
        std::shared_ptr<std::promise<void>> accessoryPromise = accessoryPromiseWeak.lock();

        // If the promise is no longer active, nothing to do.
        if (!accessoryPromise) {
            return true;
        }

        if (auto it = env.find("DEVNAME"); it == env.end() || it->second != "usb_accessory") {
            return false;
        }

        if (auto it = env.find("ACCESSORY"); it == env.end() || it->second != "START") {
            return false;
        }

        // Got an accessory start event
        Logger::instance()->info("USB Manager: Received accessory start request\n");
        Logger::instance()->timing("Headunit started accessory mode");
        UsbManager::instance().switchToAccessoryGadget();
        accessoryPromise->set_value();

        return true;
    });

    enableGadget(defaultGadgetName);

    Logger::instance()->info("USB Manager: Enabled default gadget\n");

    if (timeout == std::chrono::milliseconds(0)) {
        accessoryPromise->get_future().wait();
        return true;
    } else {
        std::future_status status = accessoryPromise->get_future().wait_for(timeout);

        if (status == std::future_status::ready) {
            return true;
        } else {
            Logger::instance()->info("USB Manager: Timeout waiting for accessory start request\n");
            return false;
        }
    }
}
