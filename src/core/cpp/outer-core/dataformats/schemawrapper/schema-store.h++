/// -*- c++ -*-
//==============================================================================
/// @file schema-store.h++
/// @brief Schema lookup
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "types/value.h++"
#include "types/create-shared.h++"

namespace cc::sr
{
    using SchemaID = std::uint32_t;
    using SchemaSubject = std::string;
    using SchemaName = std::string;
    using SchemaText = std::string;

    //--------------------------------------------------------------------------
    // SchemaRecord

    class SchemaRecord
        : public core::types::enable_create_shared<SchemaRecord>
    {
    protected:
        SchemaRecord(
            SchemaID id,
            SchemaSubject subject,
            SchemaName name,
            const core::types::Value &definition);

    public:
        SchemaID id;
        SchemaSubject subject;
        SchemaName name;
        core::types::Value definition;
    };

    //--------------------------------------------------------------------------
    // SchemaStore

    class SchemaStore
    {
    public:
        virtual std::shared_ptr<SchemaRecord> fetch_by_id(
            SchemaID id) const = 0;

        virtual std::shared_ptr<SchemaRecord> fetch_by_subject(
            const SchemaSubject &subject) const = 0;

    protected:
        std::string extract_name(
            const core::types::Value &response) const;

        core::types::Value extract_schema(
            const core::types::Value &response) const;
    };
}  // namespace cc::sr
