#pragma once

#include <string_view>
#include <type_traits>
#include <utility>
#include <cstddef>
#include <array>
#include <vector>

namespace cpp_reflect {

// Forward declarations
template <typename T>
struct reflection_traits;

// Array type detection traits
template <typename T>
struct array_traits {
    static constexpr bool is_array = false;
    static constexpr bool is_std_array = false;
    static constexpr bool is_c_array = false;
    static constexpr bool is_std_vector = false;
    static constexpr size_t static_size = 0;
    using element_type = void;
};

// Specialization for std::array
template <typename T, size_t N>
struct array_traits<std::array<T, N>> {
    static constexpr bool is_array = true;
    static constexpr bool is_std_array = true;
    static constexpr bool is_c_array = false;
    static constexpr bool is_std_vector = false;
    static constexpr size_t static_size = N;
    using element_type = T;
};

// Specialization for C-style arrays
template <typename T, size_t N>
struct array_traits<T[N]> {
    static constexpr bool is_array = true;
    static constexpr bool is_std_array = false;
    static constexpr bool is_c_array = true;
    static constexpr bool is_std_vector = false;
    static constexpr size_t static_size = N;
    using element_type = T;
};

// Specialization for std::vector
template <typename T>
struct array_traits<std::vector<T>> {
    static constexpr bool is_array = true;
    static constexpr bool is_std_array = false;
    static constexpr bool is_c_array = false;
    static constexpr bool is_std_vector = true;
    static constexpr size_t static_size = 0;  // dynamic size
    using element_type = T;
};

// Helper to check if a type is an array
template <typename T>
constexpr bool is_array_v = array_traits<T>::is_array;

// Type name extraction helper (compile-time)
template <typename T>
constexpr auto type_name() -> std::string_view {
#if defined(__clang__) || defined(__GNUC__)
    constexpr auto prefix = std::string_view{"[T = "};
    constexpr auto suffix = std::string_view{"]"};
    constexpr auto function = std::string_view{__PRETTY_FUNCTION__};
#elif defined(_MSC_VER)
    constexpr auto prefix = std::string_view{"type_name<"};
    constexpr auto suffix = std::string_view{">(void)"};
    constexpr auto function = std::string_view{__FUNCSIG__};
#endif

    auto start = function.find(prefix) + prefix.size();
    auto end = function.rfind(suffix);
    auto name = function.substr(start, end - start);
    return name;
}

// Field descriptor holding compile-time metadata about a field
template <typename ClassType, typename FieldType>
struct field_descriptor {
    using class_type = ClassType;
    using field_type = FieldType;
    using member_ptr_type = FieldType ClassType::*;

    std::string_view name;
    member_ptr_type member_ptr;

    constexpr field_descriptor(std::string_view field_name, member_ptr_type ptr)
        : name(field_name), member_ptr(ptr) {}

    // Get the type name at compile time
    static constexpr auto get_type_name() -> std::string_view {
        return type_name<FieldType>();
    }

    // Check if this field's type is reflected (nested struct)
    static constexpr bool is_reflected_type() {
        return reflection_traits<FieldType>::is_reflected;
    }

    // Check if this field is an array type
    static constexpr bool is_array_type() {
        return is_array_v<FieldType>;
    }

    // Get array traits for this field (only valid if is_array_type() is true)
    using array_info = array_traits<FieldType>;

    // For array fields: get the element type
    using element_type = typename array_info::element_type;

    // For array fields: check if element type is reflected
    static constexpr bool is_array_of_reflected() {
        if constexpr (is_array_v<FieldType>) {
            using elem_t = typename array_traits<FieldType>::element_type;
            return reflection_traits<elem_t>::is_reflected;
        }
        return false;
    }

    // Read field value from an instance
    constexpr auto read(const ClassType& obj) const -> const FieldType& {
        return obj.*member_ptr;
    }

    // Write field value to an instance
    constexpr void write(ClassType& obj, const FieldType& value) const {
        obj.*member_ptr = value;
    }

    // Get reference to field (for read/write)
    constexpr auto get_ref(ClassType& obj) const -> FieldType& {
        return obj.*member_ptr;
    }

    constexpr auto get_ref(const ClassType& obj) const -> const FieldType& {
        return obj.*member_ptr;
    }

    // For nested reflected types: get number of fields in the nested type
    // Use reflect_get_num_fields<FieldType>() instead for uniform API
    static constexpr size_t get_nested_num_fields() {
        if constexpr (reflection_traits<FieldType>::is_reflected) {
            return reflection_traits<FieldType>::num_fields;
        }
        return 0;
    }

    // For array fields: get the array size (compile-time for static arrays)
    static constexpr size_t get_array_size() {
        if constexpr (is_array_v<FieldType>) {
            return array_info::static_size;
        }
        return 0;
    }

    // For array fields: get array size at runtime (for dynamic arrays like std::vector)
    constexpr size_t get_array_size(const ClassType& obj) const {
        if constexpr (array_info::is_std_vector) {
            return (obj.*member_ptr).size();
        } else if constexpr (is_array_v<FieldType>) {
            return array_info::static_size;
        }
        return 0;
    }

    // For array fields: get element at index
    template <typename T = FieldType>
    constexpr auto get_array_element(ClassType& obj, size_t index) const
        -> std::enable_if_t<is_array_v<T>, typename array_traits<T>::element_type&> {
        return (obj.*member_ptr)[index];
    }

    template <typename T = FieldType>
    constexpr auto get_array_element(const ClassType& obj, size_t index) const
        -> std::enable_if_t<is_array_v<T>, const typename array_traits<T>::element_type&> {
        return (obj.*member_ptr)[index];
    }
};

// Primary template for reflection traits (must be specialized for each reflected type)
template <typename T>
struct reflection_traits {
    static constexpr bool is_reflected = false;
    static constexpr size_t num_fields = 0;
};

// Helper to get number of fields for a reflected type
template <typename T>
constexpr size_t reflect_get_num_fields() {
    static_assert(reflection_traits<T>::is_reflected,
                  "Type is not reflected. Specialize reflection_traits<T> for your type.");
    return reflection_traits<T>::num_fields;
}

// Helper to get the nth field descriptor for a reflected type (compile-time index)
template <typename T, size_t N>
constexpr auto reflect_get_nth_field() {
    static_assert(reflection_traits<T>::is_reflected,
                  "Type is not reflected. Specialize reflection_traits<T> for your type.");
    static_assert(N < reflection_traits<T>::num_fields, "Field index out of bounds");
    return reflection_traits<T>::template get_field<N>();
}

// Helper to check if a type is reflected
template <typename T>
constexpr bool is_reflected_v = reflection_traits<T>::is_reflected;

// Macro to help define reflection for a type
#define REFLECT_BEGIN(TypeName) \
    template <> \
    struct cpp_reflect::reflection_traits<TypeName> { \
        using type = TypeName; \
        static constexpr bool is_reflected = true; \

#define REFLECT_FIELD(FieldName) \
        static constexpr auto field_##FieldName = \
            cpp_reflect::field_descriptor{#FieldName, &type::FieldName};

#define REFLECT_END(TypeName, ...) \
        static constexpr size_t num_fields = []() constexpr { \
            size_t count = 0; \
            FOR_EACH_COUNT(count, __VA_ARGS__) \
            return count; \
        }(); \
        \
        static constexpr auto get_field(size_t n) { \
            constexpr auto fields = std::make_tuple(__VA_ARGS__); \
            if (n >= num_fields) { \
                throw "Field index out of bounds"; \
            } \
            return get_field_impl(n, fields, std::make_index_sequence<num_fields>{}); \
        } \
        \
    private: \
        template <size_t... Is> \
        static constexpr auto get_field_impl(size_t n, auto fields, std::index_sequence<Is...>) { \
            decltype(std::get<0>(fields))* result = nullptr; \
            ((n == Is ? (result = &std::get<Is>(fields), true) : false) || ...); \
            return *result; \
        } \
    };

// Helper macro to count fields
#define FOR_EACH_COUNT(counter, ...) \
    [&counter](auto&&... args) { counter = sizeof...(args); }(__VA_ARGS__);

} // namespace cpp_reflect
