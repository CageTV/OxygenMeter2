#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#ifdef OXY_NG
// alandtse's CommonLibSSE-NG (Skyrim 1.6.1170 and 1.7.x): logging goes through SKSE::log (spdlog)
#	include <spdlog/sinks/basic_file_sink.h>
#	define OXY_INFO(...) SKSE::log::info(__VA_ARGS__)
#	define OXY_DEBUG(...) SKSE::log::debug(__VA_ARGS__)
#	define OXY_CRITICAL(...) SKSE::log::critical(__VA_ARGS__)
#else
#	include "REX/REX.h"
#	define OXY_INFO(...) REX::INFO(__VA_ARGS__)
#	define OXY_DEBUG(...) REX::DEBUG(__VA_ARGS__)
#	define OXY_CRITICAL(...) REX::CRITICAL(__VA_ARGS__)
#endif

#include <ClibUtil/simpleINI.hpp>
#include <ClibUtil/numeric.hpp>
#include <xbyak/xbyak.h>

#define DLLEXPORT __declspec(dllexport)

namespace ini = clib_util::ini;
namespace string = clib_util::string;
namespace numeric = clib_util::numeric;
using namespace std::literals;

#ifndef OXY_NG
namespace stl
{
	template <class F, class T>
	void write_vfunc()
	{
		REL::Relocation<std::uintptr_t> vtbl{ F::VTABLE[0] };
		T::func = vtbl.write_vfunc(T::idx, T::thunk);
	}
}
#endif

#ifndef OXY_NG
namespace Runtime
{
	inline constexpr REL::Version SSE_1_7_99(1, 7, 99, 0);
	inline constexpr REL::Version MIN_ADDRESS_LIBRARY_V5 = SSE_1_7_99;

	[[nodiscard]] inline bool IsAtLeast1_7_99() noexcept
	{
		static bool result = REX::FModule::GetExecutingModule().GetFileVersion() >= Runtime::SSE_1_7_99;
		return result;
	}
}
#endif

#ifndef OXY_NG
#include "Version.h"
#endif
