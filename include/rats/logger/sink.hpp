#ifndef RATS_LOGGER_SINK_HPP
#define RATS_LOGGER_SINK_HPP

#include <cstdio>

#include <iosfwd>
#include <filesystem>

namespace rats::logger {

  enum class color_support {
    detect,
    enabled,
    disabled
  };

  class sink {
  public:
    virtual ~sink() noexcept = default;

    virtual std::streamsize write(const char *const b, const std::streamsize count) = 0;
    virtual void flush() = 0;
    virtual bool supports_color() const = 0;
  };

  class file_sink final : public sink {
  private:
    std::FILE* m_file;
    bool m_owning;
    bool m_color;
  public:
    file_sink() = delete;
    file_sink(std::FILE& file, const color_support color);
    explicit file_sink(std::FILE& file);
    file_sink(const std::filesystem::path& path, const color_support color);
    explicit file_sink(const std::filesystem::path& path);
    file_sink(const file_sink& other) = delete;
    file_sink(file_sink&& other) = delete;

    ~file_sink() noexcept;

    file_sink& operator=(const file_sink& rhs) = delete;
    file_sink& operator=(file_sink&& rhs) = delete;

    std::streamsize write(const char *const b, const std::streamsize count) override;
    void flush() override;
    bool supports_color() const override;
  };

  class ostream_sink final : public sink {
  private:
    std::ostream* m_out;
    bool m_owning;
    bool m_color;
  public:
    ostream_sink() = delete;
    ostream_sink(std::ostream& out, const color_support color);
    explicit ostream_sink(std::ostream& out);
    ostream_sink(const std::filesystem::path& path, const color_support color);
    explicit ostream_sink(const std::filesystem::path& path);
    ostream_sink(const ostream_sink& other) = delete;
    ostream_sink(ostream_sink&& other) = default;

    ~ostream_sink() noexcept;

    ostream_sink& operator=(const ostream_sink& rhs) = delete;
    ostream_sink& operator=(ostream_sink&& rhs) = delete;

    std::streamsize write(const char *const b, const std::streamsize count) override;
    void flush() override;
    bool supports_color() const override;
  };

}

#endif
