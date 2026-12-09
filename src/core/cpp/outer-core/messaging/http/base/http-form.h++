/// -*- c++ -*-
//==============================================================================
/// @file http-form.h++
/// @brief HTTP form wrapper
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "http-base.h++"

namespace cc::http
{
    class HTTPForm : public HTTPBase
    {
        using This = HTTPForm;
        using Super = HTTPBase;

    public:
        HTTPForm(const URL &base_url,
                 bool verify_cert);

        ~HTTPForm();

    public:
        void set_custom_command(
            const std::string &command);

        void add_part(
            const std::string &name,
            const std::string &value,
            const std::optional<std::string> &content_type = {});

        // void add_from_callback(
        //     const std::string &name,
        //     const SendFunction &sender,
        //     std::size_t total_size,
        //     const std::optional<std::string> &content_type = {});

        // void add_from_stream(
        //     const std::string &name,
        //     const std::istream &stream,
        //     std::size_t total_size,
        //     const std::optional<std::string> &content_type = {});

        void add_from_file(
            const std::string &name,
            const fs::path &path,
            const std::optional<std::string> &content_type = {});

        void add_file_data(
            const std::string &name,
            const fs::path &filename,
            const core::types::ByteVector &data,
            const std::optional<std::string> &content_type = {});

        bool submit(
            const std::string &location,
            std::string *received_content_type,
            const ReceiveFunction &header_receiver,
            const ReceiveFunction &content_receiver,
            bool fail_on_error,
            ResponseCode *response_code) const;

        bool submit(
            const std::string &location,
            std::string *received_content_type = nullptr,
            std::ostream *header_stream = nullptr,
            std::ostream *content_stream = nullptr,
            bool fail_on_error = true,
            ResponseCode *response_code = nullptr) const;

        std::stringstream submit(
            const std::string &location,
            const std::optional<std::string> &expected_content_type = {},
            bool fail_on_error = true,
            ResponseCode *response_code = nullptr) const;

    private:
        curl_mimepart *new_part(
            const std::string &name,
            const std::optional<std::string> &content_type);

    private:
        curl_mime *form_;
        std::optional<std::string> custom_command_;
    };

}  // namespace cc::http
