#pragma once

#include "reflect.hpp"
#include <string>

namespace examples {

// Example struct to demonstrate reflection
struct Person {
    std::string name;
    int age;
    double height;
};

} // namespace examples

// Specialize reflection_traits for Person
template <>
struct cpp_reflect::reflection_traits<examples::Person> {
    using type = examples::Person;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    // Define field descriptors
    static constexpr auto field_name =
        cpp_reflect::field_descriptor{"name", &type::name};
    static constexpr auto field_age =
        cpp_reflect::field_descriptor{"age", &type::age};
    static constexpr auto field_height =
        cpp_reflect::field_descriptor{"height", &type::height};

    // Get nth field descriptor (compile-time)
    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_name;
        else if constexpr (N == 1) return field_age;
        else if constexpr (N == 2) return field_height;
    }
};

// Another example: Point3D
namespace examples {

struct Point3D {
    double x;
    double y;
    double z;
};

} // namespace examples

template <>
struct cpp_reflect::reflection_traits<examples::Point3D> {
    using type = examples::Point3D;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    static constexpr auto field_x =
        cpp_reflect::field_descriptor{"x", &type::x};
    static constexpr auto field_y =
        cpp_reflect::field_descriptor{"y", &type::y};
    static constexpr auto field_z =
        cpp_reflect::field_descriptor{"z", &type::z};

    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_x;
        else if constexpr (N == 1) return field_y;
        else if constexpr (N == 2) return field_z;
    }
};

// Example with nested reflected struct
namespace examples {

struct Address {
    std::string street;
    std::string city;
    int zip_code;
};

} // namespace examples

template <>
struct cpp_reflect::reflection_traits<examples::Address> {
    using type = examples::Address;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    static constexpr auto field_street =
        cpp_reflect::field_descriptor{"street", &type::street};
    static constexpr auto field_city =
        cpp_reflect::field_descriptor{"city", &type::city};
    static constexpr auto field_zip_code =
        cpp_reflect::field_descriptor{"zip_code", &type::zip_code};

    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_street;
        else if constexpr (N == 1) return field_city;
        else if constexpr (N == 2) return field_zip_code;
    }
};

// Example with nested struct (contains another reflected type)
namespace examples {

struct Employee {
    std::string name;
    int employee_id;
    Address address;  // Nested reflected struct
};

} // namespace examples

template <>
struct cpp_reflect::reflection_traits<examples::Employee> {
    using type = examples::Employee;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    static constexpr auto field_name =
        cpp_reflect::field_descriptor{"name", &type::name};
    static constexpr auto field_employee_id =
        cpp_reflect::field_descriptor{"employee_id", &type::employee_id};
    static constexpr auto field_address =
        cpp_reflect::field_descriptor{"address", &type::address};

    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_name;
        else if constexpr (N == 1) return field_employee_id;
        else if constexpr (N == 2) return field_address;
    }
};

// Example with arrays of primitives
namespace examples {

struct SensorData {
    std::array<double, 5> readings;  // std::array
    int raw_values[3];               // C-style array
    std::vector<float> samples;      // std::vector
};

} // namespace examples

template <>
struct cpp_reflect::reflection_traits<examples::SensorData> {
    using type = examples::SensorData;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    static constexpr auto field_readings =
        cpp_reflect::field_descriptor{"readings", &type::readings};
    static constexpr auto field_raw_values =
        cpp_reflect::field_descriptor{"raw_values", &type::raw_values};
    static constexpr auto field_samples =
        cpp_reflect::field_descriptor{"samples", &type::samples};

    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_readings;
        else if constexpr (N == 1) return field_raw_values;
        else if constexpr (N == 2) return field_samples;
    }
};

// Example with array of reflected objects
namespace examples {

struct Team {
    std::string team_name;
    std::array<Person, 3> members;  // Array of reflected structs
};

} // namespace examples

template <>
struct cpp_reflect::reflection_traits<examples::Team> {
    using type = examples::Team;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 2;

    static constexpr auto field_team_name =
        cpp_reflect::field_descriptor{"team_name", &type::team_name};
    static constexpr auto field_members =
        cpp_reflect::field_descriptor{"members", &type::members};

    template <size_t N>
    static constexpr auto get_field() {
        if constexpr (N == 0) return field_team_name;
        else if constexpr (N == 1) return field_members;
    }
};
