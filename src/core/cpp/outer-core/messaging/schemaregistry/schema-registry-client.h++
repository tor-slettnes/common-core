/// -*- c++ -*-
//==============================================================================
/// @file schema-registry-client.h++
/// @brief Client for Confluent Schema Registry
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "schema-store.h++"
#include "rest-client.h++"

namespace cc::sr
{
    //--------------------------------------------------------------------------
    // SchemaRegistryClient

    class SchemaRegistryClient
        : public SchemaStore,
          public cc::http::RESTClient,
          public core::types::enable_create_shared<SchemaRegistryClient>
    {
        using This = SchemaRegistryClient;
        using Super = cc::http::RESTClient;

    protected:
        SchemaRegistryClient(
            const std::string &registry_url,
            const std::string &registry_name = "",
            const std::string &messaging_flavor = "SchemaRegistry");

    public:
        std::string registry_url() const;
        void set_registry_url(const std::string &url);

        std::shared_ptr<SchemaRecord> fetch_by_id(
            SchemaID id) const override;

        std::shared_ptr<SchemaRecord> fetch_by_subject(
            const SchemaSubject &subject) const override;

        std::shared_ptr<SchemaRecord> register_schema(
            const SchemaSubject &subject,
            const core::types::Value &schema);

        std::shared_ptr<SchemaRecord> register_schema(
            const SchemaSubject &subject,
            const SchemaText &schema_text);
    };
}  // namespace cc::sr
