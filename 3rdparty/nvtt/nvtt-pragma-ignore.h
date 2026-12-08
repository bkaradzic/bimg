#if defined(_MSC_VER)
#	pragma warning(push)
#	pragma warning(disable: 4100) // warning C4100: unreferenced formal parameter
#	pragma warning(disable: 4189) // warning C4189: local variable is initialized but not referenced
#	pragma warning(disable: 4244) // warning C4244: conversion, possible loss of data
#	pragma warning(disable: 4456) // warning C4456: declaration hides previous local declaration
#	pragma warning(disable: 4458) // warning C4458: declaration hides class member
#	pragma warning(disable: 4505) // warning C4505: unreferenced function with internal linkage has been removed
#	pragma warning(disable: 4701) // warning C4701: potentially uninitialized local variable used
#	pragma warning(disable: 4702) // warning C4702: unreachable code
#elif defined(__GNUC__) || defined(__clang__)
#	pragma GCC diagnostic push
#	pragma GCC diagnostic ignored "-Wdeprecated-copy"
#	pragma GCC diagnostic ignored "-Wimplicit-fallthrough"

#	if !defined(__clang__)
#		pragma GCC diagnostic ignored "-Wclass-memaccess"
#	endif //
#endif //
