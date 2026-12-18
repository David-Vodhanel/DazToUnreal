#include "dzplugin.h"
#include "dzapp.h"

#include "version.h"
#include "DzUnrealAction.h"
#include "DzUnrealDialog.h"

#include "dzbridge.h"

// Daz Studio 6.25 and 6.26 each need their own build. The MSBuild projects pass the SDK
// minor version they were asked for, so a wrong DazSdk6Dir stops here.
#if defined(DTU_DAZ6_SDK_MINOR) && DZ_SDK_VERSION_MINOR != DTU_DAZ6_SDK_MINOR
#error "The Daz Studio SDK headers are not the version this build was configured for"
#endif

// An older dzbridge-common builds a DLL without the SDK version tag, which Daz Studio 6.26
// does not load.
#if defined(DTU_DAZ6) && defined(DZ_PLUGIN_SDK_VERSION_TAG) && !defined(DTU_PLUGIN_SDK_VERSION_TAG)
#error "dzbridge-common is out of date. Run: git submodule update --init"
#endif

CPP_PLUGIN_DEFINITION("Daz To Unreal Bridge");

DZ_PLUGIN_AUTHOR("Daz 3D, Inc");

DZ_PLUGIN_VERSION(PLUGIN_MAJOR, PLUGIN_MINOR, PLUGIN_REV, PLUGIN_BUILD);

#ifdef _DEBUG
DZ_PLUGIN_DESCRIPTION(QString(
"<b>Pre-Release DazToUnreal Bridge v%1.%2.%3.%4 </b><br>\
<a href = \"https://github.com/daz3d/DazToUnreal\">Github</a><br><br>"
).arg(PLUGIN_MAJOR).arg(PLUGIN_MINOR).arg(PLUGIN_REV).arg(PLUGIN_BUILD));
#else
DZ_PLUGIN_DESCRIPTION(QString(
"This plugin provides the ability to send assets to Unreal Engine. \
Documentation and source code are available on <a href = \"https://github.com/daz3d/DazToUnreal\">Github</a>.<br>"
));
#endif

DZ_PLUGIN_CLASS_GUID(DzUnrealAction, 99F42CAE-CD02-49BC-A7CE-C0CF4EDD7609);
NEW_PLUGIN_CUSTOM_CLASS_GUID(DzUnrealDialog, b7c0b573-bd61-452c-92c1-9560459b4e89);

#ifdef UNITTEST_DZBRIDGE

#include "UnitTest_DzUnrealAction.h"
#include "UnitTest_DzUnrealDialog.h"

DZ_PLUGIN_CLASS_GUID(UnitTest_DzUnrealAction, a56200a2-165d-4256-bf58-76f14877873b);
DZ_PLUGIN_CLASS_GUID(UnitTest_DzUnrealDialog, 20040432-2662-488c-9b23-e50c09d6dc67);

#endif