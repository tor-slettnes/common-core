/// -*- c++ -*-
//==============================================================================
/// @file schema-offline-store.h++
/// @brief Map of Schema ID to definitions
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "schema-store.h++"
#include "types/filesystem.h++"
#include "types/create-shared.h++"

namespace cc::sr
{
    class SchemaOfflineStore : public SchemaStore
    {
        using SchemaMapping = std::pair<SchemaID, std::shared_ptr<SchemaRecord>>;
        using SchemaMap = core::types::ValueMap<SchemaID, std::shared_ptr<SchemaRecord>>;

    public:
        SchemaOfflineStore(
            const std::string &profile_name,
            const std::string &schemas_file_template = "schemas/{profile_name}.json");

    public:
        void load_defaults();

        void load_from_file(
            const fs::path &path);

        std::shared_ptr<SchemaRecord> fetch_by_id(
            SchemaID id) const override;

        std::shared_ptr<SchemaRecord> fetch_by_subject(
            const SchemaSubject &subject) const override;

    private:
        std::shared_ptr<SchemaRecord> construct_record(
            const core::types::Value &data) const;

    protected:
        virtual void add_schema(std::shared_ptr<SchemaRecord> record);

    protected:
        std::string profile_name;
        std::string schemas_file_template;

    private:
        SchemaMap schema_map;
    };
}  // namespace cc::sr
