/// -*- c++ -*-
//==============================================================================
/// @file avro-protobufreconstructor.h++
/// @brief Populate ProtoBuf message from Avro value
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "avro-compoundvalue.h++"
#include "avro-schemastore.h++"
#include "schema-wrapper.h++"
#include "types/streamable.h++"
#include <google/protobuf/message.h>

namespace cc::avro
{
    class ProtoBufReconstructor : public AvroSchemaStore,
                                  public core::types::Streamable
    {
        using This = ProtoBufReconstructor;
        using Super = AvroSchemaStore;

    public:
        using Super::Super;

    protected:
        void to_simple_stream(std::ostream &stream) const override;

    public:
        bool reconstruct(
            const core::types::ByteVector &payload,
            google::protobuf::Message *msg,
            google::protobuf::Message *metadata = nullptr);

        bool reconstruct_tagged(
            cc::sr::SchemaID schema_id,
            const core::types::ByteVector &payload,
            google::protobuf::Message *msg,
            google::protobuf::Message *metadata = nullptr);

        bool reconstruct_untagged(
            const core::types::ByteVector &payload,
            google::protobuf::Message *msg,
            google::protobuf::Message *metadata = nullptr);

        bool reconstruct_with_schema(
            const SchemaWrapper &chema,
            const core::types::ByteVector &payload,
            google::protobuf::Message *msg,
            google::protobuf::Message *metadata = nullptr);

        bool reconstruct_from_avro_value(
            const CompoundValue &avro_value,
            google::protobuf::Message *msg);
    };

}  // namespace cc::avro
