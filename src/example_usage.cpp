#include <iostream>
#include "reflect.hpp"
#include "example_types.hpp"

using namespace cpp_reflect;
using namespace examples;

int main() {
    std::cout << "=== C++ Compile-Time Reflection Demo ===" << std::endl << std::endl;

    // Example 1: Basic reflection
    std::cout << "1. Basic Reflection:" << std::endl;
    Person person{"Alice", 30, 165.5};

    constexpr auto name_field = reflect_get_nth_field<Person, 0>();
    constexpr auto age_field = reflect_get_nth_field<Person, 1>();

    std::cout << "   Field name: " << name_field.name << std::endl;
    std::cout << "   Value: " << name_field.read(person) << std::endl;
    std::cout << "   Age: " << age_field.read(person) << std::endl << std::endl;

    // Example 2: Nested structs (uniform API)
    std::cout << "2. Nested Struct Reflection (Uniform API):" << std::endl;
    Employee emp{"John Doe", 12345, {"123 Main St", "Boston", 02101}};

    // Navigate to nested struct
    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();
    std::cout << "   Address field is reflected: "
              << (address_field.is_reflected_type() ? "yes" : "no") << std::endl;

    // Get reference to nested struct
    auto& address = address_field.get_ref(emp);

    // Use SAME API on nested type!
    constexpr auto city_field = reflect_get_nth_field<Address, 1>();
    std::cout << "   City: " << city_field.read(address) << std::endl;

    // Modify nested field
    city_field.write(address, "New York");
    std::cout << "   Updated city: " << emp.address.city << std::endl << std::endl;

    // Example 3: Arrays
    std::cout << "3. Array Reflection:" << std::endl;
    SensorData data{{1.1, 2.2, 3.3, 4.4, 5.5}, {10, 20, 30}, {1.0f, 2.0f}};

    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    std::cout << "   Readings is array: "
              << (readings_field.is_array_type() ? "yes" : "no") << std::endl;
    std::cout << "   Array size: " << readings_field.get_array_size() << std::endl;

    std::cout << "   First 3 readings: ";
    for (size_t i = 0; i < 3; ++i) {
        std::cout << readings_field.get_array_element(data, i) << " ";
    }
    std::cout << std::endl << std::endl;

    // Example 4: Arrays of reflected objects
    std::cout << "4. Arrays of Reflected Objects:" << std::endl;
    Team team{
        "Engineering",
        {
            Person{"Alice", 30, 165.0},
            Person{"Bob", 35, 180.0},
            Person{"Charlie", 28, 175.0}
        }
    };

    constexpr auto members_field = reflect_get_nth_field<Team, 1>();
    std::cout << "   Members is array of reflected objects: "
              << (members_field.is_array_of_reflected() ? "yes" : "no") << std::endl;

    // Get first team member
    auto& member = members_field.get_array_element(team, 0);

    // Use SAME API on array element!
    constexpr auto member_name_field = reflect_get_nth_field<Person, 0>();
    std::cout << "   First member: " << member_name_field.read(member) << std::endl;

    // Modify through reflection
    member_name_field.write(member, "Alicia");
    std::cout << "   Updated name: " << team.members[0].name << std::endl << std::endl;

    // Example 5: Multi-level nesting
    std::cout << "5. Multi-Level Nesting (Department -> Employee -> Address):" << std::endl;
    std::cout << "   Pattern for ANY nesting depth:" << std::endl;
    std::cout << "   1. reflect_get_nth_field<Type, N>() -> get field descriptor" << std::endl;
    std::cout << "   2. field.get_ref(parent) -> get reference to nested object" << std::endl;
    std::cout << "   3. Repeat with same API for deeper levels" << std::endl;
    std::cout << "   This uniform interface allows arbitrary nesting!" << std::endl;

    return 0;
}
