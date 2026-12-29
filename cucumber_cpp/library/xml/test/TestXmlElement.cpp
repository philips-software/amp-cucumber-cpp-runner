#include "cucumber_cpp/library/xml/XmlElement.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstdint>
#include <sstream>
#include <string>

namespace cucumber_cpp::library::xml
{
    namespace
    {
        std::string Written(const XmlElement& element)
        {
            std::ostringstream stream;
            stream << element;
            return stream.str();
        }
    }

    TEST(TestXmlElement, WritesElementAsDocumentStartingWithDeclaration)
    {
        const XmlElement root{ "root" };

        EXPECT_THAT(Written(root), testing::StrEq("<?xml version=\"1.0\"?>\n<root />\n"));
    }

    TEST(TestXmlElement, WritesAttributesInOrderEvenWhenAddedAfterChildren)
    {
        XmlElement root{ "root" };
        root.Attribute("b", "2");
        auto& child = root.Child("child");
        root.Child("sibling");
        root.Attribute("a", std::string{ "1" });
        child.Attribute("c", "3");

        EXPECT_THAT(Written(root), testing::StrEq("<?xml version=\"1.0\"?>\n<root b=\"2\" a=\"1\">\n\t<child c=\"3\" />\n\t<sibling />\n</root>\n"));
    }

    TEST(TestXmlElement, EscapesAttributeValues)
    {
        XmlElement root{ "root" };
        root.Attribute("value", std::string{ "&<>\"'\t\n\r\0\x01\x1b\x1f\xc3\xa9", 14 });

        EXPECT_THAT(Written(root), testing::HasSubstr(R"(value="&amp;&lt;>&quot;'&#09;&#10;&#13;&amp;#0;&amp;#1;&amp;#27;&amp;#31;)"
                                                      "\xc3\xa9\""));
    }

    TEST(TestXmlElement, FormatsFloatAttributesWithNineSignificantDigits)
    {
        XmlElement root{ "root" };
        root.Attribute("zero", 0.0F).Attribute("whole", 2.0F).Attribute("fraction", 0.001F).Attribute("small", 0.00001F).Attribute("large", 1234567890.0F);

        EXPECT_THAT(Written(root), testing::HasSubstr(R"(zero="0" whole="2" fraction="0.00100000005" small="9.99999975e-06" large="1.23456794e+09")"));
    }

    TEST(TestXmlElement, FormatsIntegerAttributes)
    {
        XmlElement root{ "root" };
        root.Attribute("zero", std::uint64_t{ 0 }).Attribute("max", std::uint64_t{ 18446744073709551615U });

        EXPECT_THAT(Written(root), testing::HasSubstr(R"(zero="0" max="18446744073709551615")"));
    }

    TEST(TestXmlElement, IndentsNestedElementsWithTabs)
    {
        XmlElement root{ "root" };
        root.Child("child").Child("grandchild");
        root.Child("sibling");

        EXPECT_THAT(Written(root), testing::StrEq("<?xml version=\"1.0\"?>\n"
                                                  "<root>\n"
                                                  "\t<child>\n"
                                                  "\t\t<grandchild />\n"
                                                  "\t</child>\n"
                                                  "\t<sibling />\n"
                                                  "</root>\n"));
    }

    TEST(TestXmlElement, WritesCDataInline)
    {
        XmlElement root{ "root" };
        root.Child("child").Attribute("a", "1").CData("\n<text> & more\n");
        root.Child("empty").CData("");

        EXPECT_THAT(Written(root), testing::StrEq("<?xml version=\"1.0\"?>\n"
                                                  "<root>\n"
                                                  "\t<child a=\"1\"><![CDATA[\n<text> & more\n]]></child>\n"
                                                  "\t<empty><![CDATA[]]></empty>\n"
                                                  "</root>\n"));
    }

    TEST(TestXmlElement, SplitsCDataTerminatorOverSections)
    {
        XmlElement root{ "root" };
        root.CData("a]]>b]]>");

        EXPECT_THAT(Written(root), testing::HasSubstr("<root><![CDATA[a]]]]><![CDATA[>b]]]]><![CDATA[>]]></root>"));
    }

    TEST(TestXmlElement, WritesForbiddenCharactersInCDataAsVisibleText)
    {
        XmlElement root{ "root" };
        root.CData(std::string{ "\t\n\r\0\x1b[31m]]>\x01", 13 });

        EXPECT_THAT(Written(root), testing::HasSubstr("<root><![CDATA[\t\n\r&#0;&#27;[31m]]]]><![CDATA[>&#1;]]></root>"));
    }
}
