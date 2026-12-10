// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Modules/ModuleManager.h"

// The module has no startup work: its tools are Blueprint function libraries that editor Python calls.
IMPLEMENT_MODULE(FDefaultModuleImpl, VestigeEditor);
