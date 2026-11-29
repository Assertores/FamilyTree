#pragma once

// A Detail of a Person as the Browsing Application holds it (docs/decisions/adr_0043.md): unknown,
// known not to exist, or given with its value. Only the Context adapter tells the three apart.

#include <cassert>
#include <cstdint>
#include <utility>

enum class DetailState : std::uint8_t { Unknown, KnownNotToExist, Given };

template <class Value>
class Detail {
public:
	// An unknown Detail.
	Detail() = default;

	static Detail KnownNotToExist() {
		Detail result;
		result.myState = DetailState::KnownNotToExist;
		return result;
	}

	static Detail Given(Value aValue) {
		Detail result;
		result.myState = DetailState::Given;
		result.myValue = std::move(aValue);
		return result;
	}

	[[nodiscard]] DetailState State() const { return myState; }

	// The value of a given Detail; must not be asked for otherwise.
	[[nodiscard]] const Value& Get() const {
		// clang-tidy 23 reports every assert as one that could be a static_assert.
		// NOLINTNEXTLINE(cert-dcl03-c,misc-static-assert)
		assert(myState == DetailState::Given);
		return myValue;
	}

private:
	DetailState myState = DetailState::Unknown;
	Value myValue{};
};
