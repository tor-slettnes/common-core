// -*- c++ -*-
//==============================================================================
/// @file udev-enumerator.c++
/// @brief Enumerate devices through UDev
/// @author Tor Slettnes
//==============================================================================

#include "udev-monitor.h++"
#include "logging/logging.h++"

namespace cc::core::udev
{
    Enumerator::Enumerator(const std::optional<std::string> &device_type)
        : udev(udev_new()),
          device_type_(device_type)
    {
    }

    Enumerator::~Enumerator()
    {
        if (this->udev != nullptr)
        {
            udev_unref(this->udev);
        }
    }

    bool Enumerator::available() const
    {
        return this->udev != nullptr;
    }

    std::optional<std::string> Enumerator::device_type() const
    {
        return this->device_type_;
    }

    std::vector<std::shared_ptr<DeviceInfo>> Enumerator::enumerate() const
    {
        struct udev_enumerate *enumerator = udev_enumerate_new(this->udev);

        if (this->device_type())
        {
            udev_enumerate_add_match_subsystem(
                enumerator,
                this->device_type()->c_str());
        }

        udev_enumerate_scan_devices(enumerator);

        std::vector<std::shared_ptr<DeviceInfo>> devices;

        struct udev_list_entry *list_entry = udev_enumerate_get_list_entry(
            enumerator);

        while (list_entry)
        {
            if (const char *path = udev_list_entry_get_name(list_entry))
            {
                if (struct udev_device *device = udev_device_new_from_syspath(
                        this->udev,
                        path))
                {
                    auto device_info = DeviceInfo::create_shared(device);
                    // logf_info("Device Info: %s", *device_info);
                    devices.push_back(device_info);
                }
            }

            list_entry = udev_list_entry_get_next(list_entry);
        }
        udev_enumerate_unref(enumerator);

        return devices;
    }
}  // namespace cc::core::udev
