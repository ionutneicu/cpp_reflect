#include <gtest/gtest.h>
#include "serialization.hpp"
#include "example_types.hpp"
#include <iostream>

using namespace cpp_reflect;
using namespace cpp_reflect::serialization;
using namespace examples;

// ===== JSON ROUND-TRIP TESTS =====

TEST(JsonSerializationTest, Person_RoundTrip) {
    // Create original object
    Person original{"Alice", 30, 165.5};

    // Serialize to JSON
    std::string json = to_json(original);
    std::cout << "Person JSON:\n" << json << std::endl;

    // Deserialize back
    Person deserialized = from_json<Person>(json);

    // Verify fields match
    EXPECT_EQ(deserialized.name, original.name);
    EXPECT_EQ(deserialized.age, original.age);
    EXPECT_DOUBLE_EQ(deserialized.height, original.height);

    // Serialize again and compare
    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

TEST(JsonSerializationTest, Point3D_RoundTrip) {
    Point3D original{1.5, 2.7, 3.9};

    std::string json = to_json(original);
    std::cout << "Point3D JSON:\n" << json << std::endl;

    Point3D deserialized = from_json<Point3D>(json);

    EXPECT_DOUBLE_EQ(deserialized.x, original.x);
    EXPECT_DOUBLE_EQ(deserialized.y, original.y);
    EXPECT_DOUBLE_EQ(deserialized.z, original.z);

    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

TEST(JsonSerializationTest, Address_RoundTrip) {
    Address original{"123 Main St", "Boston", 02101};

    std::string json = to_json(original);
    std::cout << "Address JSON:\n" << json << std::endl;

    Address deserialized = from_json<Address>(json);

    EXPECT_EQ(deserialized.street, original.street);
    EXPECT_EQ(deserialized.city, original.city);
    EXPECT_EQ(deserialized.zip_code, original.zip_code);

    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

TEST(JsonSerializationTest, NestedStruct_Employee_RoundTrip) {
    Employee original{"John Doe", 12345, {"456 Oak Ave", "San Francisco", 94102}};

    std::string json = to_json(original);
    std::cout << "Employee JSON:\n" << json << std::endl;

    Employee deserialized = from_json<Employee>(json);

    // Verify top-level fields
    EXPECT_EQ(deserialized.name, original.name);
    EXPECT_EQ(deserialized.employee_id, original.employee_id);

    // Verify nested struct fields
    EXPECT_EQ(deserialized.address.street, original.address.street);
    EXPECT_EQ(deserialized.address.city, original.address.city);
    EXPECT_EQ(deserialized.address.zip_code, original.address.zip_code);

    // Serialize again and compare
    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

TEST(JsonSerializationTest, ArrayOfPrimitives_SensorData_RoundTrip) {
    SensorData original{{1.1, 2.2, 3.3, 4.4, 5.5}, {10, 20, 30}, {1.5f, 2.5f, 3.5f}};

    std::string json = to_json(original);
    std::cout << "SensorData JSON:\n" << json << std::endl;

    SensorData deserialized = from_json<SensorData>(json);

    // Verify std::array
    for (size_t i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(deserialized.readings[i], original.readings[i]);
    }

    // Verify C-style array
    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(deserialized.raw_values[i], original.raw_values[i]);
    }

    // Verify std::vector
    ASSERT_EQ(deserialized.samples.size(), original.samples.size());
    for (size_t i = 0; i < original.samples.size(); ++i) {
        EXPECT_FLOAT_EQ(deserialized.samples[i], original.samples[i]);
    }

    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

TEST(JsonSerializationTest, ArrayOfReflectedObjects_Team_RoundTrip) {
    Team original{
        "Engineering",
        {
            Person{"Alice", 30, 165.0},
            Person{"Bob", 35, 180.0},
            Person{"Charlie", 28, 175.0}
        }
    };

    std::string json = to_json(original);
    std::cout << "Team JSON:\n" << json << std::endl;

    Team deserialized = from_json<Team>(json);

    // Verify team name
    EXPECT_EQ(deserialized.team_name, original.team_name);

    // Verify each team member
    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(deserialized.members[i].name, original.members[i].name);
        EXPECT_EQ(deserialized.members[i].age, original.members[i].age);
        EXPECT_DOUBLE_EQ(deserialized.members[i].height, original.members[i].height);
    }

    std::string json2 = to_json(deserialized);
    EXPECT_EQ(json, json2);
}

// ===== XML ROUND-TRIP TESTS =====

TEST(XmlSerializationTest, Person_RoundTrip) {
    Person original{"Alice", 30, 165.5};

    std::string xml = to_xml(original, "Person");
    std::cout << "Person XML:\n" << xml << std::endl;

    Person deserialized = from_xml<Person>(xml, "Person");

    EXPECT_EQ(deserialized.name, original.name);
    EXPECT_EQ(deserialized.age, original.age);
    EXPECT_DOUBLE_EQ(deserialized.height, original.height);

    std::string xml2 = to_xml(deserialized, "Person");
    EXPECT_EQ(xml, xml2);
}

TEST(XmlSerializationTest, Point3D_RoundTrip) {
    Point3D original{1.5, 2.7, 3.9};

    std::string xml = to_xml(original, "Point3D");
    std::cout << "Point3D XML:\n" << xml << std::endl;

    Point3D deserialized = from_xml<Point3D>(xml, "Point3D");

    EXPECT_DOUBLE_EQ(deserialized.x, original.x);
    EXPECT_DOUBLE_EQ(deserialized.y, original.y);
    EXPECT_DOUBLE_EQ(deserialized.z, original.z);

    std::string xml2 = to_xml(deserialized, "Point3D");
    EXPECT_EQ(xml, xml2);
}

TEST(XmlSerializationTest, Address_RoundTrip) {
    Address original{"123 Main St", "Boston", 02101};

    std::string xml = to_xml(original, "Address");
    std::cout << "Address XML:\n" << xml << std::endl;

    Address deserialized = from_xml<Address>(xml, "Address");

    EXPECT_EQ(deserialized.street, original.street);
    EXPECT_EQ(deserialized.city, original.city);
    EXPECT_EQ(deserialized.zip_code, original.zip_code);

    std::string xml2 = to_xml(deserialized, "Address");
    EXPECT_EQ(xml, xml2);
}

TEST(XmlSerializationTest, NestedStruct_Employee_RoundTrip) {
    Employee original{"John Doe", 12345, {"456 Oak Ave", "San Francisco", 94102}};

    std::string xml = to_xml(original, "Employee");
    std::cout << "Employee XML:\n" << xml << std::endl;

    Employee deserialized = from_xml<Employee>(xml, "Employee");

    EXPECT_EQ(deserialized.name, original.name);
    EXPECT_EQ(deserialized.employee_id, original.employee_id);
    EXPECT_EQ(deserialized.address.street, original.address.street);
    EXPECT_EQ(deserialized.address.city, original.address.city);
    EXPECT_EQ(deserialized.address.zip_code, original.address.zip_code);

    std::string xml2 = to_xml(deserialized, "Employee");
    EXPECT_EQ(xml, xml2);
}

TEST(XmlSerializationTest, ArrayOfPrimitives_SensorData_RoundTrip) {
    SensorData original{{1.1, 2.2, 3.3, 4.4, 5.5}, {10, 20, 30}, {1.5f, 2.5f, 3.5f}};

    std::string xml = to_xml(original, "SensorData");
    std::cout << "SensorData XML:\n" << xml << std::endl;

    SensorData deserialized = from_xml<SensorData>(xml, "SensorData");

    for (size_t i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(deserialized.readings[i], original.readings[i]);
    }

    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(deserialized.raw_values[i], original.raw_values[i]);
    }

    ASSERT_EQ(deserialized.samples.size(), original.samples.size());
    for (size_t i = 0; i < original.samples.size(); ++i) {
        EXPECT_FLOAT_EQ(deserialized.samples[i], original.samples[i]);
    }

    std::string xml2 = to_xml(deserialized, "SensorData");
    EXPECT_EQ(xml, xml2);
}

TEST(XmlSerializationTest, ArrayOfReflectedObjects_Team_RoundTrip) {
    Team original{
        "Engineering",
        {
            Person{"Alice", 30, 165.0},
            Person{"Bob", 35, 180.0},
            Person{"Charlie", 28, 175.0}
        }
    };

    std::string xml = to_xml(original, "Team");
    std::cout << "Team XML:\n" << xml << std::endl;

    Team deserialized = from_xml<Team>(xml, "Team");

    EXPECT_EQ(deserialized.team_name, original.team_name);

    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(deserialized.members[i].name, original.members[i].name);
        EXPECT_EQ(deserialized.members[i].age, original.members[i].age);
        EXPECT_DOUBLE_EQ(deserialized.members[i].height, original.members[i].height);
    }

    std::string xml2 = to_xml(deserialized, "Team");
    EXPECT_EQ(xml, xml2);
}

// ===== CROSS-FORMAT COMPATIBILITY TESTS =====

TEST(SerializationCompatibilityTest, JSON_XML_DataEquivalence) {
    // Create original object
    Employee original{"Jane Smith", 54321, {"789 Elm St", "Seattle", 98101}};

    // Serialize to both formats
    std::string json = to_json(original);
    std::string xml = to_xml(original, "Employee");

    // Deserialize from both formats
    Employee from_json_obj = from_json<Employee>(json);
    Employee from_xml_obj = from_xml<Employee>(xml, "Employee");

    // Both should have identical data
    EXPECT_EQ(from_json_obj.name, from_xml_obj.name);
    EXPECT_EQ(from_json_obj.employee_id, from_xml_obj.employee_id);
    EXPECT_EQ(from_json_obj.address.street, from_xml_obj.address.street);
    EXPECT_EQ(from_json_obj.address.city, from_xml_obj.address.city);
    EXPECT_EQ(from_json_obj.address.zip_code, from_xml_obj.address.zip_code);

    // Both should match original
    EXPECT_EQ(from_json_obj.name, original.name);
    EXPECT_EQ(from_xml_obj.name, original.name);
}

TEST(SerializationCompatibilityTest, ComplexStructure_BothFormats) {
    Team original{
        "Data Science",
        {
            Person{"Dr. Smith", 45, 170.0},
            Person{"Prof. Jones", 50, 175.0},
            Person{"Ms. Brown", 35, 165.0}
        }
    };

    // JSON round-trip
    std::string json = to_json(original);
    Team from_json_obj = from_json<Team>(json);

    // XML round-trip
    std::string xml = to_xml(original, "Team");
    Team from_xml_obj = from_xml<Team>(xml, "Team");

    // Verify both match original
    EXPECT_EQ(from_json_obj.team_name, original.team_name);
    EXPECT_EQ(from_xml_obj.team_name, original.team_name);

    for (size_t i = 0; i < 3; ++i) {
        // JSON matches original
        EXPECT_EQ(from_json_obj.members[i].name, original.members[i].name);
        EXPECT_EQ(from_json_obj.members[i].age, original.members[i].age);

        // XML matches original
        EXPECT_EQ(from_xml_obj.members[i].name, original.members[i].name);
        EXPECT_EQ(from_xml_obj.members[i].age, original.members[i].age);

        // JSON matches XML
        EXPECT_EQ(from_json_obj.members[i].name, from_xml_obj.members[i].name);
        EXPECT_EQ(from_json_obj.members[i].age, from_xml_obj.members[i].age);
    }
}
