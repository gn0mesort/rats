#ifndef RATS_LINUX_LOGGER_SINK_HPP
#define RATS_LINUX_LOGGER_SINK_HPP

#include "rats/logger/sink.hpp"

namespace rats::linux::logger {

  class native_sink final : public rats::logger::sink {
  private:
    int m_fd;
    bool m_owning;
    bool m_color;
  public:
    native_sink() = delete;
    native_sink(const int fd, const rats::logger::color_support color);
    explicit native_sink(const int fd);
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
