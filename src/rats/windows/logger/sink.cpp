#include "rats/windows/logger/sink.hpp"

namespace {

  bool windows_is_color_console__(const HANDLE handle) {
    if (handle != INVALID_HANDLE_VALUE)
    {
      if (GetFileType(handle) == FILE_TYPE_CHAR)
      {
        auto mode = DWORD{ };
        if (GetConsoleMode(handle, &mode))
        {
          return mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        }
      }
    }
    return false;
  }

}

namespace rats::windows::logger {


  native_sink::native_sink(const HANDLE handle, const rats::logger::color_support color) :
  m_handle{ handle },
  m_owning{ false },
  m_color{ false } {
    if (m_handle == INVALID_HANDLE_VALUE)
    {
      throw rats::error{ "logger", "The input handle is invalid." };
    }
    switch (color)
    {
    case rats::logger::color_support::detect:
      m_color =  windows_is_color_console__(m_handle);
      break;
    case rats::logger::color_support::enabled:
      m_color = true;
      break;
    default:
      break;
    }
  }

  native_sink::native_sink(const HANDLE handle) :
  native_sink{ handle, rats::logger::color_support::detect } { }

  native_sink::native_sink(const std::filesystem::path& path, const rats::logger::color_support color) :
  m_handle{ INVALID_HANDLE_VALUE },
  m_owning{ true },
  m_color{ false } {
    const auto wstr = path.wstring();
    m_handle = CreateFileW(wstr.data(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (m_handle == INVALID_HANDLE_VALUE)
    {
      throw rats::error{ "logger" std::format("The application failed to open \"{}\"", path.string()) };
    }
    switch (color)
    {
    case rats::logger::color_support::detect:
      m_color =  windows_is_color_console__(m_handle);
      break;
    case rats::logger::color_support::enabled:
      m_color = true;
      break;
    default:
      break;
    }
  }

  native_sink::native_sink(const std::filesystem::path& path) :
  native_sink{ path, rats::logger::color_support::detect } { }

  native_sink::~native_sink() noexcept {
    if (m_owning)
    {
      // Same issue here as POSIX close(). This can fail. It probably never fails. If it does fail, not even logging
      // is safe. This is probably happening during logger tear-down, so you're screwed!!
      CloseHandle(m_handle);
    }
  }


  std::streamsize native_sink::write(const char *const b, const std::streamsize count) {
    auto written = DWORD{ };
    if (!WriteFile(m_handle, b, count, &written, nullptr) || written < count)
    {
      throw rats::error{ "logger", "An error occurred while writing to a sink." };
    }
    return written;
  }

  void native_sink::flush() {
    return;
  }

  bool native_sink::supports_color() const {
    return m_color;
  }

}
