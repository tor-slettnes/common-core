// -*- c++ -*-
//==============================================================================
/// @file vfs-linux-volmon.h++
/// @brief VFS service - Monitor filesystem evens via Linux udev
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "udev-monitor.h++"

namespace cc::platform::vfs::local::volume
{
    struct DiskInfo : public core::types::Listable
    {
    private:
        using This = DiskInfo;

    public:
        DiskInfo(std::shared_ptr<core::udev::DeviceInfo> event);
        void to_tvlist(core::types::TaggedValueList *tvlist) const override;
        static bool is_removable(std::shared_ptr<const core::udev::DeviceInfo> event);

        std::string devnode;
        std::string serial;
        bool removable;
        bool writable;
    };

    struct PartitionInfo : public core::types::Listable
    {
    private:
        using This = PartitionInfo;

    public:
        PartitionInfo(std::shared_ptr<core::udev::DeviceInfo> event);
        void to_tvlist(core::types::TaggedValueList *tvlist) const override;
        std::string friendlyName() const;

        std::string devnode;
        std::string sysname;
        std::string type;
        std::string serial;
        std::string label;
        std::string fstype;
        std::string uuid;
        std::string vendor;
        std::string model;
        uint partnumber;
        bool writable;
    };

}  // namespace cc::platform::vfs::local::volume
