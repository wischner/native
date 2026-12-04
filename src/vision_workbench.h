//
// Declares Vision's acceptance workbench for public features that have no
// other Vision window: password entry, tab strips, standard icons, image
// filters, persistent configuration, screens and drag pointer capture.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once

namespace vision
{
    //
    // Run the UAT workbench as the application's only top-level window.
    //
    // Returns:
    //      The app::run() result.
    //
    // Notes:
    //      Each launch increments a persistent counter, so a restart
    //      verifies the user configuration store.
    //
    int run_workbench();
}
