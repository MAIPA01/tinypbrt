// Failed asserts of the wrapper: the message on stderr and the result after the assert. Debug builds stop at a failed
// assert (except MSVC, test_environment.cpp), release builds continue, TPBRT_DISABLE_ASSERT_ON_RELEASE turns them off.
#include <cpp_test_helpers.hpp>

#include <array>
#include <string>

namespace {
	/// @brief What a failed tpbrt_assert does in this build.
	enum class assert_mode : tpbrt::uchar_t { Off, Logs, Stops };

#if defined(NDEBUG) && defined(TPBRT_DISABLE_ASSERT_ON_RELEASE)
	constexpr assert_mode Mode = assert_mode::Off;
#elif !defined(NDEBUG) && !defined(_MSC_VER)
	constexpr assert_mode Mode = assert_mode::Stops;
#else
	constexpr assert_mode Mode = assert_mode::Logs;
#endif

	/// @brief Runs code with a failed assert: the message on stderr, then check() of what the code returned.
	template<class Code, class Check>
	void expect_failed_assert(const Code& code, const std::string& message, const Check& check) {
			if constexpr (Mode == assert_mode::Stops) { EXPECT_DEATH(static_cast<void>(code()), message); }
			else {
				testing::internal::CaptureStderr();
				const auto value		 = code();
				const std::string output = testing::internal::GetCapturedStderr();
					if constexpr (Mode == assert_mode::Logs) { EXPECT_NE(output.find(message), std::string::npos) << output; }
					else { EXPECT_TRUE(output.empty()) << output; }
				check(value);
			}
	}
} // namespace

TEST(cpp_asserts, setter_with_an_invalid_value_keeps_it_and_reports_it) {
	static constexpr tpbrt::uint_t TooFew = tpbrt::load_options::MinAroundSegments - 1u;
	expect_failed_assert(
	  [] { return tpbrt::load_options().set_cylinder_segments(TooFew, tpbrt::load_options::MinAlongSegments); },
	  "invalid load options",
	  [](const tpbrt::load_options& options) {
		  EXPECT_EQ(options.cylinder_u_segments(), TooFew);
		  EXPECT_EQ(options.validate(), tpbrt::result::InvalidLoadOptions);
	  }
	);
}

TEST(cpp_asserts, loading_with_invalid_options_is_reported_and_fails) {
	tpbrt::load_options options;
	options.native.cylinder_u_segments = tpbrt::load_options::MinAroundSegments - 1u;
	expect_failed_assert([&] { return tpbrt::load_scene_from_memory("WorldBegin\n", ".", options); }, "invalid load options",
	  [](const tpbrt::expected<tpbrt::scene>& loaded) { EXPECT_EQ(loaded.get_error(), tpbrt::result::InvalidLoadOptions); });
}

TEST(cpp_asserts, expected_with_success_as_the_error_is_reported) {
	expect_failed_assert([] { return tpbrt::expected<int>(tpbrt::result::Success); }, "result::Success is not an error",
	  [](const tpbrt::expected<int>& value) { EXPECT_FALSE(value.has_value()); });
}

TEST(cpp_asserts, owning_array_with_more_elements_than_its_capacity_keeps_the_capacity) {
	using owned_array									  = tpbrt::array<std::array<tpbrt::float_t, 2>>;
	static constexpr std::array<tpbrt::float_t, 2> Values = { 1.0f, 2.0f };
	expect_failed_assert([] { return owned_array(Values, Values.size() + 1u); }, "3 elements in an array of capacity 2",
	  [](const owned_array& owned) {
		  // regression: the size was the count, so the elements after the capacity were read from outside the array
		  EXPECT_EQ(owned.size(), Values.size());
		  EXPECT_EQ(owned.back(), Values.back());
	  });
}

TEST(cpp_asserts, index_out_of_range_is_reported) {
	static constexpr std::array<tpbrt::float_t, 2> Values = { 1.0f, 2.0f };
	const tpbrt::array<std::array<tpbrt::float_t, 2>> owned(Values);
	// only reported: operator[] is unchecked like std::span after the assert (EXPECT_DEATH is called through the
	// template: MSVC does not compile its labels in a discarded statement)
		if constexpr (Mode == assert_mode::Stops) {
			expect_failed_assert([&] { return owned[2]; }, "index 2 of an array of 2 elements", [](tpbrt::float_t) {});
		}
		else { GTEST_SKIP() << "operator[] reads outside of the array after the assert"; }
}
