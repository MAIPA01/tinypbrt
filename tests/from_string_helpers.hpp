#pragma once
#ifndef _TINYPBRT_TESTS_FROM_STRING_HELPERS_HPP_
#define _TINYPBRT_TESTS_FROM_STRING_HELPERS_HPP_

#include <test_helpers.hpp>

#include <gtest/gtest.h>

#include <cctype>
#include <cstddef>
#include <cstring>
#include <memory>
#include <set>
#include <string>

namespace tpbrt_test {

	template<typename E>
	struct from_string_case {
		const tpbrt_char_t* text;
		E value;
	};

	template<typename E>
	using from_string_fn_t = tpbrt_result_t (*)(tpbrt_string_t, E*);

	class unterminated_string {
	public:
		explicit unterminated_string(const std::string& text)
			: _size(text.size()), _data(new tpbrt_char_t[text.empty() ? 1u : text.size()]) {
				if (!text.empty()) { std::memcpy(_data.get(), text.data(), _size); }
		}

		tpbrt_string_t get() const {
			tpbrt_string_t s;
			s.data = _data.get();
			s.size = _size;
			return s;
		}

	private:
		tpbrt_size_t _size;
		std::unique_ptr<tpbrt_char_t[]> _data;
	};

	template<typename E>
	tpbrt_result_t call_from_string(const from_string_fn_t<E> fn, const std::string& text, E* const out) {
		const unterminated_string s(text);
		return fn(s.get(), out);
	}

	inline std::string toggle_case(std::string s) {
			for (tpbrt_char_t& c : s) {
				const tpbrt_uchar_t u = static_cast<tpbrt_uchar_t>(c);
				c					  = static_cast<tpbrt_char_t>(std::isupper(u) != 0 ? std::tolower(u) : std::toupper(u));
			}
		return s;
	}

	/// @brief Checks a function on the names of all values, other_names are accepted too.
	template<typename E, tpbrt_size_t N>
	void check_from_string(const from_string_fn_t<E> fn, const from_string_case<E> (&cases)[N],
	  const tpbrt_result_t invalid_error, const E max_num, const std::set<std::string>& other_names = {}) {
		// values from 0 to the highest one (*_MAX_NUM)
		ASSERT_EQ(N, static_cast<tpbrt_size_t>(max_num) + 1u) << "test nie obejmuje wszystkich wartosci enuma";
		std::set<tpbrt_int_t> values;
		std::set<std::string> texts;
			for (const from_string_case<E>& c : cases) {
				EXPECT_TRUE(values.insert(static_cast<tpbrt_int_t>(c.value)).second)
				  << "zdublowana wartosc dla \"" << c.text << "\"";
				EXPECT_TRUE(texts.insert(c.text).second) << "zdublowany napis \"" << c.text << "\"";
			}

			for (const from_string_case<E>& c : cases) {
				SCOPED_TRACE(c.text);
				const std::string text = c.text;
				// a value of the enum other than the expected one (a value outside of the enum is undefined in C++)
				const E sentinel	   = c.value == max_num ? static_cast<E>(0) : max_num;

				E out				   = sentinel;
				EXPECT_EQ(call_from_string(fn, text, &out), TPBRT_SUCCESS);
				EXPECT_EQ(static_cast<tpbrt_int_t>(out), static_cast<tpbrt_int_t>(c.value));

				{
					const std::string buffer = text + "_tail";
					tpbrt_string_t s;
					s.data = buffer.c_str();
					s.size = text.size();
					out	   = sentinel;
					EXPECT_EQ(fn(s, &out), TPBRT_SUCCESS);
					EXPECT_EQ(static_cast<tpbrt_int_t>(out), static_cast<tpbrt_int_t>(c.value));
				}

					if (const std::string prefix = text.substr(0u, text.size() - 1u);
					  !prefix.empty() && !texts.contains(prefix)) {
						out = sentinel;
						EXPECT_EQ(call_from_string(fn, prefix, &out), invalid_error) << "prefiks \"" << prefix << "\"";
						EXPECT_EQ(static_cast<tpbrt_int_t>(out), static_cast<tpbrt_int_t>(sentinel))
						  << "wartosc nadpisana przy bledzie";
					}

					for (const std::string& bad : { text + "x", text + " ", " " + text, toggle_case(text) }) {
							if (texts.contains(bad) || other_names.contains(bad)) { continue; }
						out = sentinel;
						EXPECT_EQ(call_from_string(fn, bad, &out), invalid_error) << "\"" << bad << "\"";
						EXPECT_EQ(static_cast<tpbrt_int_t>(out), static_cast<tpbrt_int_t>(sentinel))
						  << "wartosc nadpisana przy bledzie";
					}

				EXPECT_EQ(call_from_string<E>(fn, text, nullptr), TPBRT_ERROR_INVALID_POINTER);
			}

		E out = max_num;
		EXPECT_EQ(call_from_string(fn, std::string(), &out), invalid_error);
		tpbrt_string_t null_str;
		null_str.data = nullptr;
		null_str.size = 0u;
		EXPECT_EQ(fn(null_str, &out), invalid_error);
		EXPECT_EQ(fn(null_str, nullptr), TPBRT_ERROR_INVALID_POINTER);

		EXPECT_EQ(call_from_string(fn, "definitely-not-a-pbrt-name", &out), invalid_error);
		EXPECT_EQ(static_cast<tpbrt_int_t>(out), static_cast<tpbrt_int_t>(max_num));
	}

} // namespace tpbrt_test

#endif // _TINYPBRT_TESTS_FROM_STRING_HELPERS_HPP_
