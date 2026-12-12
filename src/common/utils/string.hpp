#pragma once
#include "memory.hpp"
#include <cstdint>

#ifndef ARRAYSIZE
template <class Type, size_t n>
size_t ARRAYSIZE(Type (&)[n]) { return n; }
#endif

namespace utils::string
{
	template <size_t Buffers, size_t MinBufferSize>
	class va_provider final
	{
	public:
		static_assert(Buffers != 0 && MinBufferSize != 0, "Buffers and MinBufferSize mustn't be 0");

		va_provider() : current_buffer_(0)
		{
		}

		char* get(const char* format, const va_list ap)
		{
			++this->current_buffer_ %= ARRAYSIZE(this->string_pool_);
			auto entry = &this->string_pool_[this->current_buffer_];

			if (!entry->size || !entry->buffer)
			{
				throw std::runtime_error("String pool not initialized");
			}

			while (true)
			{
				const int res = vsnprintf_s(entry->buffer, entry->size, _TRUNCATE, format, ap);
				if (res > 0) break; // Success
				if (res == 0) return nullptr; // Error

				entry->double_size();
			}

			return entry->buffer;
		}

	private:
		class entry final
		{
		public:
			explicit entry(const size_t _size = MinBufferSize) : size(_size), buffer(nullptr)
			{
				if (this->size < MinBufferSize) this->size = MinBufferSize;
				this->allocate();
			}

			~entry()
			{
				if (this->buffer) memory::get_allocator()->free(this->buffer);
				this->size = 0;
				this->buffer = nullptr;
			}

			void allocate()
			{
				if (this->buffer) memory::get_allocator()->free(this->buffer);
				this->buffer = memory::get_allocator()->allocate_array<char>(this->size + 1);
			}

			void double_size()
			{
				this->size *= 2;
				this->allocate();
			}

			size_t size;
			char* buffer;
		};

		size_t current_buffer_;
		entry string_pool_[Buffers];
	};

	const char* va(const char* fmt, ...);

	std::vector<std::string> split(const std::string& s, char delim);
	std::vector<std::string> split_lines(const std::string& s);

	std::string to_lower(std::string text);
	std::string to_upper(std::string text);
	bool starts_with(const std::string& text, const std::string& substring);
	bool ends_with(const std::string& text, const std::string& substring);

	std::string dump_hex(const std::string& data, const std::string& separator = " ");

	std::string get_clipboard_data();
	std::wstring get_clipboard_data_w();
	void set_clipboard_data(const std::string& text);

	void strip(const char* in, char* out, int max);

	std::string convert(const std::wstring& wstr);
	std::wstring convert(const std::string& str);

	std::string replace(std::string str, const std::string& from, const std::string& to);

	bool find_lower(const std::string& a, const std::string& b);

	std::string truncate(const std::string& text, const size_t length, const std::string& end);

	bool strstr_lower(const char* a, const char* b);

	bool is_numeric(const std::string& text);

	std::string trim(const std::string& str, const std::string& whitespace = " \t\n\r\f\v");

	char normalize_ascii_extended(char c, char bad_char = '?');
	bool is_char_text(char c);

	std::wstring utf8_to_utf16(const char* text, const std::size_t len);
	std::string utf16_to_utf8(const wchar_t* text, const std::size_t len);

	std::wstring utf8_to_utf16(const std::string& text, const std::size_t max_len = 0xFFFF);
	std::string utf16_to_utf8(const std::wstring& text);
	std::string utf16_to_ascii(const std::wstring& text);
}
