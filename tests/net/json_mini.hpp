// Leitor JSON mínimo para linhas JSON Lines de casos de teste.
//
// Escopo FECHADO de propósito: objetos (aninhados no máximo 2 níveis), strings com escapes
// básicos (\" \\ \/ \n \t \u não suportado — a DSL não emite unicode), booleanos, números
// inteiros e null. Arrays de strings ("roots_esperadas") são suportados como lista plana.
// Sem arrays de objetos: se um caso precisar disso, ele vira duas linhas. Isso mantém o
// formato legível à mão e auditável sem dependências externas.
#pragma once

#include "symmath/core/trap.hpp"

#include <map>
#include <string>
#include <vector>

namespace symmath::testing::net {

class JsonValue {
 public:
  enum class Kind { Null, Bool, Number, String, Object, Array };

  Kind kind = Kind::Null;
  bool boolean = false;
  long long integer = 0;
  std::string text;
  std::map<std::string, JsonValue> object;      // Kind::Object
  std::vector<JsonValue> array;                 // Kind::Array

  bool is_null() const { return kind == Kind::Null; }
  std::string get(const std::string& key) const {
    auto it = object.find(key);
    if (it == object.end()) return {};
    if (it->second.kind == Kind::String || it->second.kind == Kind::Number) return it->second.text;
    if (it->second.kind == Kind::Bool) return it->second.boolean ? "true" : "false";
    symmath::reject("json_get: '" + key + "' não é string/bool/número");
  }
  bool has(const std::string& key) const { return object.count(key) != 0; }
  bool flag(const std::string& key) const {   // bool ausente vira false
    auto it = object.find(key);
    return it != object.end() && it->second.kind == Kind::Bool && it->second.boolean;
  }
  std::vector<std::string> list(const std::string& key) const {
    std::vector<std::string> out;
    auto it = object.find(key);
    if (it == object.end()) return out;
    if (it->second.kind != Kind::Array) symmath::reject("json_list: '" + key + "' não é array");
    for (const JsonValue& item : it->second.array) {
      if (item.kind != Kind::String) symmath::reject("json_list: elemento não-string");
      out.push_back(item.text);
    }
    return out;
  }
};

class JsonLineParser {
 public:
  explicit JsonLineParser(const std::string& line) : text_(line), pos_(0) {}

  static JsonValue parse_line(const std::string& line) {
    JsonLineParser parser(line);
    JsonValue value = parser.parse_value();
    parser.skip_ws();
    if (parser.pos_ != parser.text_.size()) symmath::reject("json: texto extra após valor");
    return value;
  }

 private:
  std::string text_;
  std::size_t pos_;

  void skip_ws() {
    while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\t' ||
                                   text_[pos_] == '\r' || text_[pos_] == '\n')) ++pos_;
  }
  char current() {
    skip_ws();
    if (pos_ >= text_.size()) symmath::reject("json: entrada truncada");
    return text_[pos_];
  }
  void expect(char c) {
    if (current() != c) symmath::reject(std::string("json: esperado '") + c + "'");
    ++pos_;
  }

  JsonValue parse_value() {
    const char c = current();
    if (c == '{') return parse_object();
    if (c == '[') return parse_array();
    if (c == '"') { JsonValue v; v.kind = JsonValue::Kind::String; v.text = parse_string(); return v; }
    if (text_.compare(pos_, 4, "true") == 0) { pos_ += 4; JsonValue v; v.kind = JsonValue::Kind::Bool; v.boolean = true; return v; }
    if (text_.compare(pos_, 5, "false") == 0) { pos_ += 5; JsonValue v; v.kind = JsonValue::Kind::Bool; v.boolean = false; return v; }
    if (text_.compare(pos_, 4, "null") == 0) { pos_ += 4; return JsonValue{}; }
    return parse_number();
  }

  JsonValue parse_object() {
    expect('{');
    JsonValue result;
    result.kind = JsonValue::Kind::Object;
    if (current() == '}') { ++pos_; return result; }
    while (true) {
      std::string key = parse_string();
      expect(':');
      result.object[key] = parse_value();
      const char c = current();
      if (c == ',') { ++pos_; continue; }
      expect('}');
      break;
    }
    return result;
  }

  JsonValue parse_array() {
    expect('[');
    JsonValue result;
    result.kind = JsonValue::Kind::Array;
    if (current() == ']') { ++pos_; return result; }
    while (true) {
      result.array.push_back(parse_value());
      const char c = current();
      if (c == ',') { ++pos_; continue; }
      expect(']');
      break;
    }
    return result;
  }

  std::string parse_string() {
    expect('"');
    std::string out;
    while (true) {
      if (pos_ >= text_.size()) symmath::reject("json: string não fechada");
      const char c = text_[pos_++];
      if (c == '"') break;
      if (c == '\\') {
        if (pos_ >= text_.size()) symmath::reject("json: escape truncado");
        const char esc = text_[pos_++];
        switch (esc) {
          case '"': out += '"'; break;
          case '\\': out += '\\'; break;
          case '/': out += '/'; break;
          case 'n': out += '\n'; break;
          case 't': out += '\t'; break;
          default: symmath::reject(std::string("json: escape não suportado '\\") + esc + "'");
        }
      } else {
        out += c;
      }
    }
    return out;
  }

  JsonValue parse_number() {
    skip_ws();
    const std::size_t start = pos_;
    if (pos_ < text_.size() && (text_[pos_] == '-' || text_[pos_] == '+')) ++pos_;
    if (pos_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[pos_]))) {
      symmath::reject("json: valor não reconhecido");
    }
    while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) ++pos_;
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = text_.substr(start, pos_ - start);
    v.integer = std::atoll(v.text.c_str());
    return v;
  }
};

}  // namespace symmath::testing::net