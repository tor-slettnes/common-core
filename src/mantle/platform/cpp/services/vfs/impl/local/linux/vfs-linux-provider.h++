// -*- c++ -*-
//==============================================================================
/// @file vfs-linux-provider.h++
/// @brief VFS service - native implementation
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "vfs-local-provider.h++"
#include "vfs-linux-volume.h++"
#include "types/valuemap.h++"

namespace cc::platform::vfs::local
{
    class LinuxProvider : public LocalProvider
    {
        using This = LinuxProvider;
        using Super = LocalProvider;

        using SignalHandler = void (This::*)(
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);

        using MappingHandlerMap = core::types::ValueMap<
            core::signal::MappingAction,
            SignalHandler>;

        using VolumeHandlerMap = core::types::ValueMap<
            core::udev::DeviceType,
            MappingHandlerMap>;

        using SerialNumber = std::string;

    protected:
        LinuxProvider(
            const std::string &name = "LinuxVFSProvider",
            core::platform::ProviderPriority priority = core::platform::PRIORITY_HIGH);

        ~LinuxProvider();

    public:
        bool is_pertinent() const override;
        void initialize() override;

    protected:
        void process_event(
            core::signal::MappingAction action,
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);

        void on_disk_update(
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);
        void on_disk_removal(
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);

        void on_partition_update(
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);
        void on_partition_removal(
            const std::string &sysname,
            std::shared_ptr<core::udev::DeviceInfo> event);

    private:
        void register_partition(const volume::PartitionInfo &pi);
        void unregister_partition(const volume::PartitionInfo &pi);

        std::string newContextName(const std::string &basename);

        Context::ptr newContext(const std::string &name,
                                const core::types::Value &settings,
                                bool writeable);

    private:
        static VolumeHandlerMap volume_handlers;
        core::udev::Monitor monitor;
        fs::path root;
        std::string preexec, postexec;
        bool writable;

        core::types::ValueMap<SerialNumber, volume::DiskInfo> disks;
    };

}  // namespace cc::platform::vfs::local
