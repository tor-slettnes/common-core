/// -*- c++ -*-
//==============================================================================
/// @file http-utils.h++
/// @brief Misc. HTTP utility functions
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "logging/logging.h++"
#include "types/value.h++"

#include <curl/curl.h>

#include <sstream>
#include <thread>
#include <string>
#include <unordered_map>

namespace cc::http
{
    using URL = std::string;
    using ResponseCode = long;
    using Header = std::unordered_multimap<std::string, std::string>;
    using Query = core::types::TaggedValueList;

    define_log_scope("http");

    class HTTPBase
    {
        using This = HTTPBase;
        using HandleMap = std::unordered_map<std::thread::id, CURL *>;

    public:
        using ReceiveFunction = std::function<void(const char *, std::size_t)>;
        using SendFunction = std::function<std::size_t(char *, std::size_t)>;
        using SeekFunction = std::function<void(curl_off_t, std::ios_base::seekdir)>;

        class HeaderList
        {
        public:
            HeaderList();
            ~HeaderList();

            bool append_content_type(
                const std::string &content_type);

            bool append(
                const std::string &field_name,
                const std::string &field_value);

            bool append(
                const std::string &header);

            struct curl_slist *slist() const;

        private:
            struct curl_slist *slist_;
        };

        // class Receiver
        // {
        // public:
        //     Receiver();

        // public:
        //     void set_receive_function(const ReceiveFunction &receive_function);

        // private:
        //     ReceiveFunction receive_function;
        // };

    public:
        HTTPBase(
            const URL &base_url = {},
            bool verify_cert = true);

        virtual ~HTTPBase();

    public:
        virtual std::string base_url() const;
        virtual std::string url(const std::string &rel) const;

    protected:
        virtual bool get_verify_cert() const;

    public:
        static std::string join_path_query(
            const std::string &path,
            const Query &query);

        static void split_url(
            const std::string &url,
            std::string *scheme,
            std::string *username,
            std::string *password,
            std::string *host,
            uint *port,
            std::string *path,
            Query *query,
            std::string *fragment);

        static std::string join_url(
            const std::optional<std::string> &scheme,
            const std::optional<std::string> &username,
            const std::optional<std::string> &password,
            const std::optional<std::string> &host,
            const std::optional<uint> port,
            const std::optional<std::string> &path,
            const std::optional<Query> &query,
            const std::optional<std::string> &fragment);

        static std::string join_urls(
            const std::string &base,
            const std::string &rel);

        static std::string url_encode(
            const std::string &decoded);

        static std::string url_decode(
            const std::string &encoded);

        static bool decompose_header(
            const std::string &text,
            Header *header);

    protected:
        static void curl_url_get(
            CURLUcode *code,
            CURLU *handle,
            CURLUPart part,
            std::string *value,
            uint flags);

        static bool perform_request(
            const std::string &url,
            bool verify_cert,
            CURL *handle,
            CURLcode code,
            ResponseCode *response_code,
            std::string *received_content_type,
            const SendFunction &sender,
            const SeekFunction &seeker,
            const ReceiveFunction &receive_header_data,
            const ReceiveFunction &receive_content_data);

    public:
        static void curl_check_code(
            CURLUcode code,
            const std::string &url = {});

        static bool successful_response(
            ResponseCode code,
            bool allow_redirect = false);

        static void check_response(
            const URL &url,
            ResponseCode response_code,
            const std::optional<std::string> &contents = {},
            bool allow_redirect = false);

        static void check_content_type(
            const URL &url,
            const std::string &received_content_type,
            const std::string &expected_content_type);

    protected:
        static ReceiveFunction stream_receiver(
            std::ostream *stream);

        static SendFunction stream_sender(
            std::istream &stream);

        static SeekFunction stream_seeker(
            std::istream &stream);

        static std::size_t receive(
            char *ptr,
            size_t item_size,
            size_t num_items,
            void *userdata);

        static std::size_t send(
            char *ptr,
            size_t item_size,
            size_t num_items,
            void *userdata);

        static int seek(
            void *clientp,
            curl_off_t offset,
            int origin);

    protected:
        CURL *handle() const;

    private:
        std::string base_url_;
        bool verify_cert_;
        std::mutex mtx_;
        HandleMap handles_;
    };

}  // namespace cc::http
