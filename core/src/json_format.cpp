#include "cppcli/format.hpp"

namespace cppcli {

std::string_view JsonFormat::name() const noexcept { return "json"; }

Document JsonFormat::parse(std::string_view input) const {
  return Document::parse(input);
}

std::string JsonFormat::serialize(const Document &document) const {
  return document.dump(2) + '\n';
}

} // namespace cppcli
