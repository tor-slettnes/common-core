/// -*- c++ -*-
//==============================================================================
/// @file avro-schemastore.h++
/// @brief Map of schema IDs to avro Schmeas
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "types/create-shared.h++"
#include "schema-offline-store.h++"
#include "avro-schemabuilder.h++"

namespace cc::avro
{
    using cc::sr::SchemaID;

    class AvroSchemaStore : public cc::sr::SchemaOfflineStore
    {
        using Super = cc::sr::SchemaOfflineStore;
        using SchemaWrapperMap = core::types::ValueMap<
            SchemaID,
            std::shared_ptr<SchemaWrapper>>;

    public:
        using Super::Super;

    protected:
        void add_schema(
            std::shared_ptr<cc::sr::SchemaRecord> record) override;

    public:
        std::shared_ptr<SchemaWrapper> get_schema_by_id(
            SchemaID schema_id) const;

    private:
        SchemaWrapperMap schema_wrapper_map;
    };
}  // namespace cc::avro
