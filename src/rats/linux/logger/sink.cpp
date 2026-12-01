#include "rats/linux/logger/sink.hpp"

#include <cstdlib>

#include <unistd.h>
#include <fcntl.h>

#include "rats/error.hpp"

namespace {

  bool fd_is_color_terminal__(const int fd) {
    if (const auto *const env = std::getenv("NO_COLOR"); env && env[0])
    {
      return false;
    }
    return isatty(fd);
  }

}

namespace rats::linux::logger {

  native_sink::native_sink(const int fd, const rats::logger::color_support color) :
  m_fd{ fd },
  m_owning{ false },
  m_color{ false } {
    if (m_fd < 0)
    {
      throw rats::error{ "logger", "The input file descriptor is invalid." };
    }
    switch (color)
    {
    case rats::logger::color_support::detect:
      m_color =  fd_is_color_terminal__(m_fd);
      break;
    case rats::logger::color_support::enabled:
      m_color = true;
      break;
    default:
      break;
    }
  }

  native_sink::native_sink(const int fd) :
  native_sink{ fd, rats::logger::color_support::detect } { }

  native_sink::native_sink(const std::filesystem::path& path, const rats::logger::color_support color) :
  m_fd{ -1 },
  m_owning{ true },
  m_color{ false } {
    m_fd = creat(path.c_str(), 0666);
    if (m_fd < 0)
    {
      throw rats::error{ "logger", std::format("The application failed to open \"{}\"", path.string()) };
    }
    switch (color)
    {
    case rats::logger::color_support::detect:
      m_color =  fd_is_color_terminal__(m_fd);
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
      // This *can* fail. In this case, normally I would choose to log the error and proceed (since the destructor is
      // noexcept. However, this is logger infrastructure so it cannot log either!
      // If this breaks, you're screwed.
      close(m_fd);
    }
  }

  std::streamsize native_sink::write(const char *const b, const std::streamsize count) {
    const auto written = ::write(m_fd, b, count);
    if (written < count)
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
