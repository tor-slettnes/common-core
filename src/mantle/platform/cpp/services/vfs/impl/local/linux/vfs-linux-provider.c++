// -*- c++ -*-
//==============================================================================
/// @file vfs-linux-provider.c++
/// @brief VFS service - native implementation
/// @author Tor Slettnes
//==============================================================================

#include "vfs-linux-provider.h++"
#include "vfs-linux-removable-context.h++"

#define PROPERTY_ACTION "ACTION"

namespace cc::platform::vfs::local
{
    constexpr auto UDEV_DEVTYPE_BLOCK = "block";

    constexpr auto SETTING_REMOVABLE = "removable";
    constexpr auto SETTING_PARTITION = "partition";
    constexpr auto SETTING_PARTITION_EXCLUDE = "exclude-types";
    constexpr auto SETTING_REMOVABLE_ROOT_DEFAULT = "/mnt/removable";

    LinuxProvider::LinuxProvider(
        const std::string &name,
        core::platform::ProviderPriority priority)
        : Super(name, priority),
          monitor(UDEV_DEVTYPE_BLOCK)
    {
        core::types::Value setting = this->settings.get(SETTING_REMOVABLE);
        this->root = setting.get(SETTING_CXT_ROOT, "/mnt/removable").as_string();
        this->preexec = setting.get(SETTING_CXT_PREEXEC).as_string();
        this->postexec = setting.get(SETTING_CXT_POSTEXEC).as_string();
        this->writable = setting.get(SETTING_CXT_POSTEXEC, true).as_bool();
    }

    LinuxProvider::~LinuxProvider()
    {
        this->monitor.stop();
        core::udev::signal_device.disconnect(this->name());
    }

    bool LinuxProvider::is_pertinent() const
    {
        return this->monitor.available();
    }

    void LinuxProvider::initialize()
    {
        Super::initialize();

        using namespace std::placeholders;
        core::udev::signal_device.connect(
            this->name(),
            std::bind(&LinuxProvider::process_event, this, _1, _2, _3));

        this->monitor.start();
    }

    void LinuxProvider::process_event(
        core::signal::MappingAction action,
        const std::string &sysname,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        SignalHandler handler = nullptr;

        try
        {
            handler = LinuxProvider::volume_handlers
                          .at(event->deviceType())
                          .at(action);
        }
        catch (const std::out_of_range &e)
        {
            logf_debug("Unhandled volume event: %s", event);
        }

        if (handler)
        {
            logf_debug("Invoking handler for event: %s", event);
            (this->*handler)(sysname, event);
        }
    }

    void LinuxProvider::on_disk_update(
        const std::string &sysname,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s setting context: %s -> %s", this->name(), sysname, di);
        }
        this->disks.emplace(di.serial, di);
    }

    void LinuxProvider::on_disk_removal(
        const std::string &sysname,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s removing context: %s", this->name(), sysname);
        }
        this->disks.erase(di.serial);
    }

    void LinuxProvider::on_partition_update(
        const std::string &sysname,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_debug("%s update: %s -> %s", this->name(), sysname, pi);

        bool removable = false;
        auto it = this->disks.find(pi.serial);
        if (it != this->disks.end())
        {
            removable = it->second.removable;
        }

        // Validate patition type
        core::types::ValueList excludeTypes =
            settings.get(SETTING_PARTITION)
                .get(SETTING_PARTITION_EXCLUDE)
                .as_valuelist();

        bool validType = true;
        for (const auto &type : excludeTypes)
        {
            if (type.as_string() == pi.type)
            {
                validType = false;
                break;
            }
        }

        if (removable &&
            !pi.fstype.empty() &&
            validType)
        {
            this->register_partition(pi);
        }
    }

    void LinuxProvider::on_partition_removal(
        const std::string &sysname,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_debug("%s removal: %s", this->name(), sysname);
        this->unregister_partition(pi);
    }

    void LinuxProvider::register_partition(const volume::PartitionInfo &pi)
    {
        auto cxt = std::make_shared<RemovableContext>(
            pi.sysname,
            this->root / pi.sysname,
            pi.writable && this->writable,
            this->preexec,
            this->postexec,
            pi.friendlyName(),
            pi.devnode,
            pi.fstype);

        logf_debug("Registering partition %s", pi.sysname);
        this->add_or_update_context(pi.sysname, cxt);
    }

    void LinuxProvider::unregister_partition(const volume::PartitionInfo &pi)
    {
        this->remove_context(pi.sysname);
    }

    std::string LinuxProvider::newContextName(const std::string &basename)
    {
        std::string suffix;
        for (int attempt = 1;
             this->contexts.count(basename + suffix) > 0;
             attempt++)
        {
            suffix = core::str::format(" %d", attempt);
        }
        return basename + suffix;
    }

    LinuxProvider::VolumeHandlerMap LinuxProvider::volume_handlers = {
        {core::udev::DEVTYPE_DISK,
         {
             {core::signal::MAP_ADDITION, &This::on_disk_update},
             {core::signal::MAP_UPDATE, &This::on_disk_update},
             {core::signal::MAP_REMOVAL, &This::on_disk_removal},
         }},
        {core::udev::DEVTYPE_PARTITION,
         {
             {core::signal::MAP_ADDITION, &This::on_partition_update},
             {core::signal::MAP_UPDATE, &This::on_partition_update},
             {core::signal::MAP_REMOVAL, &This::on_partition_removal},
         }},
    };
}  // namespace cc::platform::vfs::local
