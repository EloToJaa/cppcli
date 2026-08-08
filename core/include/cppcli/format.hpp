#pragma once

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace cppcli {

using Document = nlohmann::ordered_json;

class Format {
public:
  virtual ~Format() = default;

  [[nodiscard]] virtual std::string_view name() const noexcept = 0;
  [[nodiscard]] virtual Document parse(std::string_view input) const = 0;
  [[nodiscard]] virtual std::string
  serialize(const Document &document) const = 0;
};

class JsonFormat final : public Format {
public:
  [[nodiscard]] std::string_view name() const noexcept override;
  [[nodiscard]] Document parse(std::string_view input) const override;
  [[nodiscard]] std::string serialize(const Document &document) const override;
};

class XmlFormat final : public Format {
public:
  [[nodiscard]] std::string_view name() const noexcept override;
  [[nodiscard]] Document parse(std::string_view input) const override;
  [[nodiscard]] std::string serialize(const Document &document) const override;
};

class YamlFormat final : public Format {
public:
  [[nodiscard]] std::string_view name() const noexcept override;
  [[nodiscard]] Document parse(std::string_view input) const override;
  [[nodiscard]] std::string serialize(const Document &document) const override;
};

class TomlFormat final : public Format {
public:
  [[nodiscard]] std::string_view name() const noexcept override;
  [[nodiscard]] Document parse(std::string_view input) const override;
  [[nodiscard]] std::string serialize(const Document &document) const override;
};

[[nodiscard]] const Format &format_for(std::string_view name);

} // namespace cppcli
