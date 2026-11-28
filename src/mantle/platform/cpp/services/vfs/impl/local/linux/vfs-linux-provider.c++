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
        const std::string &device_path,
        std::shared_ptr<core::udev::DeviceInfo> event)
    {
        SignalHandler handler = nullptr;

        try
        {
            handler = LinuxProvider::volume_handlers
                          .at(event->deviceType())
                          .at(event->actionType());
        }
        catch (const std::out_of_range &e)
        {
            logf_debug("Unhandled volume event: %s", event);
        }

        if (handler)
        {
            logf_trace("Invoking handler for event: %s", event);
            (this->*handler)(event);
        }
    }

    void LinuxProvider::on_disk_added(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s added", di);
        }
        this->disks.emplace(di.serial, di);
    }

    void LinuxProvider::on_disk_removed(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s removed", di);
        }
        this->disks.erase(di.serial);
    }

    void LinuxProvider::on_disk_bound(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s bound", di);
        }
    }

    void LinuxProvider::on_disk_unbound(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s unbound", di);
        }
    }

    void LinuxProvider::on_disk_changed(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s changed", di);
        }
    }

    void LinuxProvider::on_disk_online(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s online", di);
        }
    }

    void LinuxProvider::on_disk_offline(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto di = volume::DiskInfo(event);
        if (di.removable)
        {
            logf_debug("%s offline", di);
        }
    }

    void LinuxProvider::on_partition_added(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_trace("%s added", pi);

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

    void LinuxProvider::on_partition_removed(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_trace("%s removed", pi);
        this->unregister_partition(pi);
    }

    void LinuxProvider::on_partition_bound(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_debug("%s bound", pi);
    }

    void LinuxProvider::on_partition_unbound(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_debug("%s unbound", pi);
    }

    void LinuxProvider::on_partition_changed(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_trace("%s changed", pi);
    }

    void LinuxProvider::on_partition_online(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_trace("%s online", pi);
    }

    void LinuxProvider::on_partition_offline(std::shared_ptr<core::udev::DeviceInfo> event)
    {
        auto pi = volume::PartitionInfo(event);
        logf_trace("%s offline", pi);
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
        this->addContext(pi.sysname, cxt);
    }

    void LinuxProvider::unregister_partition(const volume::PartitionInfo &pi)
    {
        this->removeContext(pi.sysname);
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
             {core::udev::ACTION_ADD, &This::on_disk_added},
             {core::udev::ACTION_REMOVE, &This::on_disk_removed},
             {core::udev::ACTION_BIND, &This::on_disk_bound},
             {core::udev::ACTION_UNBIND, &This::on_disk_unbound},
             {core::udev::ACTION_CHANGE, &This::on_disk_changed},
             {core::udev::ACTION_ONLINE, &This::on_disk_online},
             {core::udev::ACTION_OFFLINE, &This::on_disk_offline},
         }},
        {core::udev::DEVTYPE_PARTITION,
         {
             {core::udev::ACTION_ADD, &This::on_partition_added},
             {core::udev::ACTION_REMOVE, &This::on_partition_removed},
             {core::udev::ACTION_BIND, &This::on_partition_bound},
             {core::udev::ACTION_UNBIND, &This::on_partition_unbound},
             {core::udev::ACTION_CHANGE, &This::on_partition_changed},
             {core::udev::ACTION_ONLINE, &This::on_partition_online},
             {core::udev::ACTION_OFFLINE, &This::on_partition_offline},
         }},
    };
}  // namespace cc::platform::vfs::local
