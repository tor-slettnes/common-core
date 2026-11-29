// -*- c++ -*-
//==============================================================================
/// @file vfs-signals.c++
/// @brief VFS service - signals
/// @author Tor Slettnes
//==============================================================================

#include "vfs-signals.h++"

namespace cc::platform::vfs
{
    //--------------------------------------------------------------------------
    // Signals

    core::signal::SharedMappingSignal<Context> signal_context(
        "context",
        true);

    core::signal::SharedMappingSignal<Context> signal_context_in_use(
        "context_in_use",
        true);
}  // namespace cc::platform::vfs
