// -*- c++ -*-
//==============================================================================
/// @file udev-event.c++
/// @brief Monitor UDev events - Event type
/// @author Tor Slettnes
//==============================================================================

#include "udev-deviceinfo.h++"
#include "types/symbolmap.h++"
#include "types/valuemap.h++"
#include "logging/logging.h++"

#include <thread>
#include <chrono>
#include <memory>

namespace cc::core::udev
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

    const core::types::SymbolMap<ActionType> actiontype_map = {
        {ACTION_BIND, "bind"},
        {ACTION_UNBIND, "unbind"},
        {ACTION_ADD, "add"},
        {ACTION_REMOVE, "remove"},
        {ACTION_CHANGE, "change"},
        {ACTION_ONLINE, "online"},
        {ACTION_OFFLINE, "offline"},
    };

    std::ostream &operator<<(std::ostream &stream, ActionType action_type)
    {
        return actiontype_map.to_stream(stream, action_type);
    }

    std::istream &operator>>(std::istream &stream, ActionType &action_type)
    {
        return actiontype_map.from_stream(stream, &action_type);
    }

    const core::types::SymbolMap<DeviceType> devicetype_map = {
        {DEVTYPE_TTY, "tty"},
        {DEVTYPE_DISK, "disk"},
        {DEVTYPE_PARTITION, "partition"},
        {DEVTYPE_LOOP, "loop"},
    };

    std::ostream &operator<<(std::ostream &stream, DeviceType device_type)
    {
        return devicetype_map.to_stream(stream, device_type);
    }

    std::istream &operator>>(std::istream &stream, DeviceType &device_type)
    {
        return devicetype_map.from_stream(stream, &device_type);
    }

    //--------------------------------------------------------------------------
    // UDev DeviceInfo

    DeviceInfo::DeviceInfo(struct udev_device *device, bool borrowed)
        : device_(device),
          borrowed(borrowed)
    {
        logf_trace("UDev event: %r", *this);
    }

    DeviceInfo::~DeviceInfo()
    {
        if (this->device_ && !this->borrowed)
        {
            udev_device_unref(this->device_);
        }
    }

    udev_device *DeviceInfo::device() const
    {
        return this->device_;
    }

    DeviceInfo::const_ptr DeviceInfo::parent_info() const
    {
        if (auto parent = udev_device_get_parent(this->device()))
        {
            return DeviceInfo::create_shared(parent, true);
        }
        else
        {
            return {};
        }
    }

    DeviceInfo::const_ptr DeviceInfo::find_parent(
        const Matcher &matcher) const
    {
        const_ptr candidate = this->shared_from_this();
        while (candidate && !matcher(candidate))
        {
            candidate = candidate->parent_info();
        }
        return candidate;
    }

    ActionType DeviceInfo::actionType() const noexcept
    {
        return core::str::convert_to<ActionType>(this->action(), ACTION_UNKNOWN);
    }

    DeviceType DeviceInfo::deviceType() const noexcept
    {
        return core::str::convert_to<DeviceType>(this->devtype(), DEVTYPE_UNKNOWN);
    }

    bool DeviceInfo::is_initialized() const
    {
        return udev_device_get_is_initialized(this->device());
    }

    std::string DeviceInfo::action() const
    {
        return This::sanitized(udev_device_get_action(this->device()));
    }

    std::string DeviceInfo::devpath() const
    {
        return This::sanitized(udev_device_get_devpath(this->device()));
    }

    std::string DeviceInfo::subsystem() const
    {
        return This::sanitized(udev_device_get_subsystem(this->device()));
    }

    std::string DeviceInfo::devtype() const
    {
        return This::sanitized(udev_device_get_devtype(this->device()));
    }

    std::string DeviceInfo::syspath() const
    {
        return This::sanitized(udev_device_get_syspath(this->device()));
    }

    std::string DeviceInfo::sysname() const
    {
        return This::sanitized(udev_device_get_sysname(this->device()));
    }

    std::string DeviceInfo::sysnum() const
    {
        return This::sanitized(udev_device_get_sysnum(this->device()));
    }

    std::string DeviceInfo::devnode() const
    {
        return This::sanitized(udev_device_get_devnode(this->device()));
    }

    std::string DeviceInfo::driver() const
    {
        return This::sanitized(udev_device_get_driver(this->device()));
    }

    dev_t DeviceInfo::devnum() const
    {
        return udev_device_get_devnum(this->device());
    }

    unsigned long long int DeviceInfo::seqnum() const
    {
        return udev_device_get_seqnum(this->device());
    }

    core::dt::Duration DeviceInfo::age() const
    {
        return std::chrono::microseconds(
            udev_device_get_usec_since_initialized(this->device()));
    }

    DeviceInfo::AttributeList DeviceInfo::devlinks() const
    {
        return This::attribute_list(
            udev_device_get_devlinks_list_entry(this->device()));
    }

    DeviceInfo::AttributeSet DeviceInfo::tags() const
    {
        return This::attribute_set(
            udev_device_get_tags_list_entry(this->device()));
    }

    core::types::KeyValueMap DeviceInfo::properties() const
    {
        return This::attribute_map(
            udev_device_get_properties_list_entry(this->device()));
    }

    core::types::Value DeviceInfo::property(
        const std::string &key,
        const core::types::Value &fallback) const
    {
        if (const char *value = udev_device_get_property_value(
                this->device(),
                key.c_str()))
        {
            return This::sanitized(value);
        }
        else
        {
            return fallback;
        }
    }

    core::types::KeyValueMap DeviceInfo::sysattrs() const
    {
        return This::attribute_map(
            udev_device_get_sysattr_list_entry(this->device()));
    }

    core::types::Value DeviceInfo::sysattr(
        const std::string &name,
        const core::types::Value &fallback) const
    {
        if (const char *value = udev_device_get_sysattr_value(
                this->device(),
                name.c_str()))
        {
            return This::sanitized(value);
        }
        else
        {
            return fallback;
        }
    }

    void DeviceInfo::to_tvlist(core::types::TaggedValueList *tvlist) const
    {
        tvlist->extend({
            {"action", this->action()},
            {"devicetype", core::str::convert_from(this->deviceType())},
            {"devpath", this->devpath()},
            {"subsystem", this->subsystem()},
            {"devtype", this->devtype()},
            {"syspath", this->syspath()},
            {"sysname", this->sysname()},
            {"sysnum", this->sysnum()},
            {"devnode", this->devnode()},
            {"driver", this->driver()},
            {"devnum", this->devnum()},
            {"seqnum", this->seqnum()},
            {"age", this->age()},
            {"is_initialized", this->is_initialized()},
            {"devlinks",
             core::types::ValueList::create_from(this->devlinks())},
            {"tags",
             core::types::ValueList::create_from(this->tags())},
            {"properties", this->properties()},
            {"sysattrs", this->sysattrs()},
        });
    }

    core::types::KeyValueMap DeviceInfo::attribute_map(
        struct udev_list_entry *list) noexcept
    {
        core::types::KeyValueMap map;

        for (struct udev_list_entry *entry = list;
             entry != nullptr;
             entry = udev_list_entry_get_next(entry))
        {
            if (const char *key = udev_list_entry_get_name(entry))
            {
                const char *value = udev_list_entry_get_value(entry);
                map.insert_or_assign(
                    This::sanitized(key),
                    This::sanitized(value));
            }
        }
        return map;
    }

    DeviceInfo::AttributeList DeviceInfo::attribute_list(struct udev_list_entry *list) noexcept
    {
        AttributeList attributes;

        for (struct udev_list_entry *entry = list;
             entry != nullptr;
             entry = udev_list_entry_get_next(entry))
        {
            if (const char *name = udev_list_entry_get_name(entry))
            {
                attributes.push_back(This::sanitized(name));
            }
        }
        return attributes;
    }

    DeviceInfo::AttributeSet DeviceInfo::attribute_set(struct udev_list_entry *list) noexcept
    {
        AttributeSet set;

        for (struct udev_list_entry *entry = list;
             entry != nullptr;
             entry = udev_list_entry_get_next(entry))
        {
            if (const char *name = udev_list_entry_get_name(entry))
            {
                set.insert(This::sanitized(name));
            }
        }
        return set;
    }

    std::string DeviceInfo::sanitized(const char *cstr) noexcept
    {
        if (cstr)
        {
            return core::str::strip(core::str::unescaped(cstr));
        }
        else
        {
            return "";
        }
    }

}  // namespace cc::core::udev
