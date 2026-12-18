#pragma once
#include "Generated/VersionOverride.h"

// The version in progress. A beta build overrides it with the version it reports to the update
// check (build.bat passes /p:InternalVersion=4.0.1.0, written to Generated\VersionOverride.h): no hand edits for betas.
#ifdef APP_VERSION_OVERRIDE
#define APP_VERSION_MAJOR  APP_OV_MAJOR
#define APP_VERSION_MINOR  APP_OV_MINOR
#define APP_VERSION_PATCH  APP_OV_PATCH
#define APP_VERSION_BUILD  APP_OV_BUILD
#define APP_VERSION_STRING APP_OV_STRING
#else
#define APP_VERSION_MAJOR 4
#define APP_VERSION_MINOR 0
#define APP_VERSION_PATCH 1
#define APP_VERSION_BUILD 1
#define APP_VERSION_STRING "4.0.1.1"
#endif

// Exe properties (Explorer, Task Manager)
#define APP_PRODUCT     "Sonic Racing CrossWorlds Save Manager"
#define APP_AUTHORS     "An Average Developer"
#define APP_DESCRIPTION "A simple save file manager for Sonic Racing CrossWorlds"
#define APP_EXE_NAME    "SonicRacingSaveManager.exe"
