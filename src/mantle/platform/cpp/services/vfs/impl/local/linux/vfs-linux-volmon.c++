// -*- c++ -*-
//==============================================================================
/// @file vfs-linux-volmon.c++
/// @brief VFS service - Monitor filesystem evens via Linux udev
/// @author Tor Slettnes
//==============================================================================

#include "vfs-linux-volmon.h++"
#include "logging/logging.h++"

#include <thread>
#include <chrono>
#include <memory>

namespace cc::platform::vfs::local::volume
{
    constexpr auto PROP_TYPE = "ID_PART_ENTRY_TYPE";
    constexpr auto PROP_SERIAL = "ID_SERIAL";
    constexpr auto PROP_LABEL = "ID_FS_LABEL_ENC";
    constexpr auto PROP_FSTYPE = "ID_FS_TYPE";
    constexpr auto PROP_UUID = "ID_FS_UUID";
    constexpr auto PROP_MODEL = "ID_MODEL_ENC";
    constexpr auto PROP_VENDOR = "ID_VENDOR_ENC";
    constexpr auto PROP_BUS = "ID_BUS";
    constexpr auto ATTR_READONLY = "ro";
    constexpr auto ATTR_REMOVABLE = "removable";
    constexpr auto ATTR_PART = "partition";

    //==========================================================================
    // Disk Info

    DiskInfo::DiskInfo(
        std::shared_ptr<core::udev::DeviceInfo> event)
        : devnode(event->devnode()),
          serial(event->property(PROP_SERIAL, "")),
          removable(This::is_removable(event)),
          writable(!core::str::try_convert_to<bool>(
                        event->sysattr(ATTR_READONLY))
                        .value_or(false))
    {
    }

    void DiskInfo::to_tvlist(core::types::TaggedValueList *tvlist) const
    {
        tvlist->extend({
            {"devnode", this->devnode},
            {"serial", this->serial},
            {"removable", this->removable},
            {"writable", this->writable},
        });
    }

    bool DiskInfo::is_removable(
        std::shared_ptr<const core::udev::DeviceInfo> event)
    {
        auto parent = event->find_parent(
            [=](std::shared_ptr<const core::udev::DeviceInfo> candidate) -> bool {
                return candidate->driver() == "usb-storage";
            });
        return bool(parent);
    }

    //==========================================================================
    // Disk Info

    PartitionInfo::PartitionInfo(
        std::shared_ptr<core::udev::DeviceInfo> event)
        : devnode(event->devnode()),
          sysname(event->sysname()),
          type(event->property(PROP_TYPE, "")),
          serial(event->property(PROP_SERIAL, "")),
          label(core::str::strip(core::str::unescaped(event->property(PROP_LABEL, "")))),
          fstype(event->property(PROP_FSTYPE, "")),
          uuid(event->property(PROP_UUID, "")),
          vendor(core::str::strip(core::str::unescaped(event->property(PROP_VENDOR, "")))),
          model(core::str::strip(core::str::unescaped(event->property(PROP_MODEL, "")))),
          partnumber(core::str::try_convert_to<uint>(
                         event->sysattr(ATTR_PART))
                         .value_or(0)),
          writable(!core::str::try_convert_to<bool>(
                        event->sysattr(ATTR_READONLY))
                        .value_or(false))
    {
    }

    void PartitionInfo::to_tvlist(core::types::TaggedValueList *tvlist) const
    {
        tvlist->extend({
            {"devnode", this->devnode},
            {"sysname", this->sysname},
            {"uuid", this->uuid},
            {"serial", this->serial},
            {"label", this->label},
            {"fstype", this->fstype},
            {"vendor", this->vendor},
            {"model", this->model},
            {"partnumber", this->partnumber},
        });
    }

    std::string PartitionInfo::friendlyName() const
    {
        return !this->label.empty()  ? this->label
             : !this->model.empty()  ? this->model
             : !this->serial.empty() ? this->serial
             : !this->uuid.empty()   ? this->uuid
                                     : "USB Drive";
    }
}  // namespace cc::platform::vfs::local::volume
