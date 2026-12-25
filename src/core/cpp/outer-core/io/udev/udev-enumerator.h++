// -*- c++ -*-
//==============================================================================
/// @file udev-enumerator.h++
/// @brief Enumerate devices through UDev
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "udev-deviceinfo.h++"

#include <libudev.h>

namespace cc::core::udev
{
    class Enumerator
    {
    public:
        Enumerator(const std::optional<std::string> &device_type);
        virtual ~Enumerator();

    public:
        bool available() const;
        std::optional<std::string> device_type() const;

        std::vector<std::shared_ptr<DeviceInfo>> enumerate() const;

    protected:
        struct udev *udev;
        std::optional<std::string> device_type_;
    };
}  // namespace cc::core::udev
