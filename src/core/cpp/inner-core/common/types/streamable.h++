/// -*- c++ -*-
//==============================================================================
/// @file streamable.h++
/// @brief Base to facilitate output sreaming to a data class
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include <sstream>
#include <string>

namespace cc::core::types
{
    class Streamable
    {
        friend std::ostream &operator<<(std::ostream &stream, const Streamable &obj);

    public:
        /// @brief
        ///     Send a representation of this object to the output stream.
        ///
        /// @note
        ///     Implementations must overload eitehr this method or
        ///     `to_output_stream()`, below.
        ///
        /// @param[in] stream
        ///     Ouptut stream to which this object is to be printed
        ///
        /// @param[in] literal
        ///     Use literal representation format, suitable for parsers
        virtual void to_stream(std::ostream &stream, bool literal = false) const;

        /// Convenience wrapper around the above, making use of the same
        /// implementation for plain string conversion.
        std::string to_string(bool literal = false) const;

    protected:
        /// @brief
        ///     Send a friendly representation of this object to the output stream.
        ///
        /// @note
        ///     Implementations may overload this in lieu of `to_stream()`
        ///     generate a literal representation.
        virtual void to_simple_stream(std::ostream &stream) const;

        /// @brief
        ///     Send a literal representation of this object to the output stream.
        ///
        /// @note
        ///     Implementations may overload this in lieu of `to_stream()`
        ///     generate a literal representation.
        virtual void to_literal_stream(std::ostream &stream) const;
    };

}  // namespace cc::core::types
