#ifndef RATS_LOGGER_BUFFER
#define RATS_LOGGER_BUFFER

#include <cstddef>

#include <chrono>
#include <array>
#include <memory>
#include <string_view>

namespace rats::logger {

  class sink;

  constexpr std::size_t LOGGER_MAX_BUFFER_MESSAGE_ORIGIN_LENGTH{ 32 };
  constexpr std::size_t LOGGER_MAX_BUFFER_MESSAGE_CONTENT_LENGTH{ 256 };
  constexpr std::size_t LOGGER_BUFFER_LENGTH{ 32 };

  enum class eviction_policy : std::size_t {
    drop,
    flush,
    push,
    evict
  };

  enum class severity : std::size_t {
    critical = 0,
    error = 1,
    warning = 2,
    info = 3,
    debug = 4,
    verbose = debug,
    trace = debug,
    fatal = critical
  };

  class buffer final {
  public:
    class message final {
    private:
      friend class buffer;
    public:
      using time_point_type = std::chrono::system_clock::time_point;
    private:
      enum severity m_severity;
      time_point_type m_timestamp;
      std::size_t m_origin_length;
      std::size_t m_content_length;
      std::array<char, LOGGER_MAX_BUFFER_MESSAGE_ORIGIN_LENGTH> m_origin;
      std::array<char, LOGGER_MAX_BUFFER_MESSAGE_CONTENT_LENGTH> m_content;
    public:
      message() = default;
      message(const message& other) = delete;
      message(message&& other) = delete;

      ~message() noexcept = default;

      message& operator=(const message& rhs) = delete;
      message& operator=(message&& rhs) = delete;

      enum severity severity() const noexcept;
      time_point_type timestamp() const noexcept;
      std::string_view origin() const noexcept;
      std::string_view content() const noexcept;
    };
  private:
    std::size_t m_remove_index;
    std::size_t m_insert_index;
    std::unique_ptr<std::array<message, LOGGER_BUFFER_LENGTH>> m_buffer;
  public:
    buffer();
    buffer(const buffer& other) = delete;
    buffer(buffer&& other) = delete;

    ~buffer() noexcept = default;

    buffer& operator=(const buffer& rhs) = delete;
    buffer& operator=(buffer&& rhs) = delete;

    bool full() const;
    bool empty() const;
    void push(const enum severity severity, const std::string_view& origin, const std::string_view& content);
    void pop();
    const message& front() const;
  };

  void apply_eviction_policy(const eviction_policy policy);
  void apply_max_severity(const enum severity severity);
  void add_sink(std::unique_ptr<class sink>&& sink);
  void log(const enum severity severity, const std::string_view& origin, const std::string_view& content);
  void critical(const std::string_view& origin, const std::string_view& content);
  void error(const std::string_view& origin, const std::string_view& content);
  void warning(const std::string_view& origin, const std::string_view& content);
  void info(const std::string_view& origin, const std::string_view& content);
  void debug(const std::string_view& origin, const std::string_view& content);
  void flush();

  std::string_view to_string(const enum severity severity);

  template <typename... Args>
  void critical(const std::string_view& origin, const std::format_string<Args...>& message, Args&&... args) {
    critical(origin, std::vformat(message.get(), std::make_format_args(args...)));
  }

  template <typename... Args>
  void error(const std::string_view& origin, const std::format_string<Args...>& message, Args&&... args) {
    error(origin, std::vformat(message.get(), std::make_format_args(args...)));
  }

  template <typename... Args>
  void warning(const std::string_view& origin, const std::format_string<Args...>& message, Args&&... args) {
    warning(origin, std::vformat(message.get(), std::make_format_args(args...)));
  }

  template <typename... Args>
  void info(const std::string_view& origin, const std::format_string<Args...>& message, Args&&... args) {
    info(origin, std::vformat(message.get(), std::make_format_args(args...)));
  }

  template <typename... Args>
  void debug(const std::string_view& origin, const std::format_string<Args...>& message, Args&&... args) {
    debug(origin, std::vformat(message.get(), std::make_format_args(args...)));
  }

}

#endif
