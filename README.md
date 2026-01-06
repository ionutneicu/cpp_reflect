# C++ Compile-Time Reflection Framework

A modern C++20 header-only reflection framework that provides compile-time introspection for struct-like objects.

## Features

- **Compile-time reflection**: All reflection operations use `constexpr` for zero runtime overhead
- **Field descriptors**: Access field names, types, and values through a clean API
- **Read/Write access**: Get and set field values using compile-time generated functors
- **Nested struct support**: Reflect on structs containing other reflected types
- **Array support**: Full support for std::array, C-style arrays, and std::vector
- **Arrays of reflected objects**: Reflect on collections of reflected types
- **JSON serialization**: Automatic JSON serialization/deserialization using reflection
- **XML serialization**: Automatic XML serialization/deserialization using reflection
- **Type-safe**: Full type information preserved at compile time
- **Header-only**: Easy integration into your project

## Building

```bash
# Configure
cmake -B build -S .

# Build
cmake --build build

# Run tests
cd build && ctest --output-on-failure

# Run example demo
./build/src/example_usage
```

## Usage

### Defining a Reflected Type

```cpp
#include "reflect.hpp"

// Define your struct
struct Person {
    std::string name;
    int age;
    double height;
};

// Specialize reflection_traits
template <>
struct cpp_reflect::reflection_traits<Person> {
    using type = Person;
    static constexpr bool is_reflected = true;
    static constexpr size_t num_fields = 3;

    static constexpr auto field_name =
        cpp_reflect::field_descriptor{"name", &type::name};
    static constexpr auto field_age =
        cpp_reflect::field_descriptor{"age", &type::age};
    static constexpr auto field_height =
        cpp_reflect::field_descriptor{"height", &type::height};

    static constexpr auto get_field(size_t n) {
        if (n == 0) return field_name;
        if (n == 1) return field_age;
        if (n == 2) return field_height;
        throw "Field index out of bounds";
    }
};
```

### Using Reflection

```cpp
#include "reflect.hpp"

// Get number of fields (compile-time)
constexpr size_t num_fields = cpp_reflect::reflect_get_num_fields<Person>();

// Access field descriptors (compile-time index)
Person person{"Alice", 30, 165.5};

// Get nth field using template parameter
constexpr auto name_field = cpp_reflect::reflect_get_nth_field<Person, 0>();

// Get field name
std::cout << name_field.name << std::endl;  // "name"

// Get field type name
std::cout << name_field.get_type_name() << std::endl;

// Read field value
std::cout << name_field.read(person) << std::endl;  // "Alice"

// Write field value
name_field.write(person, "Bob");

// Get reference to field
auto& age_ref = cpp_reflect::reflect_get_nth_field<Person, 1>().get_ref(person);
age_ref = 31;
```

### Working with Nested Structs (Uniform API for Arbitrary Nesting)

```cpp
// Struct with nested reflected type
struct Employee {
    std::string name;
    int employee_id;
    Address address;  // Address is also reflected
};

Employee emp{"John", 12345, {"123 Main St", "Boston", 02101}};

// Step 1: Get field descriptor for nested struct
constexpr auto address_field = cpp_reflect::reflect_get_nth_field<Employee, 2>();

// Check if field is a reflected type
static_assert(address_field.is_reflected_type());

// Step 2: Get reference to the nested struct
auto& address = address_field.get_ref(emp);

// Step 3: Use the SAME API on the nested type (uniform interface!)
constexpr auto street_field = cpp_reflect::reflect_get_nth_field<Address, 0>();
constexpr auto city_field = cpp_reflect::reflect_get_nth_field<Address, 1>();

// Modify nested struct fields
street_field.write(address, "456 Oak Ave");
city_field.write(address, "New York");

// This pattern works for ANY nesting depth:
// 1. reflect_get_nth_field<Type, N>() to get field descriptor
// 2. field.get_ref(parent) to get reference to nested object
// 3. Repeat with same API for deeper nesting
```

### Working with Arrays

```cpp
struct SensorData {
    std::array<double, 5> readings;  // Fixed-size array
    int raw_values[3];               // C-style array
    std::vector<float> samples;      // Dynamic array
};

SensorData data{{1.1, 2.2, 3.3, 4.4, 5.5}, {10, 20, 30}, {1.0f, 2.0f}};

// Access array field
constexpr auto readings_field = cpp_reflect::reflect_get_nth_field<SensorData, 0>();

// Check if field is an array
static_assert(readings_field.is_array_type());

// Get array size (compile-time for static arrays)
constexpr size_t array_size = readings_field.get_array_size();  // 5

// Access array elements
double first = readings_field.get_array_element(data, 0);  // 1.1

// Modify array elements
readings_field.get_array_element(data, 2) = 9.9;

// Iterate over array
for (size_t i = 0; i < array_size; ++i) {
    std::cout << readings_field.get_array_element(data, i) << " ";
}
```

### Arrays of Reflected Objects

```cpp
struct Team {
    std::string team_name;
    std::array<Person, 3> members;  // Array of reflected objects
};

Team team{"Engineering", {{"Alice", 30, 165}, {"Bob", 35, 180}, {"Charlie", 28, 175}}};

// Access array of reflected objects
constexpr auto members_field = cpp_reflect::reflect_get_nth_field<Team, 1>();

// Check if array contains reflected objects
static_assert(members_field.is_array_of_reflected());

// Get individual members
auto& member = members_field.get_array_element(team, 1);

// Use reflection on array element
constexpr auto person_name = cpp_reflect::reflect_get_nth_field<Person, 0>();
std::cout << person_name.read(member) << std::endl;  // "Bob"

// Modify through reflection
person_name.write(member, "Robert");
```

### Complete Example: Combining Nested Structs and Arrays

```cpp
// Complex nested structure with arrays
struct Department {
    std::string dept_name;
    std::array<Employee, 5> employees;  // Array of nested structs
};

Department dept{"Engineering", { /* ... employee data ... */ }};

// Navigate: Department -> employees array
constexpr auto emp_array_field = cpp_reflect::reflect_get_nth_field<Department, 1>();
static_assert(emp_array_field.is_array_type());
static_assert(emp_array_field.is_array_of_reflected());

// Get first employee from array
auto& first_employee = emp_array_field.get_array_element(dept, 0);

// Navigate: Employee -> address (uniform API!)
constexpr auto addr_field = cpp_reflect::reflect_get_nth_field<Employee, 2>();
auto& address = addr_field.get_ref(first_employee);

// Navigate: Address -> city (uniform API!)
constexpr auto city_field = cpp_reflect::reflect_get_nth_field<Address, 1>();
city_field.write(address, "San Francisco");

// The same pattern works for ANY complexity level:
// Department -> employees[0] -> address -> city
// All using the same uniform reflect_get_nth_field API!
```

### Automatic JSON/XML Serialization

The framework includes automatic serialization/deserialization for JSON and XML formats:

```cpp
#include "serialization.hpp"

using namespace cpp_reflect::serialization;

// Create an object with nested structs and arrays
Employee emp{"John Doe", 12345, {"123 Main St", "Boston", 02101}};

// ===== JSON Serialization =====

// Serialize to JSON
std::string json = to_json(emp);
// Output:
// {
//   "name": "John Doe",
//   "employee_id": 12345,
//   "address": {
//     "street": "123 Main St",
//     "city": "Boston",
//     "zip_code": 2101
//   }
// }

// Deserialize from JSON
Employee emp_from_json = from_json<Employee>(json);

// ===== XML Serialization =====

// Serialize to XML
std::string xml = to_xml(emp, "Employee");
// Output:
// <?xml version="1.0" encoding="UTF-8"?>
// <Employee>
//   <name>John Doe</name>
//   <employee_id>12345</employee_id>
//   <address>
//     <street>123 Main St</street>
//     <city>Boston</city>
//     <zip_code>2101</zip_code>
//   </address>
// </Employee>

// Deserialize from XML
Employee emp_from_xml = from_xml<Employee>(xml, "Employee");

// Serialization handles:
// - Primitives (int, double, float, string, bool)
// - Nested reflected structs
// - std::array, C-style arrays, std::vector
// - Arrays of reflected objects
// - Any combination of the above!
```

## API Reference

### Core Functions

- `reflect_get_num_fields<T>()` - Returns the number of fields in type T (constexpr)
- `reflect_get_nth_field<T, N>()` - Returns the field descriptor for the Nth field (compile-time index, constexpr)
- `is_reflected_v<T>` - Check if type T has reflection support (constexpr)

### Field Descriptor Methods

#### Basic Access
- `name` - Field name as `std::string_view`
- `get_type_name()` - Returns type name as `std::string_view` (static constexpr)
- `read(obj)` - Read field value from object
- `write(obj, value)` - Write field value to object
- `get_ref(obj)` - Get reference to field in object
- `member_ptr` - Direct access to member pointer

#### Nested Struct Support
- `is_reflected_type()` - Check if field is a reflected type (static constexpr)
- `get_nested_num_fields()` - Get number of fields in nested type (static constexpr)

**Note**: Use the same `reflect_get_nth_field<NestedType, N>()` API for nested types to enable arbitrary nesting depth with a uniform interface. See "Working with Nested Structs" example above.

#### Array Support
- `is_array_type()` - Check if field is an array (static constexpr)
- `is_array_of_reflected()` - Check if array contains reflected objects (static constexpr)
- `get_array_size()` - Get array size (compile-time for static arrays, static constexpr)
- `get_array_size(obj)` - Get array size at runtime (for dynamic arrays like std::vector)
- `get_array_element(obj, index)` - Get reference to array element at index

#### Type Traits
- `array_info` - Array traits (type alias to `array_traits<FieldType>`)
- `element_type` - Element type for array fields (type alias)

### Serialization Functions (in `cpp_reflect::serialization` namespace)

#### JSON
- `to_json<T>(const T& obj)` - Serialize reflected object to JSON string
- `from_json<T>(const std::string& json)` - Deserialize JSON string to object

#### XML
- `to_xml<T>(const T& obj, const std::string& root_tag = "root")` - Serialize to XML
- `from_xml<T>(const std::string& xml, const std::string& root_tag = "root")` - Deserialize from XML

**Note**: Serialization automatically handles nested structs, arrays, and arrays of reflected objects.

## Requirements

- C++20 compiler (GCC 10+, Clang 10+, MSVC 2019+)
- CMake 3.14+
- GoogleTest (automatically fetched)

## Project Structure

```
cpp_reflect/
├── CMakeLists.txt          # Root CMake configuration
├── README.md               # This file
├── src/
│   ├── CMakeLists.txt      # Library CMake configuration
│   ├── reflect.hpp         # Core reflection framework
│   ├── serialization.hpp   # JSON/XML serialization using reflection
│   ├── example_types.hpp   # Example reflected types:
│   │                       #   - Person, Point3D (basic types)
│   │                       #   - Address, Employee (nested structs)
│   │                       #   - SensorData (arrays of primitives)
│   │                       #   - Team (arrays of reflected objects)
│   └── example_usage.cpp   # Live demo of reflection features
└── test/
    ├── CMakeLists.txt      # Test CMake configuration
    ├── reflection_test.cpp # 29 reflection tests covering:
    │                       #   - Basic reflection (11 tests)
    │                       #   - Nested struct reflection (7 tests)
    │                       #   - Array reflection (6 tests)
    │                       #   - Arrays of reflected objects (5 tests)
    └── serialization_test.cpp # 14 serialization tests covering:
                            #   - JSON round-trip (6 tests)
                            #   - XML round-trip (6 tests)
                            #   - Cross-format compatibility (2 tests)
```
