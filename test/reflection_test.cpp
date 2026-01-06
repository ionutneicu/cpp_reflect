#include <gtest/gtest.h>
#include "reflect.hpp"
#include "example_types.hpp"

using namespace cpp_reflect;
using namespace examples;

// Test basic reflection trait detection
TEST(ReflectionTest, IsReflected) {
    EXPECT_TRUE(is_reflected_v<Person>);
    EXPECT_TRUE(is_reflected_v<Point3D>);
    EXPECT_FALSE(is_reflected_v<int>);
    EXPECT_FALSE(is_reflected_v<std::string>);
}

// Test getting number of fields
TEST(ReflectionTest, GetNumFields) {
    constexpr size_t person_fields = reflect_get_num_fields<Person>();
    EXPECT_EQ(person_fields, 3);

    constexpr size_t point_fields = reflect_get_num_fields<Point3D>();
    EXPECT_EQ(point_fields, 3);
}

// Test field name retrieval
TEST(ReflectionTest, FieldNames) {
    constexpr auto field0 = reflect_get_nth_field<Person, 0>();
    constexpr auto field1 = reflect_get_nth_field<Person, 1>();
    constexpr auto field2 = reflect_get_nth_field<Person, 2>();

    EXPECT_EQ(field0.name, "name");
    EXPECT_EQ(field1.name, "age");
    EXPECT_EQ(field2.name, "height");
}

// Test field type names
TEST(ReflectionTest, FieldTypeNames) {
    constexpr auto field0 = reflect_get_nth_field<Person, 0>();
    constexpr auto field1 = reflect_get_nth_field<Person, 1>();
    constexpr auto field2 = reflect_get_nth_field<Person, 2>();

    EXPECT_NE(field0.get_type_name().find("string"), std::string_view::npos);
    EXPECT_NE(field1.get_type_name().find("int"), std::string_view::npos);
    EXPECT_NE(field2.get_type_name().find("double"), std::string_view::npos);
}

// Test reading field values
TEST(ReflectionTest, ReadFieldValues) {
    Person person{"Alice", 30, 165.5};

    constexpr auto name_field = reflect_get_nth_field<Person, 0>();
    constexpr auto age_field = reflect_get_nth_field<Person, 1>();
    constexpr auto height_field = reflect_get_nth_field<Person, 2>();

    EXPECT_EQ(name_field.read(person), "Alice");
    EXPECT_EQ(age_field.read(person), 30);
    EXPECT_DOUBLE_EQ(height_field.read(person), 165.5);
}

// Test writing field values
TEST(ReflectionTest, WriteFieldValues) {
    Person person{"Bob", 25, 180.0};

    constexpr auto name_field = reflect_get_nth_field<Person, 0>();
    constexpr auto age_field = reflect_get_nth_field<Person, 1>();
    constexpr auto height_field = reflect_get_nth_field<Person, 2>();

    name_field.write(person, "Charlie");
    age_field.write(person, 35);
    height_field.write(person, 175.5);

    EXPECT_EQ(person.name, "Charlie");
    EXPECT_EQ(person.age, 35);
    EXPECT_DOUBLE_EQ(person.height, 175.5);
}

// Test getting reference to fields
TEST(ReflectionTest, GetFieldReference) {
    Person person{"Diana", 28, 170.0};

    constexpr auto age_field = reflect_get_nth_field<Person, 1>();

    // Modify through reference
    age_field.get_ref(person) = 29;
    EXPECT_EQ(person.age, 29);

    // Read through const reference
    const Person& const_person = person;
    EXPECT_EQ(age_field.get_ref(const_person), 29);
}

// Test Point3D reflection
TEST(ReflectionTest, Point3DReflection) {
    Point3D point{1.0, 2.0, 3.0};

    constexpr size_t num_fields = reflect_get_num_fields<Point3D>();
    EXPECT_EQ(num_fields, 3);

    constexpr auto x_field = reflect_get_nth_field<Point3D, 0>();
    constexpr auto y_field = reflect_get_nth_field<Point3D, 1>();
    constexpr auto z_field = reflect_get_nth_field<Point3D, 2>();

    EXPECT_EQ(x_field.name, "x");
    EXPECT_EQ(y_field.name, "y");
    EXPECT_EQ(z_field.name, "z");

    EXPECT_DOUBLE_EQ(x_field.read(point), 1.0);
    EXPECT_DOUBLE_EQ(y_field.read(point), 2.0);
    EXPECT_DOUBLE_EQ(z_field.read(point), 3.0);

    z_field.write(point, 5.0);
    EXPECT_DOUBLE_EQ(point.z, 5.0);
}

// Test compile-time field iteration
TEST(ReflectionTest, CompileTimeIteration) {
    constexpr size_t num_fields = reflect_get_num_fields<Point3D>();

    // This demonstrates compile-time field count is available
    std::array<std::string_view, num_fields> field_names;

    for (size_t i = 0; i < num_fields; ++i) {
        if (i == 0) field_names[i] = reflect_get_nth_field<Point3D, 0>().name;
        else if (i == 1) field_names[i] = reflect_get_nth_field<Point3D, 1>().name;
        else if (i == 2) field_names[i] = reflect_get_nth_field<Point3D, 2>().name;
    }

    EXPECT_EQ(field_names[0], "x");
    EXPECT_EQ(field_names[1], "y");
    EXPECT_EQ(field_names[2], "z");
}

// Test that member pointers work correctly
TEST(ReflectionTest, MemberPointerAccess) {
    Person person{"Eve", 40, 160.0};

    constexpr auto height_field = reflect_get_nth_field<Person, 2>();
    auto member_ptr = height_field.member_ptr;

    // Direct member pointer access
    person.*member_ptr = 162.5;
    EXPECT_DOUBLE_EQ(person.height, 162.5);
}

// Test type_name helper function
TEST(ReflectionTest, TypeNameHelper) {
    constexpr auto int_name = type_name<int>();
    constexpr auto double_name = type_name<double>();
    constexpr auto string_name = type_name<std::string>();

    EXPECT_NE(int_name.find("int"), std::string_view::npos);
    EXPECT_NE(double_name.find("double"), std::string_view::npos);
    EXPECT_NE(string_name.find("string"), std::string_view::npos);
}

// ===== NESTED STRUCT REFLECTION TESTS =====

// Test nested struct detection
TEST(NestedReflectionTest, DetectNestedReflectedType) {
    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();

    // Check that the address field is detected as a reflected type
    EXPECT_TRUE(address_field.is_reflected_type());

    // Check non-reflected fields
    constexpr auto name_field = reflect_get_nth_field<Employee, 0>();
    EXPECT_FALSE(name_field.is_reflected_type());
}

// Test accessing nested struct fields
TEST(NestedReflectionTest, AccessNestedFields) {
    Employee emp{"John Doe", 12345, {"123 Main St", "Springfield", 62701}};

    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();

    // Access the nested Address object
    const auto& addr = address_field.read(emp);
    EXPECT_EQ(addr.street, "123 Main St");
    EXPECT_EQ(addr.city, "Springfield");
    EXPECT_EQ(addr.zip_code, 62701);
}

// Test getting number of fields in nested type
TEST(NestedReflectionTest, GetNestedNumFields) {
    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();
    constexpr size_t nested_fields = address_field.get_nested_num_fields();

    EXPECT_EQ(nested_fields, 3);  // Address has 3 fields
}

// Test accessing nested field descriptors (uniform API)
TEST(NestedReflectionTest, GetNestedFieldDescriptors) {
    // Use the same reflect_get_nth_field API for nested types
    // This allows arbitrary nesting levels with a uniform interface
    constexpr auto street_field = reflect_get_nth_field<Address, 0>();
    constexpr auto city_field = reflect_get_nth_field<Address, 1>();
    constexpr auto zip_field = reflect_get_nth_field<Address, 2>();

    EXPECT_EQ(street_field.name, "street");
    EXPECT_EQ(city_field.name, "city");
    EXPECT_EQ(zip_field.name, "zip_code");
}

// Test modifying nested struct through reflection
TEST(NestedReflectionTest, ModifyNestedStruct) {
    Employee emp{"Jane Smith", 54321, {"456 Oak Ave", "Portland", 97201}};

    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();

    // Modify the nested address
    Address new_addr{"789 Elm St", "Seattle", 98101};
    address_field.write(emp, new_addr);

    EXPECT_EQ(emp.address.street, "789 Elm St");
    EXPECT_EQ(emp.address.city, "Seattle");
    EXPECT_EQ(emp.address.zip_code, 98101);
}

// Test deeply nested reflection with uniform API (allows arbitrary nesting)
TEST(NestedReflectionTest, DeepNestedAccess) {
    Employee emp{"Bob Jones", 99999, {"321 Pine St", "Austin", 78701}};

    // Uniform API: get field descriptor for nested struct
    constexpr auto address_field = reflect_get_nth_field<Employee, 2>();

    // Get reference to the nested struct
    auto& addr_ref = address_field.get_ref(emp);

    // Use the same API on the nested struct (uniform interface!)
    constexpr auto city_field = reflect_get_nth_field<Address, 1>();

    // Modify the nested field
    auto& city_ref = city_field.get_ref(addr_ref);
    city_ref = "Houston";

    EXPECT_EQ(emp.address.city, "Houston");

    // Or use write() for a more direct approach
    city_field.write(addr_ref, "Dallas");
    EXPECT_EQ(emp.address.city, "Dallas");
}

// Test arbitrary nesting levels with uniform API
TEST(NestedReflectionTest, ArbitraryNestingLevels) {
    // This demonstrates that the uniform API works for any nesting level
    // Level 1: Employee
    // Level 2: Employee.address (Address)
    // Level 3: Address.street (string)

    Employee emp{"Alice", 12345, {"123 Main St", "Boston", 02101}};

    // Navigate: Employee -> address
    constexpr auto addr_field = reflect_get_nth_field<Employee, 2>();
    EXPECT_TRUE(addr_field.is_reflected_type());

    auto& address = addr_field.get_ref(emp);

    // Navigate: Address -> street (using same API!)
    constexpr auto street_field = reflect_get_nth_field<Address, 0>();

    // Read and modify at any level
    EXPECT_EQ(street_field.read(address), "123 Main St");
    street_field.write(address, "456 Oak Ave");
    EXPECT_EQ(emp.address.street, "456 Oak Ave");

    // The pattern is always the same regardless of nesting depth:
    // 1. Get field descriptor: reflect_get_nth_field<Type, N>()
    // 2. Get reference: field.get_ref(parent_object)
    // 3. Repeat for next level with the same API
}

// ===== ARRAY REFLECTION TESTS =====

// Test array type detection
TEST(ArrayReflectionTest, DetectArrayTypes) {
    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    constexpr auto raw_values_field = reflect_get_nth_field<SensorData, 1>();
    constexpr auto samples_field = reflect_get_nth_field<SensorData, 2>();

    // All should be detected as arrays
    EXPECT_TRUE(readings_field.is_array_type());
    EXPECT_TRUE(raw_values_field.is_array_type());
    EXPECT_TRUE(samples_field.is_array_type());

    // Check specific array types
    EXPECT_TRUE(decltype(readings_field)::array_info::is_std_array);
    EXPECT_TRUE(decltype(raw_values_field)::array_info::is_c_array);
    EXPECT_TRUE(decltype(samples_field)::array_info::is_std_vector);
}

// Test static array size
TEST(ArrayReflectionTest, GetStaticArraySize) {
    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    constexpr auto raw_values_field = reflect_get_nth_field<SensorData, 1>();

    constexpr size_t readings_size = readings_field.get_array_size();
    constexpr size_t raw_values_size = raw_values_field.get_array_size();

    EXPECT_EQ(readings_size, 5);
    EXPECT_EQ(raw_values_size, 3);
}

// Test dynamic array size (std::vector)
TEST(ArrayReflectionTest, GetDynamicArraySize) {
    SensorData data{{1.0, 2.0, 3.0, 4.0, 5.0}, {10, 20, 30}, {1.5f, 2.5f, 3.5f, 4.5f}};

    constexpr auto samples_field = reflect_get_nth_field<SensorData, 2>();
    size_t samples_size = samples_field.get_array_size(data);

    EXPECT_EQ(samples_size, 4);
}

// Test accessing array elements
TEST(ArrayReflectionTest, AccessArrayElements) {
    SensorData data{{1.1, 2.2, 3.3, 4.4, 5.5}, {100, 200, 300}, {1.0f, 2.0f}};

    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    constexpr auto raw_values_field = reflect_get_nth_field<SensorData, 1>();

    // Access elements
    EXPECT_DOUBLE_EQ(readings_field.get_array_element(data, 0), 1.1);
    EXPECT_DOUBLE_EQ(readings_field.get_array_element(data, 2), 3.3);
    EXPECT_DOUBLE_EQ(readings_field.get_array_element(data, 4), 5.5);

    EXPECT_EQ(raw_values_field.get_array_element(data, 0), 100);
    EXPECT_EQ(raw_values_field.get_array_element(data, 1), 200);
    EXPECT_EQ(raw_values_field.get_array_element(data, 2), 300);
}

// Test modifying array elements through reflection
TEST(ArrayReflectionTest, ModifyArrayElements) {
    SensorData data{{0.0, 0.0, 0.0, 0.0, 0.0}, {0, 0, 0}, {}};

    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    constexpr auto raw_values_field = reflect_get_nth_field<SensorData, 1>();

    // Modify elements
    readings_field.get_array_element(data, 0) = 9.9;
    readings_field.get_array_element(data, 3) = 7.7;

    raw_values_field.get_array_element(data, 1) = 999;

    EXPECT_DOUBLE_EQ(data.readings[0], 9.9);
    EXPECT_DOUBLE_EQ(data.readings[3], 7.7);
    EXPECT_EQ(data.raw_values[1], 999);
}

// Test iterating over array through reflection
TEST(ArrayReflectionTest, IterateOverArray) {
    SensorData data{{10.0, 20.0, 30.0, 40.0, 50.0}, {1, 2, 3}, {}};

    constexpr auto readings_field = reflect_get_nth_field<SensorData, 0>();
    constexpr size_t array_size = readings_field.get_array_size();

    double sum = 0.0;
    for (size_t i = 0; i < array_size; ++i) {
        sum += readings_field.get_array_element(data, i);
    }

    EXPECT_DOUBLE_EQ(sum, 150.0);
}

// ===== ARRAY OF REFLECTED OBJECTS TESTS =====

// Test array of reflected objects detection
TEST(ArrayOfReflectedTest, DetectArrayOfReflectedObjects) {
    constexpr auto members_field = reflect_get_nth_field<Team, 1>();

    EXPECT_TRUE(members_field.is_array_type());
    EXPECT_TRUE(members_field.is_array_of_reflected());
}

// Test accessing reflected objects within array
TEST(ArrayOfReflectedTest, AccessReflectedObjectsInArray) {
    Team team{
        "Engineering",
        {
            Person{"Alice", 30, 165.0},
            Person{"Bob", 35, 180.0},
            Person{"Charlie", 28, 175.0}
        }
    };

    constexpr auto members_field = reflect_get_nth_field<Team, 1>();

    // Access individual team members
    const auto& member0 = members_field.get_array_element(team, 0);
    const auto& member1 = members_field.get_array_element(team, 1);
    const auto& member2 = members_field.get_array_element(team, 2);

    EXPECT_EQ(member0.name, "Alice");
    EXPECT_EQ(member0.age, 30);

    EXPECT_EQ(member1.name, "Bob");
    EXPECT_EQ(member1.age, 35);

    EXPECT_EQ(member2.name, "Charlie");
    EXPECT_EQ(member2.age, 28);
}

// Test reflecting on elements within an array of reflected objects
TEST(ArrayOfReflectedTest, ReflectOnArrayElements) {
    Team team{
        "Sales",
        {
            Person{"Diana", 32, 170.0},
            Person{"Eve", 29, 165.0},
            Person{"Frank", 40, 185.0}
        }
    };

    constexpr auto members_field = reflect_get_nth_field<Team, 1>();

    // Get a member from the array
    auto& member = members_field.get_array_element(team, 1);

    // Use reflection on the Person type
    constexpr auto person_name_field = reflect_get_nth_field<Person, 0>();
    constexpr auto person_age_field = reflect_get_nth_field<Person, 1>();

    EXPECT_EQ(person_name_field.read(member), "Eve");
    EXPECT_EQ(person_age_field.read(member), 29);

    // Modify through reflection
    person_age_field.write(member, 30);
    EXPECT_EQ(team.members[1].age, 30);
}

// Test modifying array of reflected objects
TEST(ArrayOfReflectedTest, ModifyArrayOfReflectedObjects) {
    Team team{"Marketing", {}};

    constexpr auto members_field = reflect_get_nth_field<Team, 1>();

    // Modify team members
    members_field.get_array_element(team, 0) = Person{"Grace", 27, 168.0};
    members_field.get_array_element(team, 1) = Person{"Henry", 33, 178.0};
    members_field.get_array_element(team, 2) = Person{"Iris", 31, 172.0};

    EXPECT_EQ(team.members[0].name, "Grace");
    EXPECT_EQ(team.members[1].name, "Henry");
    EXPECT_EQ(team.members[2].name, "Iris");
}

// Test element type information
TEST(ArrayOfReflectedTest, ElementTypeInfo) {
    constexpr auto members_field = reflect_get_nth_field<Team, 1>();

    // Check that element type is Person
    using element_t = decltype(members_field)::element_type;
    constexpr bool is_person = std::is_same_v<element_t, Person>;
    EXPECT_TRUE(is_person);

    // Verify element type is reflected
    EXPECT_TRUE(is_reflected_v<element_t>);
    EXPECT_EQ(reflect_get_num_fields<element_t>(), 3);
}
