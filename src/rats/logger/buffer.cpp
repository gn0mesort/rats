#include "rats/logger/buffer.hpp"

#include "config.hpp"

#include <cstdio>

#include <vector>
#include <mutex>
#include <utility>
#include <iostream>

#ifdef CONFIG_MESON_SYSTEM_LINUX
#  include <unistd.h>
#elifdef CONFIG_MESON_SYSTEM_WINDOWS
#  include <Windows.h>
#endif

#include "rats/error.hpp"

#include "rats/logger/sink.hpp"
#ifdef CONFIG_MESON_SYSTEM_LINUX
#  include "rats/linux/logger/sink.hpp"
#elifdef CONFIG_MESON_SYSTEM_WINDOWS
#  include "rats/windows/logger/sink.hpp"
#endif

namespace {

  struct context__ final {
    rats::logger::eviction_policy eviction_policy;
    rats::logger::severity max_severity;
    rats::logger::buffer message_buffer;
    std::vector<std::unique_ptr<rats::logger::sink>> sinks;
    std::array<char, 1024> output_buffer;
  };

  struct context_dtor__ final {
    void operator()(context__* p) const noexcept;
  };

  void flush_messages__();
  context__* prepare_logger__();

  std::mutex sg_lock;

  std::unique_ptr<context__, context_dtor__> sg_context{ prepare_logger__() };

  void context_dtor__::operator()(context__* p) const noexcept {
    auto lock = std::lock_guard{ sg_lock };
    flush_messages__();
    delete p;
  }

  std::string_view severity_to_color__(const rats::logger::severity severity) {
    switch (severity)
    {
    case rats::logger::severity::critical:
    case rats::logger::severity::error:
      return "\x1b[31m";
    case rats::logger::severity::warning:
      return "\x1b[33m";
    case rats::logger::severity::debug:
      return "\x1b[36m";
    default:
      return "";
    }
  }

  void push_message__() {
    const auto& record = sg_context->message_buffer.front();
    if (static_cast<std::size_t>(record.severity()) > static_cast<std::size_t>(sg_context->max_severity))
    {
      return;
    }
    const auto res = std::format_to_n(sg_context->output_buffer.begin(), sg_context->output_buffer.size() - 1,
                                      "[{:%F %R:%S%z}] [{}] [{}] [{}]: {}\n",
                                      std::chrono::time_point_cast<std::chrono::milliseconds>(record.timestamp()),
                                      CONFIG_MESON_PROJECT_NAME, record.origin(), to_string(record.severity()),
                                      record.content());
    *res.out = '\n';
    auto color = std::string_view{ };
    const auto reset_color = std::string_view{ "\x1b[0m" };
    for (auto& sink : sg_context->sinks)
    {
      if (sink->supports_color())
      {
        color = severity_to_color__(record.severity());
        sink->write(color.data(), color.size());
        sink->write(sg_context->output_buffer.data(), res.size);
        sink->write(reset_color.data(), color.size());
      }
      else
      {
        sink->write(sg_context->output_buffer.data(), res.size);
      }
    }
  }

  void flush_messages__() {
    while (!sg_context->message_buffer.empty())
    {
      push_message__();
      sg_context->message_buffer.pop();
    }
    for (auto& sink : sg_context->sinks)
    {
      sink->flush();
    }
  }

  context__* prepare_logger__() {
    auto lock = std::lock_guard{ sg_lock };
#ifdef NDEBUG
    const auto severity = rats::logger::severity::info;
#else
    const auto severity = rats::logger::severity::debug;
#endif
    auto res = new context__{ rats::logger::eviction_policy::flush, severity, { }, { }, { } };
    try
    {
#ifdef CONFIG_MESON_SYSTEM_LINUX
      res->sinks.emplace_back(new rats::linux::logger::native_sink{ STDERR_FILENO });
#elifdef CONFIG_MESON_SYSTEM_WINDOWS
      res->sinks.emplace_back(new rats::windows::logger::native_sink{ GetStdHandle(STD_ERROR_HANDLE) });
#else
      res->sinks.emplace_back(new rats::logger::ostream_sink{ std::cerr });
#endif
    }
    catch (...)
    {
      res->sinks.emplace_back(new rats::logger::ostream_sink{ std::cerr });
      res->message_buffer.push(rats::logger::severity::warning, "logger", "Allocating a native sink failed. The "
                               "logger will use a standard fallback instead.");
    }
    return res;
  }

}

namespace rats::logger {

  severity buffer::message::severity() const noexcept {
    return m_severity;
  }

  buffer::message::time_point_type buffer::message::timestamp() const noexcept {
    return m_timestamp;
  }

  std::string_view buffer::message::origin() const noexcept {
    return std::string_view{ m_origin.data(), m_origin_length };
  }

  std::string_view buffer::message::content() const noexcept {
    return std::string_view{ m_content.data(), m_content_length };
  }

  buffer::buffer() :
  m_remove_index{ LOGGER_BUFFER_LENGTH },
  m_insert_index{ 0 },
  m_buffer{ new std::array<message, LOGGER_BUFFER_LENGTH>{ } } { }

  bool buffer::full() const {
    return m_remove_index == m_insert_index;
  }

  bool buffer::empty() const {
    return m_remove_index >= LOGGER_BUFFER_LENGTH;
  }

  void buffer::push(const enum severity severity, const std::string_view& origin, const std::string_view& content) {
    if (m_insert_index == m_remove_index)
    {
      return;
    }
    if (m_remove_index >= LOGGER_BUFFER_LENGTH)
    {
      m_remove_index = m_insert_index;
    }
    auto& record = (*m_buffer)[m_insert_index];
    record.m_timestamp = std::chrono::system_clock::now();
    record.m_severity = severity;
    record.m_origin_length = std::snprintf(record.m_origin.data(), LOGGER_MAX_BUFFER_MESSAGE_ORIGIN_LENGTH, "%s",
                                           origin.data());
    record.m_content_length = std::snprintf(record.m_content.data(), LOGGER_MAX_BUFFER_MESSAGE_CONTENT_LENGTH, "%s",
                                            content.data());
    m_insert_index = (m_insert_index + 1) & (LOGGER_BUFFER_LENGTH - 1);
  }

  void buffer::pop() {
    if (m_remove_index >= LOGGER_BUFFER_LENGTH)
    {
      throw rats::error{ "logger", "The buffer is empty." };
    }
    m_remove_index = (m_remove_index + 1) & (LOGGER_BUFFER_LENGTH - 1);
    if (m_remove_index == m_insert_index)
    {
      m_remove_index = LOGGER_BUFFER_LENGTH;
    }
  }

  const buffer::message& buffer::front() const {
    if (m_remove_index >= LOGGER_BUFFER_LENGTH)
    {
      throw rats::error{ "logger", "The buffer is empty." };
    }
    return (*m_buffer)[m_remove_index];
  }

  void apply_eviction_policy(const eviction_policy policy) {
    auto lock = std::lock_guard{ sg_lock };
    sg_context->eviction_policy = policy;
  }

  void apply_max_severity(const enum severity severity) {
    auto lock = std::lock_guard{ sg_lock };
    sg_context->max_severity = severity;
  }

  void add_sink(std::unique_ptr<class sink>&& sink) {
    auto lock = std::lock_guard{ sg_lock };
    sg_context->sinks.emplace_back(std::move(sink));
  }

  void log(const enum severity severity, const std::string_view& origin, const std::string_view& content) {
    auto lock = std::lock_guard{ sg_lock };
    if (sg_context->message_buffer.full())
    {
      switch (sg_context->eviction_policy)
      {
      case eviction_policy::drop:
        return;
      case eviction_policy::flush:
        flush();
        break;
      case eviction_policy::push:
        push_message__();
        sg_context->message_buffer.pop();
        break;
      case eviction_policy::evict:
        sg_context->message_buffer.pop();
        break;
      default:
        break;
      }
    }
    sg_context->message_buffer.push(severity, origin, content);
  }

  void critical(const std::string_view& origin, const std::string_view& content) {
    log(severity::critical, origin, content);
  }

  void error(const std::string_view& origin, const std::string_view& content) {
    log(severity::error, origin, content);
  }

  void warning(const std::string_view& origin, const std::string_view& content) {
    log(severity::warning, origin, content);
  }

  void info(const std::string_view& origin, const std::string_view& content) {
    log(severity::info, origin, content);
  }

  void debug(const std::string_view& origin, const std::string_view& content) {
    log(severity::debug, origin, content);
  }

  void flush() {
    auto lock = std::lock_guard{ sg_lock };
    flush_messages__();
  }

  std::string_view to_string(const enum severity severity) {
    switch (severity)
    {
    case rats::logger::severity::critical:
      return "CRITICAL";
    case rats::logger::severity::error:
      return "ERROR";
    case rats::logger::severity::warning:
      return "WARNING";
    case rats::logger::severity::info:
      return "INFO";
    case rats::logger::severity::debug:
      return "DEBUG";
    default:
      return "UNKNOWN";
    }
  }

}
