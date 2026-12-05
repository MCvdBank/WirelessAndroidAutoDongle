#pragma once

#include <future>
#include <mutex>
#include <optional>
#include <thread>

#include "bluetoothCommon.h"

class BluezAdapterProxy;
class AAWirelessProfile;
class HSPHSProfile;
class BLEAdvertisement;

class BluetoothHandler {
public:
    static BluetoothHandler& instance();

    void init();
    void powerOn();
    void powerOff();

    /**
     * Whether the device has a bond (a stored pairing) with this adapter. Returns false on any error.
     */
    bool isDeviceBonded(const std::string& devicePath);

    std::optional<std::thread> connectWithRetry();
    void stopConnectWithRetry();

private:
    BluetoothHandler() {};
    BluetoothHandler(BluetoothHandler const&);
    BluetoothHandler& operator=(BluetoothHandler const&);

    DBus::ManagedObjects getBluezObjects();

    std::string findAdapterPath();
    void initAdapter();
    void setPower(bool on);
    void setPairable(bool pairable);
    void exportProfiles();
    // Returns whether a device was connected
    bool connectDevice();

    void startAdvertising();
    void stopAdvertising();

    void retryConnectLoop(std::future<void> connectWithRetryFuture);

    std::mutex m_connectWithRetryMutex;
    std::shared_ptr<std::promise<void>> connectWithRetryPromise;

    std::shared_ptr<DBus::Dispatcher> m_dispatcher;
    std::shared_ptr<DBus::Connection> m_connection;
    std::shared_ptr<BluezAdapterProxy> m_adapter;

    std::shared_ptr<AAWirelessProfile> m_aawProfile;
    std::shared_ptr<HSPHSProfile> m_hspProfile;

    std::shared_ptr<BLEAdvertisement> m_leAdvertisement;

    std::string m_adapterAlias;
};
