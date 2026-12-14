/// -*- c++ -*-
//==============================================================================
/// @file messaging-endpoint.c++
/// @brief Abstact base for a single service
/// @author Tor Slettnes
//==============================================================================

#include "messaging-endpoint.h++"
#include "logging/logging.h++"
#include "string/stream.h++"
// #include "platform/init.h++"
#include "buildinfo.h++"

#include <iomanip>
#include <sstream>

namespace cc::messaging
{
    //==========================================================================
    // @class Endpoint

    Endpoint::Endpoint(const std::string &messaging_flavor,
                       const std::string &endpoint_type,
                       const std::string &channel_name)
        : messaging_flavor_(messaging_flavor),
          endpoint_type_(endpoint_type),
          channel_name_(channel_name),
          settings_(core::SettingsStore::create_shared()),
          initialized_(false)
    {
    }

    Endpoint::~Endpoint()
    {
        if (this->initialized_)
        {
            this->deinitialize();
        }
    }

    void Endpoint::initialize()
    {
        this->initialized_ = true;
        // core::platform::signal_shutdown.connect(
        //     this->to_string(),
        //     std::bind(&Endpoint::deinitialize, this));
    }

    void Endpoint::deinitialize()
    {
        // core::platform::signal_shutdown.disconnect(
        //     this->to_string());
        this->initialized_ = false;
    }

    bool Endpoint::initialized() const
    {
        return this->initialized_;
    }

    std::string Endpoint::messaging_flavor() const
    {
        return this->messaging_flavor_;
    }

    std::string Endpoint::endpoint_type() const
    {
        return this->endpoint_type_;
    }

    std::string Endpoint::channel_name() const
    {
        return this->channel_name_;
    }

    std::vector<std::string> Endpoint::all_channel_names() const
    {
        std::vector<std::string> names;
        names.reserve(this->settings()->size());
        for (const auto &[candidate_name, settings] : *this->settings())
        {
            if (candidate_name != DEFAULT_CHANNEL)
            {
                names.push_back(candidate_name);
            }
        }
        names.shrink_to_fit();
        return names;
    }

    std::shared_ptr<core::SettingsStore> Endpoint::settings() const
    {
        if (!this->settings_->loaded())
        {
            for (const std::string &component : {
                     this->channel_name(),
                     std::string(PRODUCT_NAME),
                     std::string(PROJECT_NAME),
                     "common"s,
                 })
            {
                if (const std::optional<fs::path> &path = this->settings_file(component))
                {
                    logf_trace("%s loading settings from %s", *this, path.value());
                    this->settings_->load(path.value());
                }
            }
        }
        return this->settings_;
    }

    core::types::Value Endpoint::setting(
        const std::string &key,
        const core::types::Value &fallback) const
    {
        if (auto value = this->settings()->get(this->channel_name()).get(key))
        {
            return value;
        }

        else if (auto value = this->settings()->get(DEFAULT_CHANNEL).get(key))
        {
            return value;
        }

        else
        {
            return fallback;
        }
    }

    std::optional<fs::path> Endpoint::settings_file(const std::string &flavor) const
    {
        if (!flavor.empty())
        {
            return core::str::format("%,s-endpoints-%,s",
                                     this->messaging_flavor(),
                                     flavor);
        }
        else
        {
            return {};
        }
    }

    void Endpoint::to_simple_stream(std::ostream &stream) const
    {
        stream << this->messaging_flavor()
               << " "
               << this->endpoint_type()
               << " "
               << std::quoted(this->channel_name());
    }

}  // namespace cc::messaging
