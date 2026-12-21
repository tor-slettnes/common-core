/// -*- c++ -*-
//==============================================================================
/// @file rest-client.h++
/// @brief Implements REST request/reply pattern - client
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "http-client.h++"
#include "rest-base.h++"
#include "chrono/date-time.h++"

namespace cc::http
{
    constexpr auto CONTENT_TYPE_JSON = "application/json";

    /// @brief
    ///     HTTP client that sends and receives JSON responses.
    class RESTClient : public RESTBase,
                       public HTTPClient
    {
        using This = RESTClient;

    public:
        /// @brief
        ///     Constructor
        /// @param[in] base_url
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] service_name
        ///     Internal name of this service, used to look up settings
        /// @param[in] messaging_flavor
        ///     Name of this messaging framework, used to look up settings.
        ///     Normally "REST".
        /// @param[in] content_type
        ///     MIME content type that we expect to receive back from the
        ///     server.

        RESTClient(
            const std::string &base_url,
            const std::string &service_name,
            const std::string &messaging_flavor = "REST",
            const std::string &content_type = CONTENT_TYPE_JSON);

        /// @brief
        ///     Send a HTTP GET query, then validate and decode the JSON response
        /// @param[in] path
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] query
        ///     Input query.  For GET requests this is encoded in the URL.
        /// @param[in] allow_redirect
        ///     Consider a redirect response (3xx) from the server to be
        ///     successful.
        /// @return
        ///     Decoded JSON response from server.
        /// @exception core::exception::FailedPrecondition
        ///     Failed to contact server

        core::types::Value get_json(
            const std::string &path,
            const core::types::TaggedValueList &query = {},
            bool allow_redirect = false) const;

        /// @brief
        ///     Try multiple times to send a HTTP GET query until successful,
        ///     then decode the JSON response.
        /// @param[in] path
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] query
        ///     Input query.  For GET requests this is encoded in the URL.
        /// @param[in] max_attempts
        ///      Maximum number of attempts to make to contact server
        /// @param[in] retry_interval
        ///      After each failed attempt, sleep for this duration before trying again.
        /// @param[out] response_code
        ///     Pointer into which to populate the HTTP response code from the
        ///     server.  If not provided, a failing response code (4xx, 5xx, and
        ///     optionally 3xx) throws `core::exception::FailedPostCondition`.
        /// @return
        ///     Decoded JSON response from server.
        /// @exception core::exception::FailedPrecondition
        ///     Failed to contact server
        /// @exception core::exception::FailedPostCondition
        ///     Server returned a non-successful response code or an unexpected
        ///     `Content-Type` header.
        /// @note
        ///     Multiple attempts are made only in case of `FailedPrecondition`
        ///     issues (i.e., if the server cannot be reached), and not in case
        ///     of failed or unexpected server responses.

        core::types::Value get_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            uint max_attempts,
            const core::dt::Duration &retry_interval = 5s,
            bool allow_redirect = false) const;


        /// @brief
        ///     Send a HTTP GET query and decode the JSON response
        /// @param[in] path
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] query
        ///     Input query.  For GET requests this is encoded in the URL.
        /// @param[out] response_code
        ///     Pointer into which to populate the HTTP response code from the
        ///     server.  If not provided, a failing response code (4xx, 5xx, and
        ///     optionally 3xx) throws `core::exception::FailedPostCondition`.
        /// @param[out] received_content_type
        ///     Pointer into which to populate the Content-Type header from
        ///     the server.
        /// @return
        ///     Decoded JSON response from server.
        /// @exception core::exception::FailedPrecondition
        ///     Failed to contact server
        /// @exception core::exception::FailedPostCondition
        ///     Server returned a non-successful response code or an unexpected
        ///     `Content-Type` header.

        core::types::Value get_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;

        core::types::Value get_json(
            const std::string &path,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;


        /// @brief
        ///     Send a HTTP PUT request with JSON payload and decode the JSON response
        /// @param[in] path
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] query
        ///     Input query.  For GET requests this is encoded in the URL.
        /// @param[in] data
        ///     Data to include in JSON payload
        /// @param[in] fail_on_error
        ///     Throws an error if the server returns a non-successful HTTP
        ///     response (codes 3xx, 4xx, 5xx).
        /// @param[out] response_code
        ///     HTTP response code received from the server
        /// @return
        ///     Decoded JSON response from server.
        /// @exception core::exception::FailedPrecondition
        ///     Failed to contact server
        /// @exception core::exception::FailedPostCondition
        ///     Server returned an unexpected MIME type or an unsuccessful
        ///     HTTP status code.  The latter is supressed if
        ///    `fail_on_error` is `false`.

        core::types::Value put_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            const core::types::Value &data,
            bool allow_redirect = false) const;

        core::types::Value put_json(
            const std::string &path,
            const core::types::Value &data,
            bool allow_redirect = false) const;

        /// @brief
        ///     Send a HTTP PUT request with JSON payload and decode the JSON response
        /// @param[in] path
        ///     Path relative to the `base_url` provided to the constructor
        /// @param[in] data
        ///     Data to include in JSON payload
        /// @param[in] fail_on_error
        ///     Throws an error if the server returns a non-successful HTTP
        ///     response (codes 3xx, 4xx, 5xx).
        /// @param[out] response_code
        ///     HTTP response code received from the server
        /// @return
        ///     Decoded JSON response from server.
        /// @exception core::exception::FailedPrecondition
        ///     Failed to contact server
        /// @exception core::exception::FailedPostCondition
        ///     Server returned an unexpected MIME type or an unsuccessful
        ///     HTTP status code.  The latter is supressed if
        ///    `fail_on_error` is `false`.

        core::types::Value put_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            const core::types::Value &data,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;

        core::types::Value put_json(
            const std::string &path,
            const core::types::Value &data,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;


        //----------------------------------------------------------------------
        // post_json()

        core::types::Value post_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            const core::types::Value &data,
            bool allow_redirect = false) const;

        core::types::Value post_json(
            const std::string &path,
            const core::types::Value &data,
            bool allow_redirect = false) const;

        core::types::Value post_json(
            const std::string &path,
            const core::types::Value &data,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;

        //----------------------------------------------------------------------
        // post_json()

        core::types::Value del_json(
            const std::string &path,
            const core::types::TaggedValueList &query = {},
            bool allow_redirect = false) const;

        core::types::Value del_json(
            const std::string &path,
            const core::types::TaggedValueList &query,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;

        core::types::Value del_json(
            const std::string &path,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr) const;

    private:
        const std::string content_type;
    };
}  // namespace cc::http
