#pragma once

#include <string>
#include <vector>

namespace snake {

namespace error {

enum ErrorType {
  Fatal,
};

struct ErrorMessage {
  ErrorType Ty;
  std::string Message;
};

class ErrorListener {
  bool HasFatalError = false;
  std::vector<ErrorMessage> Messages;

public:
  bool checkFatalError() { return HasFatalError; }
  void error(const std::string &Message) {}
};

} // namespace error

} // namespace snake
