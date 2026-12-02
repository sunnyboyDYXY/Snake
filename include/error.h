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
  bool checkFatalError() const { return HasFatalError; }

  void error(const std::string &Message) {
    HasFatalError = true;
    Messages.push_back({Fatal, Message});
  }

  void clear() {
    Messages.clear();
    HasFatalError = false;
  }

  // 防御：没有错误时返回空串，避免 Messages.back() 对空 vector 解引用。
  std::string getErrorString() const {
    return Messages.empty() ? std::string{} : Messages.back().Message;
  }
};

} // namespace error

} // namespace snake
