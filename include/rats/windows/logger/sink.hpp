#ifndef RATS_WINDOWS_LOGGER_SINK_HPP
#define RATS_WINDOWS_LOGGER_SINK_HPP

#include <Windows.h>

#include "rats/logger/sink.hpp"

namespace rats::windows::logger {

  class native_sink final : public rats::logger::sink {
  private:
    HANDLE m_handle;
    bool m_owning;
    bool m_color;
  public:
    native_sink() = delete;
    native_sink(const HANDLE handle, const rats::logger::color_support color);
    explicit native_sink(const HANDLE handle);
    native_sink(const std::filesystem::path& path, const rats::logger::color_support color);
    explicit native_sink(const std::filesystem::path& path);
    native_sink(const native_sink& other) = delete;
    native_sink(native_sink&& other) = delete;

    ~native_sink() noexcept;

    native_sink& operator=(const native_sink& rhs) = delete;
    native_sink& operator=(native_sink&& rhs) = delete;

    std::streamsize write(const char *const b, const std::streamsize count) override;
    void flush() override;
    bool supports_color() const override;
  };

}

#endif
