#include "rats/error.hpp"

namespace rats {

  error::error(const std::string& origin, const std::string& message, const std::source_location& location) :
  m_origin{ origin },
  m_message{ message },
  m_location{ location } { }

  error::error(const std::string& message, const std::source_location& location) :
  error{ "application", message, location } { }

  const char* error::what() const noexcept {
    return m_message.data();
  }

  const std::string& error::message() const noexcept {
    return m_message;
  }

  const std::string& error::origin() const noexcept {
    return m_origin;
  }

  const std::source_location& error::location() const noexcept {
    return m_location;
  }

}
