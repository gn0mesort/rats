#include "rats/logger/sink.hpp"

#include "config.hpp"

#include <cstdlib>

#include <fstream>

#ifdef CONFIG_MESON_SYSTEM_LINUX
#  include <unistd.h>
#elifdef CONFIG_MESON_SYSTEM_WINDOWS
#  include <stdio.h>
#  include <io.h>
#  include <Windows.h>
#endif

#include "rats/error.hpp"

namespace {

#ifdef CONFIG_MESON_SYSTEM_WINDOWS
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
#endif

  bool file_is_color_terminal__(std::FILE *const file) {
    if (const auto *const env = std::getenv("NO_COLOR"); env && env[0])
    {
      return false;
    }
#ifdef CONFIG_MESON_SYSTEM_LINUX
    const auto fd = fileno(file);
    if (fd < 0)
    {
      throw rats::error{ "logger", "The input file has no file descriptor. This is weird." };
    }
    return isatty(fd);
#elifdef CONFIG_MESON_SYSTEM_WINDOWS
    const auto fd = _fileno(file);
    if (fd < 0)
    {
      throw rats::error{ "logger", "The input file has no file descriptor. This is weird." };
    }
    const auto osfhandle = _get_osfhandle(fd);
    if (osfhandle < 0)
    {
      return false;
    }
    return windows_is_color_console__(reinterpret_cast<HANDLE>(osfhandle));
#endif
  }

}

namespace rats::logger {

  file_sink::file_sink(std::FILE& file, const color_support color) :
  m_file{ &file },
  m_owning{ false },
  m_color{ false } {
    switch (color)
    {
    case color_support::detect:
      m_color = file_is_color_terminal__(m_file);
      break;
    case color_support::enabled:
      m_color = true;
      break;
    default:
      break;
    }
  }

  file_sink::file_sink(std::FILE& file) :
  file_sink{ file, color_support::detect } { }

  file_sink::file_sink(const std::filesystem::path& path, const color_support color) :
  m_file{ nullptr },
  m_owning{ true },
  m_color{ false } {
    const auto pstr = path.string();
    m_file = std::fopen(pstr.data(), "wb");
    if (!m_file)
    {
      throw rats::error{ "logger", std::format("The application failed to open \"{}\"", pstr) };
    }
    switch (color)
    {
    case color_support::detect:
      m_color = file_is_color_terminal__(m_file);
      break;
    case color_support::enabled:
      m_color = true;
      break;
    default:
      break;
    }
  }

  file_sink::file_sink(const std::filesystem::path& path) :
  file_sink{ path, color_support::detect } { }

  file_sink::~file_sink() noexcept {
    if (m_owning)
    {
      std::fclose(m_file);
    }
  }

  std::streamsize file_sink::write(const char *const b, const std::streamsize count) {
    const auto written = static_cast<std::streamsize>(std::fwrite(b, sizeof(char), count, m_file));
    if (written < count)
    {
      throw rats::error{ "logger", "An error occurred while writing to a sink." };
    }
    return written;
  }

  void file_sink::flush() {
    if (std::fflush(m_file))
    {
      throw rats::error{ "logger", "An error occurred while flushing a sink." };
    }
  }

  bool file_sink::supports_color() const {
    return m_color;
  }

  ostream_sink::ostream_sink(std::ostream& out, const color_support color) :
  m_out{ &out },
  m_owning{ false },
  m_color{ color == color_support::enabled } { }

  ostream_sink::ostream_sink(std::ostream& out) :
  ostream_sink{ out, color_support::detect } { }

  ostream_sink::ostream_sink(const std::filesystem::path& path, const color_support color) :
  m_out{ new std::ofstream{ path, std::ios::binary | std::ios::trunc } },
  m_owning{ true },
  m_color{ color == color_support::enabled } {
    if (m_out->bad())
    {
      delete m_out;
      throw rats::error{ "logger", std::format("The application failed to open \"{}\"", path.string()) };
    }
  }

  ostream_sink::ostream_sink(const std::filesystem::path& path) :
  ostream_sink{ path, color_support::detect } { }

  ostream_sink::~ostream_sink() noexcept {
    if (m_owning)
    {
      delete m_out;
    }
  }

  std::streamsize ostream_sink::write(const char *const b, const std::streamsize count) {
    m_out->write(b, count);
    if (m_out->bad())
    {
      throw rats::error{ "logger", "An error occurred while writing to a sink." };
    }
    return count;
  }

  void ostream_sink::flush() {
    m_out->flush();
    if (m_out->bad())
    {
      throw rats::error{ "logger", "An error occurred while flushing a sink." };
    }
  }

  bool ostream_sink::supports_color() const {
    return m_color;
  }

}
