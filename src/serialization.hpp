#pragma once

#include "reflect.hpp"
#include <string>
#include <sstream>
#include <type_traits>
#include <charconv>

namespace cpp_reflect {
namespace serialization {

// ===== JSON Serialization =====

namespace detail {
    // Helper to escape JSON strings
    inline std::string escape_json_string(const std::string& str) {
        std::string result;
        result.reserve(str.size() + 10);
        for (char c : str) {
            switch (c) {
                case '"': result += "\\\""; break;
                case '\\': result += "\\\\"; break;
                case '\b': result += "\\b"; break;
                case '\f': result += "\\f"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                case '\t': result += "\\t"; break;
                default: result += c;
            }
        }
        return result;
    }

    // Helper to unescape JSON strings
    inline std::string unescape_json_string(const std::string& str) {
        std::string result;
        result.reserve(str.size());
        for (size_t i = 0; i < str.size(); ++i) {
            if (str[i] == '\\' && i + 1 < str.size()) {
                switch (str[i + 1]) {
                    case '"': result += '"'; ++i; break;
                    case '\\': result += '\\'; ++i; break;
                    case 'b': result += '\b'; ++i; break;
                    case 'f': result += '\f'; ++i; break;
                    case 'n': result += '\n'; ++i; break;
                    case 'r': result += '\r'; ++i; break;
                    case 't': result += '\t'; ++i; break;
                    default: result += str[i];
                }
            } else {
                result += str[i];
            }
        }
        return result;
    }

    // Forward declaration
    template <typename T>
    std::string to_json_impl(const T& obj, int indent_level);

    // Serialize primitive types to JSON
    template <typename T>
    std::string primitive_to_json(const T& value) {
        if constexpr (std::is_same_v<T, std::string>) {
            return "\"" + escape_json_string(value) + "\"";
        } else if constexpr (std::is_same_v<T, bool>) {
            return value ? "true" : "false";
        } else if constexpr (std::is_integral_v<T> || std::is_floating_point_v<T>) {
            return std::to_string(value);
        } else {
            static_assert(!sizeof(T), "Unsupported primitive type");
        }
    }

    // Serialize field recursively
    template <typename ClassType, typename FieldType>
    std::string field_to_json(const field_descriptor<ClassType, FieldType>& field,
                              const ClassType& obj, int indent_level) {
        const auto& value = field.read(obj);
        std::string indent(indent_level * 2, ' ');
        std::string result = indent + "\"" + std::string(field.name) + "\": ";

        if constexpr (is_array_v<FieldType>) {
            // Handle arrays
            result += "[\n";
            size_t size = field.get_array_size(obj);
            for (size_t i = 0; i < size; ++i) {
                const auto& elem = field.get_array_element(obj, i);
                std::string elem_indent(indent_level * 2 + 2, ' ');

                if constexpr (reflection_traits<typename array_traits<FieldType>::element_type>::is_reflected) {
                    result += elem_indent + "{\n";
                    result += to_json_impl(elem, indent_level + 2);
                    result += elem_indent + "}";
                } else {
                    result += elem_indent + primitive_to_json(elem);
                }

                if (i < size - 1) result += ",";
                result += "\n";
            }
            result += indent + "]";
        } else if constexpr (reflection_traits<FieldType>::is_reflected) {
            // Handle nested reflected types
            result += "{\n";
            result += to_json_impl(value, indent_level + 1);
            result += indent + "}";
        } else {
            // Handle primitives
            result += primitive_to_json(value);
        }

        return result;
    }

    // Serialize reflected object to JSON (implementation)
    template <typename T>
    std::string to_json_impl(const T& obj, int indent_level) {
        static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");

        std::string result;
        constexpr size_t num_fields = reflect_get_num_fields<T>();

        // Use compile-time iteration over fields
        [&]<size_t... Is>(std::index_sequence<Is...>) {
            ((result += field_to_json(reflect_get_nth_field<T, Is>(), obj, indent_level) +
                       (Is < num_fields - 1 ? ",\n" : "\n")), ...);
        }(std::make_index_sequence<num_fields>{});

        return result;
    }
}

// Public API: Serialize to JSON
template <typename T>
std::string to_json(const T& obj) {
    static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");
    return "{\n" + detail::to_json_impl(obj, 1) + "}";
}

// ===== JSON Deserialization =====

namespace detail {
    // Simple JSON parser helpers
    inline void skip_whitespace(const std::string& json, size_t& pos) {
        while (pos < json.size() && std::isspace(json[pos])) ++pos;
    }

    inline void expect_char(const std::string& json, size_t& pos, char expected) {
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos] != expected) {
            throw std::runtime_error("Expected '" + std::string(1, expected) + "'");
        }
        ++pos;
    }

    inline std::string parse_string(const std::string& json, size_t& pos) {
        expect_char(json, pos, '"');
        size_t start = pos;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') ++pos;
            ++pos;
        }
        std::string result = json.substr(start, pos - start);
        expect_char(json, pos, '"');
        return unescape_json_string(result);
    }

    inline std::string parse_number(const std::string& json, size_t& pos) {
        skip_whitespace(json, pos);
        size_t start = pos;
        if (json[pos] == '-') ++pos;
        while (pos < json.size() && (std::isdigit(json[pos]) || json[pos] == '.' ||
               json[pos] == 'e' || json[pos] == 'E' || json[pos] == '+' || json[pos] == '-')) {
            ++pos;
        }
        return json.substr(start, pos - start);
    }

    template <typename T>
    void from_json_impl(T& obj, const std::string& json, size_t& pos);

    template <typename T>
    void parse_primitive(T& value, const std::string& json, size_t& pos) {
        skip_whitespace(json, pos);

        if constexpr (std::is_same_v<T, std::string>) {
            value = parse_string(json, pos);
        } else if constexpr (std::is_same_v<T, bool>) {
            if (json.substr(pos, 4) == "true") {
                value = true;
                pos += 4;
            } else if (json.substr(pos, 5) == "false") {
                value = false;
                pos += 5;
            }
        } else if constexpr (std::is_integral_v<T>) {
            std::string num_str = parse_number(json, pos);
            value = static_cast<T>(std::stoll(num_str));
        } else if constexpr (std::is_floating_point_v<T>) {
            std::string num_str = parse_number(json, pos);
            value = static_cast<T>(std::stod(num_str));
        }
    }

    template <typename T>
    void parse_field(T& obj, const std::string& field_name, const std::string& json, size_t& pos) {
        constexpr size_t num_fields = reflect_get_num_fields<T>();

        [&]<size_t... Is>(std::index_sequence<Is...>) {
            ([&] {
                constexpr auto field = reflect_get_nth_field<T, Is>();
                if (field_name == field.name) {
                    using FieldType = typename decltype(field)::field_type;
                    auto& field_ref = field.get_ref(obj);

                    skip_whitespace(json, pos);

                    if constexpr (is_array_v<FieldType>) {
                        // Parse array
                        expect_char(json, pos, '[');
                        skip_whitespace(json, pos);

                        size_t index = 0;
                        while (json[pos] != ']') {
                            using ElemType = typename array_traits<FieldType>::element_type;

                            // For std::vector, we need to add elements dynamically
                            if constexpr (array_traits<FieldType>::is_std_vector) {
                                ElemType elem{};
                                if constexpr (reflection_traits<ElemType>::is_reflected) {
                                    from_json_impl(elem, json, pos);
                                } else {
                                    parse_primitive(elem, json, pos);
                                }
                                field_ref.push_back(elem);
                            } else {
                                // For fixed-size arrays, access by index
                                if constexpr (reflection_traits<ElemType>::is_reflected) {
                                    auto& elem = field.get_array_element(obj, index);
                                    from_json_impl(elem, json, pos);
                                } else {
                                    auto& elem = field.get_array_element(obj, index);
                                    parse_primitive(elem, json, pos);
                                }
                            }

                            skip_whitespace(json, pos);
                            if (json[pos] == ',') {
                                ++pos;
                                skip_whitespace(json, pos);
                            }
                            ++index;
                        }
                        expect_char(json, pos, ']');
                    } else if constexpr (reflection_traits<FieldType>::is_reflected) {
                        // Parse nested object
                        from_json_impl(field_ref, json, pos);
                    } else {
                        // Parse primitive
                        parse_primitive(field_ref, json, pos);
                    }
                    return true;
                }
                return false;
            }() || ...);
        }(std::make_index_sequence<num_fields>{});
    }

    template <typename T>
    void from_json_impl(T& obj, const std::string& json, size_t& pos) {
        expect_char(json, pos, '{');
        skip_whitespace(json, pos);

        while (json[pos] != '}') {
            std::string field_name = parse_string(json, pos);
            expect_char(json, pos, ':');
            parse_field(obj, field_name, json, pos);

            skip_whitespace(json, pos);
            if (json[pos] == ',') {
                ++pos;
                skip_whitespace(json, pos);
            }
        }

        expect_char(json, pos, '}');
    }
}

// Public API: Deserialize from JSON
template <typename T>
T from_json(const std::string& json) {
    static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");
    T obj{};
    size_t pos = 0;
    detail::from_json_impl(obj, json, pos);
    return obj;
}

// ===== XML Serialization =====

namespace detail {
    // Helper to escape XML strings
    inline std::string escape_xml_string(const std::string& str) {
        std::string result;
        result.reserve(str.size() + 10);
        for (char c : str) {
            switch (c) {
                case '&': result += "&amp;"; break;
                case '<': result += "&lt;"; break;
                case '>': result += "&gt;"; break;
                case '"': result += "&quot;"; break;
                case '\'': result += "&apos;"; break;
                default: result += c;
            }
        }
        return result;
    }

    // Helper to unescape XML strings
    inline std::string unescape_xml_string(const std::string& str) {
        std::string result;
        for (size_t i = 0; i < str.size(); ++i) {
            if (str[i] == '&') {
                if (str.substr(i, 5) == "&amp;") { result += '&'; i += 4; }
                else if (str.substr(i, 4) == "&lt;") { result += '<'; i += 3; }
                else if (str.substr(i, 4) == "&gt;") { result += '>'; i += 3; }
                else if (str.substr(i, 6) == "&quot;") { result += '"'; i += 5; }
                else if (str.substr(i, 6) == "&apos;") { result += '\''; i += 5; }
                else result += str[i];
            } else {
                result += str[i];
            }
        }
        return result;
    }

    template <typename T>
    std::string to_xml_impl(const T& obj, const std::string& tag_name, int indent_level);

    template <typename T>
    std::string primitive_to_xml(const T& value) {
        if constexpr (std::is_same_v<T, std::string>) {
            return escape_xml_string(value);
        } else if constexpr (std::is_same_v<T, bool>) {
            return value ? "true" : "false";
        } else if constexpr (std::is_integral_v<T> || std::is_floating_point_v<T>) {
            return std::to_string(value);
        }
    }

    template <typename ClassType, typename FieldType>
    std::string field_to_xml(const field_descriptor<ClassType, FieldType>& field,
                             const ClassType& obj, int indent_level) {
        const auto& value = field.read(obj);
        std::string indent(indent_level * 2, ' ');
        std::string tag(field.name);
        std::string result;

        if constexpr (is_array_v<FieldType>) {
            result += indent + "<" + tag + ">\n";
            size_t size = field.get_array_size(obj);
            for (size_t i = 0; i < size; ++i) {
                const auto& elem = field.get_array_element(obj, i);

                if constexpr (reflection_traits<typename array_traits<FieldType>::element_type>::is_reflected) {
                    result += to_xml_impl(elem, "item", indent_level + 1);
                } else {
                    std::string elem_indent(indent_level * 2 + 2, ' ');
                    result += elem_indent + "<item>" + primitive_to_xml(elem) + "</item>\n";
                }
            }
            result += indent + "</" + tag + ">\n";
        } else if constexpr (reflection_traits<FieldType>::is_reflected) {
            result += to_xml_impl(value, std::string(field.name), indent_level);
        } else {
            result += indent + "<" + tag + ">" + primitive_to_xml(value) + "</" + tag + ">\n";
        }

        return result;
    }

    template <typename T>
    std::string to_xml_impl(const T& obj, const std::string& tag_name, int indent_level) {
        static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");

        std::string indent(indent_level * 2, ' ');
        std::string result = indent + "<" + tag_name + ">\n";
        constexpr size_t num_fields = reflect_get_num_fields<T>();

        [&]<size_t... Is>(std::index_sequence<Is...>) {
            ((result += field_to_xml(reflect_get_nth_field<T, Is>(), obj, indent_level + 1)), ...);
        }(std::make_index_sequence<num_fields>{});

        result += indent + "</" + tag_name + ">\n";
        return result;
    }
}

// Public API: Serialize to XML
template <typename T>
std::string to_xml(const T& obj, const std::string& root_tag = "root") {
    static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" +
           detail::to_xml_impl(obj, root_tag, 0);
}

// ===== XML Deserialization =====

namespace detail {
    inline void skip_xml_whitespace(const std::string& xml, size_t& pos) {
        while (pos < xml.size() && std::isspace(xml[pos])) ++pos;
    }

    inline std::string parse_xml_tag_name(const std::string& xml, size_t& pos) {
        skip_xml_whitespace(xml, pos);
        if (xml[pos] != '<') throw std::runtime_error("Expected '<'");
        ++pos;

        size_t start = pos;
        while (pos < xml.size() && xml[pos] != '>' && !std::isspace(xml[pos])) ++pos;
        std::string tag = xml.substr(start, pos - start);

        while (xml[pos] != '>') ++pos;
        ++pos;

        return tag;
    }

    inline std::string parse_xml_content(const std::string& xml, size_t& pos) {
        skip_xml_whitespace(xml, pos);
        size_t start = pos;
        while (pos < xml.size() && xml[pos] != '<') ++pos;
        std::string content = xml.substr(start, pos - start);

        // Trim trailing whitespace
        size_t end = content.find_last_not_of(" \t\n\r");
        if (end != std::string::npos) content = content.substr(0, end + 1);

        return unescape_xml_string(content);
    }

    inline void skip_closing_tag(const std::string& xml, size_t& pos, const std::string& expected_tag) {
        skip_xml_whitespace(xml, pos);
        if (xml.substr(pos, 2 + expected_tag.size() + 1) != "</" + expected_tag + ">") {
            throw std::runtime_error("Expected closing tag </" + expected_tag + ">");
        }
        pos += 2 + expected_tag.size() + 1;
    }

    template <typename T>
    void from_xml_impl(T& obj, const std::string& xml, size_t& pos);

    template <typename T>
    void parse_xml_primitive(T& value, const std::string& content) {
        if constexpr (std::is_same_v<T, std::string>) {
            value = content;
        } else if constexpr (std::is_same_v<T, bool>) {
            value = (content == "true" || content == "1");
        } else if constexpr (std::is_integral_v<T>) {
            value = static_cast<T>(std::stoll(content));
        } else if constexpr (std::is_floating_point_v<T>) {
            value = static_cast<T>(std::stod(content));
        }
    }

    template <typename T>
    void parse_xml_field(T& obj, const std::string& field_name, const std::string& xml, size_t& pos) {
        constexpr size_t num_fields = reflect_get_num_fields<T>();

        [&]<size_t... Is>(std::index_sequence<Is...>) {
            ([&] {
                constexpr auto field = reflect_get_nth_field<T, Is>();
                if (field_name == field.name) {
                    using FieldType = typename decltype(field)::field_type;
                    auto& field_ref = field.get_ref(obj);

                    if constexpr (is_array_v<FieldType>) {
                        size_t index = 0;
                        skip_xml_whitespace(xml, pos);

                        while (xml[pos] == '<' && xml[pos + 1] != '/') {
                            std::string item_tag = parse_xml_tag_name(xml, pos);

                            using ElemType = typename array_traits<FieldType>::element_type;

                            // For std::vector, we need to add elements dynamically
                            if constexpr (array_traits<FieldType>::is_std_vector) {
                                ElemType elem{};
                                if constexpr (reflection_traits<ElemType>::is_reflected) {
                                    from_xml_impl(elem, xml, pos);
                                } else {
                                    std::string content = parse_xml_content(xml, pos);
                                    parse_xml_primitive(elem, content);
                                }
                                field_ref.push_back(elem);
                            } else {
                                // For fixed-size arrays, access by index
                                if constexpr (reflection_traits<ElemType>::is_reflected) {
                                    auto& elem = field.get_array_element(obj, index);
                                    from_xml_impl(elem, xml, pos);
                                } else {
                                    std::string content = parse_xml_content(xml, pos);
                                    auto& elem = field.get_array_element(obj, index);
                                    parse_xml_primitive(elem, content);
                                }
                            }

                            skip_closing_tag(xml, pos, item_tag);
                            skip_xml_whitespace(xml, pos);
                            ++index;
                        }
                    } else if constexpr (reflection_traits<FieldType>::is_reflected) {
                        from_xml_impl(field_ref, xml, pos);
                    } else {
                        std::string content = parse_xml_content(xml, pos);
                        parse_xml_primitive(field_ref, content);
                    }
                    return true;
                }
                return false;
            }() || ...);
        }(std::make_index_sequence<num_fields>{});
    }

    template <typename T>
    void from_xml_impl(T& obj, const std::string& xml, size_t& pos) {
        skip_xml_whitespace(xml, pos);

        while (xml[pos] == '<' && xml[pos + 1] != '/') {
            std::string tag_name = parse_xml_tag_name(xml, pos);
            parse_xml_field(obj, tag_name, xml, pos);
            skip_closing_tag(xml, pos, tag_name);
            skip_xml_whitespace(xml, pos);
        }
    }
}

// Public API: Deserialize from XML
template <typename T>
T from_xml(const std::string& xml, const std::string& root_tag = "root") {
    static_assert(reflection_traits<T>::is_reflected, "Type must be reflected");
    T obj{};
    size_t pos = 0;

    // Skip XML declaration if present
    if (xml.substr(0, 5) == "<?xml") {
        pos = xml.find("?>", pos);
        if (pos != std::string::npos) pos += 2;
        else pos = 0;
    }

    // Parse root tag
    detail::skip_xml_whitespace(xml, pos);
    std::string tag = detail::parse_xml_tag_name(xml, pos);

    detail::from_xml_impl(obj, xml, pos);
    detail::skip_closing_tag(xml, pos, tag);

    return obj;
}

} // namespace serialization
} // namespace cpp_reflect
