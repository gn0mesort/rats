#ifndef RATS_ERROR_HPP
#define RATS_ERROR_HPP

#include <exception>
#include <string>
#include <source_location>

namespace rats {

  class error final : public std::exception {
  private:
    std::string m_origin;
    std::string m_message;
    std::source_location m_location;
  public:
    error(const std::string& origin, const std::string& message,
          const std::source_location& location = std::source_location::current());
    error(const std::string& message, const std::source_location& location = std::source_location::current());
    error(const error& other) = default;
    error(error&& other) = default;

    ~error() noexcept = default;

    error& operator=(const error& rhs) = default;
    error& operator=(error&& rhs) = default;

    const char* what() const noexcept override;
    const std::string& message() const noexcept;
    const std::string& origin() const noexcept;
    const std::source_location& location() const noexcept;
  };

}

#endif
