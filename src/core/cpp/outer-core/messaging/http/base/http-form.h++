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
                 const std::optional<std::string> &request_method,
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

        std::stringstream submit(
            const std::optional<std::string> &expected_content_type = {},
            bool allow_redirect = false) const;

        bool submit(
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            std::ostream *received_header_stream = nullptr,
            std::ostream *received_content_stream = nullptr) const;

    private:
        curl_mimepart *new_part(
            const std::string &name,
            const std::optional<std::string> &content_type);

    private:
        curl_mime *form_;
        std::optional<std::string> request_method_;
    };

}  // namespace cc::http
