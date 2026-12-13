/// -*- c++ -*-
//==============================================================================
/// @file streamable.c++
/// @brief Base to facilitate output sreaming to a data class
/// @author Tor Slettnes
//==============================================================================

#include "streamable.h++"
#include "logging/logging.h++"

namespace cc::core::types
{
    std::ostream &operator<<(std::ostream &stream, const Streamable &obj)
    {
        obj.to_stream(stream);
        return stream;
    }

    void Streamable::stream_to(std::ostream &stream, bool literal) const
    {
        if (literal)
        {
            this->to_literal_stream(stream);
        }
        else
        {
            this->to_stream(stream);
        }
    }

    std::string Streamable::to_string(bool literal) const
    {
        std::ostringstream out;
        this->stream_to(out, literal);
        return out.str();
    }

    void Streamable::to_stream(std::ostream &stream) const
    {
        assertf(
            false,
            "'Streamable::stream_to()' or 'Streamable::to_stream()' must be overridden");
    }

    void Streamable::to_literal_stream(std::ostream &stream) const
    {
        this->to_stream(stream);
    }

}  // namespace cc::core::types
